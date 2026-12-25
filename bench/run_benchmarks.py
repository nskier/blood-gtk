#!/usr/bin/env python3
"""
Rigorous, reproducible GTK4 + Libadwaita benchmark harness comparing:
  1. C23 (direct GTK4 + Libadwaita)
  2. Rust gtk4-rs + libadwaita (direct)
  3. Rust Relm4 (declarative Elm/TEA over GTK4 + Libadwaita)
  4. Blood blood-gtk (direct gobject + gtk + adw)
  5. Blood blood-gtk (declarative adw.app)

Usage:
  python3 run_benchmarks.py [--skip-builds]
"""

from __future__ import annotations

import argparse
import json
import os
import platform
import re
import shutil
import statistics
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

BENCH_DIR = Path(__file__).resolve().parent
REPO_DIR = BENCH_DIR.parent
CLEAN_CFG = Path("/tmp/clean-adw-cfg")

BASE_ENV = os.environ.copy()
BASE_ENV["PATH"] = f"{Path.home() / '.blood' / 'bin'}:{Path.home() / '.cargo' / 'bin'}:{BASE_ENV.get('PATH', '')}"
BASE_ENV["XDG_CONFIG_HOME"] = str(CLEAN_CFG)
BASE_ENV["LC_NUMERIC"] = "C"
if "WAYLAND_DISPLAY" not in BASE_ENV:
    BASE_ENV["WAYLAND_DISPLAY"] = "wayland-1"


def run_cmd(
    cmd: list[str] | str,
    cwd: Path | None = None,
    env: dict[str, str] | None = None,
    shell: bool = False,
    timeout: int = 600,
) -> tuple[int, str, str, float]:
    t0 = time.perf_counter()
    p = subprocess.run(
        cmd,
        cwd=str(cwd) if cwd else None,
        env=env or BASE_ENV,
        shell=shell,
        capture_output=True,
        text=True,
        timeout=timeout,
    )
    dt = time.perf_counter() - t0
    return p.returncode, p.stdout, p.stderr, dt


def parse_bench_json(stdout: str) -> dict[str, Any]:
    for line in stdout.splitlines():
        if line.startswith("BENCH_JSON:"):
            return json.loads(line[len("BENCH_JSON:"):])
    raise RuntimeError(f"Missing BENCH_JSON line in output:\n{stdout}")


def count_ldd_libs(binary: Path) -> int:
    rc, out, _, _ = run_cmd(["ldd", str(binary)])
    if rc != 0:
        return -1
    return sum(1 for line in out.splitlines() if "=>" in line)


def toggle_code_edit(path: Path, old: str, new: str) -> str:
    orig = path.read_text(encoding="utf-8")
    if old not in orig:
        raise RuntimeError(f"Expected marker {old!r} in {path}")
    path.write_text(orig.replace(old, new, 1), encoding="utf-8")
    return orig


def build_c() -> dict[str, Any]:
    print("[build] C23 (clang -std=c23 -O3 -march=native -flto=full)...", flush=True)
    c_dir = BENCH_DIR / "c"
    bin_stripped = c_dir / "bench_c"
    bin_unstripped = c_dir / "bench_c_unstripped"
    for p in (bin_stripped, bin_unstripped):
        if p.exists():
            p.unlink()

    rc, _, err, clean_s = run_cmd(["make", "bench_c"], cwd=c_dir)
    if rc != 0:
        raise RuntimeError(f"C clean build failed:\n{err}")

    rc, _, err, _ = run_cmd(["make", "bench_c_unstripped"], cwd=c_dir)
    if rc != 0:
        raise RuntimeError(f"C unstripped build failed:\n{err}")

    # 1-line real code-edit incremental rebuild
    src = c_dir / "main.c"
    orig = toggle_code_edit(src, '"Benchmark C23"', '"Benchmark C23 v2"')
    try:
        rc, _, err, incr_s = run_cmd(["make", "bench_c"], cwd=c_dir)
        if rc != 0:
            raise RuntimeError(f"C incremental build failed:\n{err}")
    finally:
        src.write_text(orig, encoding="utf-8")
    # Rebuild final clean stripped binary
    run_cmd(["make", "bench_c"], cwd=c_dir)

    return {
        "binary": str(bin_stripped),
        "stripped_bytes": bin_stripped.stat().st_size,
        "unstripped_bytes": bin_unstripped.stat().st_size,
        "ldd_count": count_ldd_libs(bin_stripped),
        "clean_build_s": round(clean_s, 3),
        "incr_build_s": round(incr_s, 3),
    }


