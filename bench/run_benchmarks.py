#!/usr/bin/env python3
"""
Rigorous, reproducible GTK4 + Libadwaita 6-way benchmark harness comparing:
  1. C23 (direct GTK4 + Libadwaita)
  2. C23 + .ui (GtkBuilder via C23 #embed)
  3. Rust gtk4-rs + libadwaita (direct)
  4. Rust Relm4 (declarative Elm/TEA over GTK4 + Libadwaita)
  5. Blood blood-gtk (direct gobject + gtk + adw)
  6. Blood blood-gtk (declarative adw.app)

Usage:
  python3 run_benchmarks.py [--skip-builds] [--startup-rounds 20] [--only KEY,...] [--startup-only] [--output PATH]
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

    # 1-line real code-edit incremental rebuild (median of 3 distinct edits)
    src = c_dir / "main.c"
    orig = src.read_text(encoding="utf-8")
    incr_trials: list[float] = []
    try:
        for tag in ("v2", "v3", "v4"):
            time.sleep(0.02)
            src.write_text(orig.replace('"Benchmark C23"', f'"Benchmark C23 {tag}"', 1), encoding="utf-8")
            rc, _, err, dt = run_cmd(["make", "bench_c"], cwd=c_dir)
            if rc != 0:
                raise RuntimeError(f"C incremental build failed:\n{err}")
            incr_trials.append(dt)
    finally:
        src.write_text(orig, encoding="utf-8")
    # Rebuild final clean stripped binary
    run_cmd(["make", "-B", "bench_c"], cwd=c_dir)

    return {
        "binary": str(bin_stripped),
        "stripped_bytes": bin_stripped.stat().st_size,
        "unstripped_bytes": bin_unstripped.stat().st_size,
        "ldd_count": count_ldd_libs(bin_stripped),
        "clean_build_s": round(clean_s, 3),
        "incr_build_s": round(statistics.median(incr_trials), 3),
        "incr_build_trials_s": [round(x, 3) for x in incr_trials],
    }


def build_c_ui() -> dict[str, Any]:
    print("[build] C23 + .ui (clang -std=c23 -O3 -march=native -flto=full, #embed window.ui)...", flush=True)
    c_dir = BENCH_DIR / "c-ui"
    bin_stripped = c_dir / "bench_c_ui"
    bin_unstripped = c_dir / "bench_c_ui_unstripped"
    for p in (bin_stripped, bin_unstripped):
        if p.exists():
            p.unlink()

    rc, _, err, clean_s = run_cmd(["make", "bench_c_ui"], cwd=c_dir)
    if rc != 0:
        raise RuntimeError(f"C + .ui clean build failed:\n{err}")

    rc, _, err, _ = run_cmd(["make", "bench_c_ui_unstripped"], cwd=c_dir)
    if rc != 0:
        raise RuntimeError(f"C + .ui unstripped build failed:\n{err}")

    # 1-line real .ui edit incremental rebuild (median of 3 distinct edits)
    ui_src = c_dir / "window.ui"
    orig = ui_src.read_text(encoding="utf-8")
    incr_trials: list[float] = []
    try:
        for tag in ("v2", "v3", "v4"):
            time.sleep(0.02)
            ui_src.write_text(orig.replace(">Benchmark C23 + .ui<", f">Benchmark C23 + .ui {tag}<", 1), encoding="utf-8")
            rc, out, err, dt = run_cmd(["make", "bench_c_ui"], cwd=c_dir)
            if rc != 0:
                raise RuntimeError(f"C + .ui incremental build failed:\n{err}")
            if "up to date" in out:
                raise RuntimeError(f"C + .ui incremental build was a no-op:\n{out}")
            incr_trials.append(dt)
    finally:
        ui_src.write_text(orig, encoding="utf-8")
    # Rebuild final clean stripped binary
    rc, _, err, _ = run_cmd(["make", "-B", "bench_c_ui"], cwd=c_dir)
    if rc != 0:
        raise RuntimeError(f"C + .ui restore build failed:\n{err}")

    return {
        "binary": str(bin_stripped),
        "stripped_bytes": bin_stripped.stat().st_size,
        "unstripped_bytes": bin_unstripped.stat().st_size,
        "ldd_count": count_ldd_libs(bin_stripped),
        "clean_build_s": round(clean_s, 3),
        "incr_build_s": round(statistics.median(incr_trials), 3),
        "incr_build_trials_s": [round(x, 3) for x in incr_trials],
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

    # 1-line real code-edit incremental rebuild (median of 3 distinct edits)
    src = r_dir / "src" / "main.rs"
    old_lit = '"Benchmark Rust gtk4-rs"' if subdir == "rust-gtk4" else '"Benchmark Relm4"'
    orig = src.read_text(encoding="utf-8")
    incr_trials: list[float] = []
    try:
        for tag in ("v2", "v3", "v4"):
            time.sleep(0.02)
            src.write_text(orig.replace(old_lit, old_lit[:-1] + f' {tag}"', 1), encoding="utf-8")
            rc, _, err, dt = run_cmd(["cargo", "build", "--release", "--offline"], cwd=r_dir, env=rust_env, timeout=900)
            if rc != 0:
                raise RuntimeError(f"Rust {name} incremental build failed:\n{err}")
            incr_trials.append(dt)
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
        "incr_build_s": round(statistics.median(incr_trials), 3),
        "incr_build_trials_s": [round(x, 3) for x in incr_trials],
    }


def build_blood(name: str, subdir: str, entry: str, bin_name: str, include_adw_app: bool) -> dict[str, Any]:
    print(f"[build] Blood {name} (BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build --release --opt 3 --lto full --strip-blame)...", flush=True)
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
        "--release", "--opt", "3", "--lto", "full", "--strip-blame",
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

    # 1-line real code-edit incremental rebuild (warm --db, median of 3 distinct edits)
    staged_src = ws_dir / subdir / "main.blood"
    old_lit = '"Benchmark Blood Direct"' if subdir == "blood-direct" else '"Benchmark Blood adw.app"'
    orig = staged_src.read_text(encoding="utf-8")
    incr_trials: list[float] = []
    try:
        for tag in ("v2", "v3", "v4"):
            time.sleep(0.02)
            staged_src.write_text(orig.replace(old_lit, old_lit[:-1] + f' {tag}"', 1), encoding="utf-8")
            rc, out, err, dt = run_cmd(build_cmd, cwd=ws_dir, env=blood_env, timeout=600)
            if rc != 0:
                raise RuntimeError(f"Blood {name} incremental build failed:\n{out}\n{err}")
            incr_trials.append(dt)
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
        "incr_build_s": round(statistics.median(incr_trials), 3),
        "incr_build_trials_s": [round(x, 3) for x in incr_trials],
    }


def percentile(sorted_vals: list[float], p: float) -> float:
    """Linear-interpolated percentile (p in [0, 100]) on a non-empty sorted list."""
    n = len(sorted_vals)
    if n == 1:
        return sorted_vals[0]
    idx = (p / 100.0) * (n - 1)
    lo = int(idx)
    hi = min(lo + 1, n - 1)
    frac = idx - lo
    return sorted_vals[lo] + frac * (sorted_vals[hi] - sorted_vals[lo])


def bench_startup_interleaved(
    binaries_by_key: dict[str, Path],
    renderer: str,
    rounds: int = 20,
) -> dict[str, dict[str, Any]]:
    env = BASE_ENV.copy()
    if renderer == "cairo":
        env["GSK_RENDERER"] = "cairo"
    else:
        env.pop("GSK_RENDERER", None)

    keys = list(binaries_by_key.keys())
    if not keys:
        return {}

    # Warm up GPU Vulkan P-state before Vulkan rounds (3 warmup launches across binaries)
    if renderer == "vulkan":
        print("  [warmup] Vulkan GPU P-state (3 launches across binaries)...", flush=True)
        for w in range(3):
            wk = keys[w % len(keys)]
            binary = binaries_by_key[wk]
            rc, out, err, _ = run_cmd([str(binary), "--mode", "startup"], env=env, timeout=30)
            if rc != 0:
                raise RuntimeError(f"startup warmup ({renderer}) failed for {binary}:\n{out}\n{err}")
            data = parse_bench_json(out)
            assert data["width"] == 800 and data["height"] == 600 and data["frames"] >= 1, f"Bad warmup startup: {data}"
            time.sleep(0.12)
        time.sleep(0.4)

    samples_by_key: dict[str, list[float]] = {k: [] for k in keys}
    for r in range(rounds):
        order = keys[r % len(keys):] + keys[:r % len(keys)]
        round_vals: list[str] = []
        for k in order:
            binary = binaries_by_key[k]
            rc, out, err, _ = run_cmd([str(binary), "--mode", "startup"], env=env, timeout=30)
            if rc != 0:
                raise RuntimeError(f"startup ({renderer}, round {r + 1}/{rounds}) failed for {binary}:\n{out}\n{err}")
            data = parse_bench_json(out)
            assert data["width"] == 800 and data["height"] == 600 and data["frames"] >= 1, f"Bad startup: {data}"
            elapsed = float(data["elapsed_ms"])
            samples_by_key[k].append(elapsed)
            round_vals.append(f"{k}={elapsed:.1f}")
            time.sleep(0.12)
        print(f"  [startup/{renderer} {r + 1:2d}/{rounds}] " + "  ".join(round_vals), flush=True)

    stats_by_key: dict[str, dict[str, Any]] = {}
    for k in keys:
        samples = samples_by_key[k]
        sorted_s = sorted(samples)
        trimmed = sorted_s[2:-2] if len(sorted_s) >= 10 else sorted_s
        stats_by_key[k] = {
            "samples_ms": [round(x, 3) for x in samples],
            "rounds": len(samples),
            "median_ms": round(statistics.median(samples), 3),
            "trimmed_mean_ms": round(statistics.mean(trimmed), 3),
            "mean_ms": round(statistics.mean(samples), 3),
            "p10_ms": round(percentile(sorted_s, 10.0), 3),
            "p90_ms": round(percentile(sorted_s, 90.0), 3),
            "min_ms": round(sorted_s[0], 3),
            "max_ms": round(sorted_s[-1], 3),
        }
    return stats_by_key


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



def compute_rss_delta(full: dict[str, Any], base: dict[str, Any]) -> dict[str, float]:
    delta: dict[str, float] = {}
    for k in ("rss_mb", "pss_mb", "private_dirty_mb", "vmhwm_mb"):
        if k in full and k in base:
            delta[k] = round(full[k] - base[k], 2)
    return delta


def bench_rss(
    binary: Path,
    renderer: str,
    mode: str = "rss-hold",
    expected_rows: int = 100000,
) -> dict[str, Any]:
    env = BASE_ENV.copy()
    if renderer == "cairo":
        env["GSK_RENDERER"] = "cairo"
    else:
        env.pop("GSK_RENDERER", None)

    proc = subprocess.Popen(
        [str(binary), "--mode", mode],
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
        raise RuntimeError(f"{mode} ({renderer}) never printed READY for {binary}:\n{''.join(lines)}\n{err}")

    time.sleep(0.5)
    mem = read_proc_mem(pid)

    rest_out, err = proc.communicate(timeout=15)
    if proc.returncode != 0:
        raise RuntimeError(f"{mode} ({renderer}) failed for {binary}:\n{err}")
    data = parse_bench_json("".join(lines) + rest_out)
    assert data["mode"] == mode and data["rows"] == expected_rows and data["frames"] >= 5, f"Bad {mode}: {data}"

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
    parser.add_argument("--startup-rounds", type=int, default=20, help="Interleaved round-robin startup rounds (default: 20)")
    parser.add_argument(
        "--only",
        type=str,
        default="",
        help="Comma-separated subset of impl keys to run (e.g. c23,c23-ui)",
    )
    parser.add_argument(
        "--startup-only",
        action="store_true",
        help="Run only interleaved Cairo & Vulkan startup benchmarks",
    )
    parser.add_argument(
        "--output",
        type=str,
        default=str(BENCH_DIR / "results.json"),
        help="Output JSON path (default: bench/results.json)",
    )
    args = parser.parse_args()

    if args.startup_rounds < 1:
        parser.error("--startup-rounds must be >= 1")

    CLEAN_CFG.mkdir(parents=True, exist_ok=True)
    results: dict[str, Any] = {
        "system": collect_sys_info(),
        "implementations": {},
    }

    impl_specs = [
        ("c23", "C23 (direct GTK4 + Adw)"),
        ("c23-ui", "C23 + .ui (GtkBuilder)"),
        ("rust-gtk4", "Rust gtk4-rs (direct)"),
        ("rust-relm4", "Rust Relm4 (declarative)"),
        ("blood-direct", "Blood blood-gtk (direct)"),
        ("blood-adw-app", "Blood adw.app (declarative)"),
    ]

    valid_keys = {k for k, _ in impl_specs}
    if args.only:
        requested = [k.strip() for k in args.only.split(",") if k.strip()]
        unknown = [k for k in requested if k not in valid_keys]
        if unknown:
            parser.error(f"Unknown --only key(s): {', '.join(unknown)}. Valid: {', '.join(k for k, _ in impl_specs)}")
        requested_set = set(requested)
        active_specs = [(k, lbl) for k, lbl in impl_specs if k in requested_set]
    else:
        active_specs = impl_specs

    builders = {
        "c23": build_c,
        "c23-ui": build_c_ui,
        "rust-gtk4": lambda: build_rust("gtk4-rs", "rust-gtk4", "rust-gtk4-bench"),
        "rust-relm4": lambda: build_rust("Relm4", "rust-relm4", "bench-rust-relm4"),
        "blood-direct": lambda: build_blood("direct", "blood-direct", "bench_blood_direct.main", "bench_blood_direct", False),
        "blood-adw-app": lambda: build_blood("adw.app", "blood-adw-app", "bench_blood_adw_app.main", "bench_blood_adw_app", True),
    }

    default_binaries = {
        "c23": str(BENCH_DIR / "c" / "bench_c"),
        "c23-ui": str(BENCH_DIR / "c-ui" / "bench_c_ui"),
        "rust-gtk4": str(BENCH_DIR / "rust-gtk4" / "target" / "release" / "rust-gtk4-bench"),
        "rust-relm4": str(BENCH_DIR / "rust-relm4" / "target" / "release" / "bench-rust-relm4"),
        "blood-direct": str(BENCH_DIR / "blood-direct" / "bench_blood_direct_stripped"),
        "blood-adw-app": str(BENCH_DIR / "blood-adw-app" / "bench_blood_adw_app_stripped"),
    }

    if not args.skip_builds:
        builds = {key: builders[key]() for key, _ in active_specs}
    else:
        builds = {key: {"binary": default_binaries[key]} for key, _ in active_specs}

    for key, label in active_specs:
        results["implementations"][key] = {"label": label, "build": builds[key]}

    binaries_by_key = {key: Path(builds[key]["binary"]) for key, _ in active_specs}

    # Interleaved round-robin startup benchmarks (Cairo, then Vulkan)
    print(f"\n=== Interleaved Startup (Cairo, {args.startup_rounds} rounds x {len(active_specs)} impls) ===", flush=True)
    cairo_startups = bench_startup_interleaved(binaries_by_key, "cairo", rounds=args.startup_rounds)
    for key, label in active_specs:
        st = cairo_startups[key]
        results["implementations"][key]["startup_cairo"] = st
        print(
            f"  {label:30s} median={st['median_ms']:7.3f} ms  trimmed={st['trimmed_mean_ms']:7.3f} ms  "
            f"p10={st['p10_ms']:7.3f}  p90={st['p90_ms']:7.3f}",
            flush=True,
        )

    print(f"\n=== Interleaved Startup (Vulkan, {args.startup_rounds} rounds x {len(active_specs)} impls) ===", flush=True)
    vulkan_startups = bench_startup_interleaved(binaries_by_key, "vulkan", rounds=args.startup_rounds)
    for key, label in active_specs:
        st = vulkan_startups[key]
        results["implementations"][key]["startup_vulkan"] = st
        print(
            f"  {label:30s} median={st['median_ms']:7.3f} ms  trimmed={st['trimmed_mean_ms']:7.3f} ms  "
            f"p10={st['p10_ms']:7.3f}  p90={st['p90_ms']:7.3f}",
            flush=True,
        )

    if not args.startup_only:
        for key, label in active_specs:
            print(f"\n=== Benchmarking {label} ===", flush=True)
            binary = binaries_by_key[key]
            entry = results["implementations"][key]

            print("  -> rss-base / rss-hold (cairo & vulkan)...", flush=True)
            entry["rss_base_cairo"] = bench_rss(binary, "cairo", "rss-base", 0)
            entry["rss_base_vulkan"] = bench_rss(binary, "vulkan", "rss-base", 0)
            entry["rss_cairo"] = bench_rss(binary, "cairo", "rss-hold", 100000)
            entry["rss_vulkan"] = bench_rss(binary, "vulkan", "rss-hold", 100000)
            entry["rss_delta_cairo"] = compute_rss_delta(entry["rss_cairo"], entry["rss_base_cairo"])
            entry["rss_delta_vulkan"] = compute_rss_delta(entry["rss_vulkan"], entry["rss_base_vulkan"])
            print(
                f"     Cairo  | base: RSS={entry['rss_base_cairo'].get('rss_mb')} MB (PSS={entry['rss_base_cairo'].get('pss_mb')} MB, Dirty={entry['rss_base_cairo'].get('private_dirty_mb')} MB) | "
                f"100K: RSS={entry['rss_cairo'].get('rss_mb')} MB (PSS={entry['rss_cairo'].get('pss_mb')} MB, Dirty={entry['rss_cairo'].get('private_dirty_mb')} MB) | "
                f"delta: {entry['rss_delta_cairo'].get('rss_mb', 0.0):+.2f} MB RSS / {entry['rss_delta_cairo'].get('pss_mb', 0.0):+.2f} MB PSS / {entry['rss_delta_cairo'].get('private_dirty_mb', 0.0):+.2f} MB Dirty",
                flush=True,
            )
            print(
                f"     Vulkan | base: RSS={entry['rss_base_vulkan'].get('rss_mb')} MB (PSS={entry['rss_base_vulkan'].get('pss_mb')} MB, Dirty={entry['rss_base_vulkan'].get('private_dirty_mb')} MB) | "
                f"100K: RSS={entry['rss_vulkan'].get('rss_mb')} MB (PSS={entry['rss_vulkan'].get('pss_mb')} MB, Dirty={entry['rss_vulkan'].get('private_dirty_mb')} MB) | "
                f"delta: {entry['rss_delta_vulkan'].get('rss_mb', 0.0):+.2f} MB RSS / {entry['rss_delta_vulkan'].get('pss_mb', 0.0):+.2f} MB PSS / {entry['rss_delta_vulkan'].get('private_dirty_mb', 0.0):+.2f} MB Dirty",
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

    out_path = Path(args.output)
    out_path.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    print(f"\nSaved raw results to {out_path}", flush=True)


if __name__ == "__main__":
    main()