def build_rust(name: str, subdir: str, bin_name: str) -> dict[str, Any]:
    print(f"[build] Rust {name} (opt-level=3, lto=fat, codegen-units=1, target-cpu=native)...", flush=True)
    r_dir = BENCH_DIR / subdir
    rust_env = BASE_ENV.copy()
    rust_env["RUSTFLAGS"] = "-C target-cpu=native"

    # Fetch dependencies first (excluded from compile timing)
    rc, _, err, _ = run_cmd(["cargo", "fetch"], cwd=r_dir, env=rust_env)
    if rc != 0:
        raise RuntimeError(f"Rust {name} cargo fetch failed:\n{err}")

    # Clean offline release build (stripped per Cargo.toml profile)
    run_cmd(["cargo", "clean"], cwd=r_dir, env=rust_env)
    rc, _, err, clean_s = run_cmd(["cargo", "build", "--release", "--offline"], cwd=r_dir, env=rust_env, timeout=900)
    if rc != 0:
        raise RuntimeError(f"Rust {name} clean build failed:\n{err}")
    bin_path = r_dir / "target" / "release" / bin_name
    stripped_bytes = bin_path.stat().st_size

    # 1-line real code-edit incremental rebuild (stripped)
    src = r_dir / "src" / "main.rs"
    old_lit = '"Benchmark Rust gtk4-rs"' if subdir == "rust-gtk4" else '"Benchmark Relm4"'
    orig = toggle_code_edit(src, old_lit, old_lit[:-1] + ' v2"')
    try:
        rc, _, err, incr_s = run_cmd(["cargo", "build", "--release", "--offline"], cwd=r_dir, env=rust_env, timeout=900)
        if rc != 0:
            raise RuntimeError(f"Rust {name} incremental build failed:\n{err}")
    finally:
        src.write_text(orig, encoding="utf-8")

    # Measure unstripped binary size via CARGO_PROFILE_RELEASE_STRIP=none (relinks final bin)
    unstrip_env = rust_env.copy()
    unstrip_env["CARGO_PROFILE_RELEASE_STRIP"] = "none"
    rc, _, err, _ = run_cmd(["cargo", "build", "--release", "--offline"], cwd=r_dir, env=unstrip_env, timeout=900)
    if rc != 0:
        raise RuntimeError(f"Rust {name} unstripped build failed:\n{err}")
    unstripped_bytes = bin_path.stat().st_size

    # Restore clean stripped binary for runtime benchmarks
    rc, _, err, _ = run_cmd(["cargo", "build", "--release", "--offline"], cwd=r_dir, env=rust_env, timeout=900)
    if rc != 0:
        raise RuntimeError(f"Rust {name} restore build failed:\n{err}")

    return {
        "binary": str(bin_path),
        "stripped_bytes": stripped_bytes,
        "unstripped_bytes": unstripped_bytes,
        "ldd_count": count_ldd_libs(bin_path),
        "clean_build_s": round(clean_s, 3),
        "incr_build_s": round(incr_s, 3),
    }


def build_blood(name: str, subdir: str, entry: str, bin_name: str, include_adw_app: bool) -> dict[str, Any]:
    print(f"[build] Blood {name} (BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build --release --opt 3 --lto full)...", flush=True)
    b_dir = BENCH_DIR / subdir
    bin_unstripped = b_dir / bin_name
    bin_stripped = b_dir / f"{bin_name}_stripped"
    ws_dir = Path(f"/tmp/blood-bench-ws-{subdir}")
    db_dir = Path(f"/tmp/blood-db-bench-{subdir}")
    blood_env = BASE_ENV.copy()
    blood_env["BLOOD_CPU"] = "native"
    if shutil.which("mold"):
        blood_env["BLOOD_USE_MOLD"] = "1"

    for p in (ws_dir, db_dir):
        if p.exists():
            shutil.rmtree(p)
    for p in (bin_unstripped, bin_stripped):
        if p.exists():
            p.unlink()

    (ws_dir / "pkg").mkdir(parents=True)
    pkgs = ["gobject", "gtk", "adw"] + (["adw.app"] if include_adw_app else [])
    for pkg in pkgs:
        shutil.copytree(REPO_DIR / "pkg" / pkg, ws_dir / "pkg" / pkg)
    shutil.copytree(b_dir, ws_dir / subdir, ignore=shutil.ignore_patterns(bin_name, f"{bin_name}_stripped"))

    members_lines = ",\n".join([f'        "pkg/{p}"' for p in pkgs] + [f'        "{subdir}"'])
    (ws_dir / "workspace.blood").write_text(
        f'Workspace {{\n    toolchain: "0.0.22"\n    members: [\n{members_lines},\n    ]\n}}\n',
        encoding="utf-8",
    )

    build_cmd = [
        "blood", "build", entry,
        "--db", str(db_dir),
        "--release", "--opt", "3", "--lto", "full",
        "-o", str(bin_unstripped),
    ]
    last_out, last_err, clean_s = "", "", 0.0
    for attempt in range(5):
        if attempt > 0:
            print(f"  [retry {attempt}] refreshing staged pkg/ for Blood {name}...", flush=True)
            time.sleep(15.0)
            shutil.rmtree(ws_dir / "pkg", ignore_errors=True)
            shutil.rmtree(db_dir, ignore_errors=True)
            (ws_dir / "pkg").mkdir(parents=True, exist_ok=True)
            for pkg in pkgs:
                shutil.copytree(REPO_DIR / "pkg" / pkg, ws_dir / "pkg" / pkg)
        rc, last_out, last_err, clean_s = run_cmd(build_cmd, cwd=ws_dir, env=blood_env, timeout=600)
        if rc == 0:
            break
    if rc != 0:
        raise RuntimeError(f"Blood {name} clean build failed:\n{last_out}\n{last_err}")

    unstripped_bytes = bin_unstripped.stat().st_size
    shutil.copy2(bin_unstripped, bin_stripped)
    rc, _, err, _ = run_cmd(["strip", str(bin_stripped)])
    if rc != 0:
        raise RuntimeError(f"strip failed for Blood {name}:\n{err}")
    stripped_bytes = bin_stripped.stat().st_size

    # 1-line real code-edit incremental rebuild (warm --db)
    staged_src = ws_dir / subdir / "main.blood"
    old_lit = '"Benchmark Blood Direct"' if subdir == "blood-direct" else '"Benchmark Blood adw.app"'
    orig = toggle_code_edit(staged_src, old_lit, old_lit[:-1] + ' v2"')
    try:
        rc, out, err, incr_s = run_cmd(build_cmd, cwd=ws_dir, env=blood_env, timeout=600)
        if rc != 0:
            raise RuntimeError(f"Blood {name} incremental build failed:\n{out}\n{err}")
    finally:
        staged_src.write_text(orig, encoding="utf-8")

    # Rebuild final unstripped + stripped cleanly
    run_cmd(build_cmd, cwd=ws_dir, env=blood_env, timeout=600)
    shutil.copy2(bin_unstripped, bin_stripped)
    run_cmd(["strip", str(bin_stripped)])

    return {
        "binary": str(bin_stripped),
        "unstripped_binary": str(bin_unstripped),
        "stripped_bytes": stripped_bytes,
        "unstripped_bytes": unstripped_bytes,
        "ldd_count": count_ldd_libs(bin_stripped),
        "clean_build_s": round(clean_s, 3),
        "incr_build_s": round(incr_s, 3),
    }


def bench_startup(binary: Path, renderer: str, runs: int = 5) -> dict[str, Any]:
    env = BASE_ENV.copy()
    if renderer == "cairo":
        env["GSK_RENDERER"] = "cairo"
    else:
        env.pop("GSK_RENDERER", None)

    samples: list[float] = []
    for _ in range(runs):
        rc, out, err, _ = run_cmd([str(binary), "--mode", "startup"], env=env, timeout=30)
        if rc != 0:
            raise RuntimeError(f"startup ({renderer}) failed for {binary}:\n{out}\n{err}")
        data = parse_bench_json(out)
        assert data["width"] == 800 and data["height"] == 600 and data["frames"] >= 1, f"Bad startup: {data}"
        samples.append(float(data["elapsed_ms"]))
        time.sleep(0.15)

    return {
        "samples_ms": [round(x, 3) for x in samples],
        "median_ms": round(statistics.median(samples), 3),
        "mean_ms": round(statistics.mean(samples), 3),
        "min_ms": round(min(samples), 3),
        "max_ms": round(max(samples), 3),
    }


def read_proc_mem(pid: int) -> dict[str, float]:
    res: dict[str, float] = {}
    smaps = Path(f"/proc/{pid}/smaps_rollup").read_text(encoding="utf-8")
    for key in ("Rss", "Pss", "Private_Dirty"):
        m = re.search(rf"^{key}:\s+(\d+)\s+kB", smaps, re.M)
        if m:
            res[f"{key.lower()}_mb"] = round(int(m.group(1)) / 1024.0, 2)
    status = Path(f"/proc/{pid}/status").read_text(encoding="utf-8")
    m = re.search(r"^VmHWM:\s+(\d+)\s+kB", status, re.M)
    if m:
        res["vmhwm_mb"] = round(int(m.group(1)) / 1024.0, 2)
    return res



def bench_rss(binary: Path, renderer: str) -> dict[str, Any]:
    env = BASE_ENV.copy()
    if renderer == "cairo":
        env["GSK_RENDERER"] = "cairo"
    else:
        env.pop("GSK_RENDERER", None)

    proc = subprocess.Popen(
        [str(binary), "--mode", "rss-hold"],
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    assert proc.stdout is not None
    pid = None
    deadline = time.perf_counter() + 15.0
    lines: list[str] = []
    while time.perf_counter() < deadline:
        line = proc.stdout.readline()
        if not line:
            break
        lines.append(line)
        m = re.match(r"PID:(\d+)\s+READY", line.strip())
        if m:
            pid = int(m.group(1))
            break
    if pid is None:
        _, err = proc.communicate(timeout=5)
        raise RuntimeError(f"rss-hold ({renderer}) never printed READY for {binary}:\n{''.join(lines)}\n{err}")

    time.sleep(0.5)
    mem = read_proc_mem(pid)

    rest_out, err = proc.communicate(timeout=15)
    if proc.returncode != 0:
        raise RuntimeError(f"rss-hold ({renderer}) failed for {binary}:\n{err}")
    data = parse_bench_json("".join(lines) + rest_out)
    assert data["rows"] == 100000 and data["frames"] >= 5, f"Bad rss-hold: {data}"

    mem["rows"] = data["rows"]
    return mem


def bench_updates(binary: Path, mode: str, trials: int = 3) -> dict[str, Any]:
    env = BASE_ENV.copy()
    env["GSK_RENDERER"] = "cairo"
    means: list[float] = []
    totals: list[float] = []
    extra: dict[str, Any] = {}
    for _ in range(trials):
        rc, out, err, _ = run_cmd([str(binary), "--mode", mode], env=env, timeout=60)
        if rc != 0:
            raise RuntimeError(f"{mode} failed for {binary}:\n{out}\n{err}")
        data = parse_bench_json(out)
        if mode.startswith("update-single"):
            assert data["final_text"] == "Tick 999", f"Bad final_text: {data}"
        elif mode == "update-batch50":
            assert data["final_text"] == "Row 49 iter 999", f"Bad final_text: {data}"
        means.append(float(data["mean_us"]))
        totals.append(float(data["total_ms"]))
        for k in ("prop_mutations", "memo_skipped"):
            if k in data:
                extra[k] = data[k]
        time.sleep(0.1)

    res = {
        "trials_us": [round(x, 4) for x in means],
        "median_us": round(statistics.median(means), 4),
        "median_total_ms": round(statistics.median(totals), 4),
        "iters": 1000,
    }
    res.update(extra)
    return res


def bench_vlist(binary: Path, trials: int = 3) -> dict[str, Any]:
    env = BASE_ENV.copy()
    env["GSK_RENDERER"] = "cairo"
    ce, cv, fe, fv = [], [], [], []
    for _ in range(trials):
        rc, out, err, _ = run_cmd([str(binary), "--mode", "vlist-100k"], env=env, timeout=60)
        if rc != 0:
            raise RuntimeError(f"vlist-100k failed for {binary}:\n{out}\n{err}")
        data = parse_bench_json(out)
        assert data["matched_err"] == 5000, f"Bad matched_err: {data}"
        assert data["matched_vulkan"] == 16667, f"Bad matched_vulkan: {data}"
        assert data["bytes_err"] == 618403, f"Bad bytes_err: {data}"
        assert data["bytes_vulkan"] == 2101728, f"Bad bytes_vulkan: {data}"
        ce.append(float(data["compute_err_ms"]))
        cv.append(float(data["compute_vulkan_ms"]))
        fe.append(float(data["full_err_ms"]))
        fv.append(float(data["full_vulkan_ms"]))
        time.sleep(0.1)

    return {
        "matched_err": 5000,
        "matched_vulkan": 16667,
        "bytes_err": 618403,
        "bytes_vulkan": 2101728,
        "compute_err_ms": round(statistics.median(ce), 3),
        "compute_vulkan_ms": round(statistics.median(cv), 3),
        "full_err_ms": round(statistics.median(fe), 3),
        "full_vulkan_ms": round(statistics.median(fv), 3),
    }


def collect_sys_info() -> dict[str, str]:
    def grab(cmd: list[str]) -> str:
        rc, out, _, _ = run_cmd(cmd)
        return out.strip().splitlines()[0] if rc == 0 and out.strip() else "unknown"

    cpu = "unknown"
    try:
        for line in Path("/proc/cpuinfo").read_text().splitlines():
            if line.startswith("model name"):
                cpu = line.split(":", 1)[1].strip()
                break
    except Exception:
        pass

    return {
        "os": platform.platform(),
        "cpu": cpu,
        "gpu": grab(["nvidia-smi", "--query-gpu=name,driver_version,memory.total", "--format=csv,noheader"]),
        "gtk4": grab(["pkg-config", "--modversion", "gtk4"]),
        "libadwaita": grab(["pkg-config", "--modversion", "libadwaita-1"]),
        "clang": grab(["clang", "--version"]),
        "rustc": grab(["rustc", "--version"]),
        "blood": grab(["blood", "--version"]),
        "wayland_display": BASE_ENV.get("WAYLAND_DISPLAY", ""),
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--skip-builds", action="store_true", help="Reuse existing binaries and skip compile-time checks")
    args = parser.parse_args()

    CLEAN_CFG.mkdir(parents=True, exist_ok=True)
    results: dict[str, Any] = {
        "system": collect_sys_info(),
        "implementations": {},
    }

    impl_specs = [
        ("c23", "C23 (direct GTK4 + Adw)"),
        ("rust-gtk4", "Rust gtk4-rs (direct)"),
        ("rust-relm4", "Rust Relm4 (declarative)"),
        ("blood-direct", "Blood blood-gtk (direct)"),
        ("blood-adw-app", "Blood adw.app (declarative)"),
    ]

    if not args.skip_builds:
        builds = {
            "c23": build_c(),
            "rust-gtk4": build_rust("gtk4-rs", "rust-gtk4", "rust-gtk4-bench"),
            "rust-relm4": build_rust("Relm4", "rust-relm4", "bench-rust-relm4"),
            "blood-direct": build_blood("direct", "blood-direct", "bench_blood_direct.main", "bench_blood_direct", False),
            "blood-adw-app": build_blood("adw.app", "blood-adw-app", "bench_blood_adw_app.main", "bench_blood_adw_app", True),
        }
    else:
        builds = {
            "c23": {"binary": str(BENCH_DIR / "c" / "bench_c")},
            "rust-gtk4": {"binary": str(BENCH_DIR / "rust-gtk4" / "target" / "release" / "rust-gtk4-bench")},
            "rust-relm4": {"binary": str(BENCH_DIR / "rust-relm4" / "target" / "release" / "bench-rust-relm4")},
            "blood-direct": {"binary": str(BENCH_DIR / "blood-direct" / "bench_blood_direct_stripped")},
            "blood-adw-app": {"binary": str(BENCH_DIR / "blood-adw-app" / "bench_blood_adw_app_stripped")},
        }

    # Warm up GPU Vulkan P-state before timing startup_vulkan so the first binary is not penalized
    v_warm_env = BASE_ENV.copy()
    v_warm_env.pop("GSK_RENDERER", None)
    for _ in range(2):
        run_cmd([builds["c23"]["binary"], "--mode", "startup"], env=v_warm_env, timeout=30)
        time.sleep(0.15)
    time.sleep(0.5)

    for key, label in impl_specs:
        print(f"\n=== Benchmarking {label} ===", flush=True)
        binfo = builds[key]
        binary = Path(binfo["binary"])
        entry: dict[str, Any] = {"label": label, "build": binfo}

        print("  -> startup (cairo, 5 runs)...", flush=True)
        entry["startup_cairo"] = bench_startup(binary, "cairo", runs=5)
        print(f"     median={entry['startup_cairo']['median_ms']} ms", flush=True)

        print("  -> startup (vulkan, 5 runs)...", flush=True)
        entry["startup_vulkan"] = bench_startup(binary, "vulkan", runs=5)
        print(f"     median={entry['startup_vulkan']['median_ms']} ms", flush=True)

        print("  -> rss-hold (cairo, 100K vlist + 50 labels)...", flush=True)
        entry["rss_cairo"] = bench_rss(binary, "cairo")
        print(f"     RSS={entry['rss_cairo'].get('rss_mb')} MB, PSS={entry['rss_cairo'].get('pss_mb')} MB", flush=True)

        print("  -> rss-hold (vulkan, 100K vlist + 50 labels)...", flush=True)
        entry["rss_vulkan"] = bench_rss(binary, "vulkan")
        print(
            f"     RSS={entry['rss_vulkan'].get('rss_mb')} MB, PSS={entry['rss_vulkan'].get('pss_mb')} MB",
            flush=True,
        )

        print("  -> update-single (1000 iters x 3 trials)...", flush=True)
        entry["update_single"] = bench_updates(binary, "update-single", trials=3)
        print(f"     median={entry['update_single']['median_us']} us/iter", flush=True)

        if key == "blood-adw-app":
            print("  -> update-single-nomemo (1000 iters x 3 trials)...", flush=True)
            entry["update_single_nomemo"] = bench_updates(binary, "update-single-nomemo", trials=3)
            print(f"     median={entry['update_single_nomemo']['median_us']} us/iter", flush=True)

        print("  -> update-batch50 (1000 iters x 3 trials)...", flush=True)
        entry["update_batch50"] = bench_updates(binary, "update-batch50", trials=3)
        print(f"     median={entry['update_batch50']['median_us']} us/iter", flush=True)

        print("  -> vlist-100k (5 runs x 3 trials)...", flush=True)
        entry["vlist_100k"] = bench_vlist(binary, trials=3)
        print(
            f"     compute ERR={entry['vlist_100k']['compute_err_ms']}ms, "
            f"vulkan={entry['vlist_100k']['compute_vulkan_ms']}ms | "
            f"full ERR={entry['vlist_100k']['full_err_ms']}ms, "
            f"vulkan={entry['vlist_100k']['full_vulkan_ms']}ms",
            flush=True,
        )

        results["implementations"][key] = entry

    out_path = BENCH_DIR / "results.json"
    out_path.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    print(f"\nSaved raw results to {out_path}", flush=True)


if __name__ == "__main__":
    main()
