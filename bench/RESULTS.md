# GTK4 + Libadwaita Cross-Language Benchmark Report

A maximally optimized, scientifically fair, apples-to-apples benchmark comparing five GTK4 + Libadwaita implementations running the exact same workloads on live Wayland (both software Cairo GSK and hardware Vulkan GSK on an NVIDIA RTX 3060):

1. **C23 (direct GTK4 + Libadwaita)** — raw C baseline
2. **Rust `gtk4-rs` + `libadwaita` (direct)** — idiomatic safe Rust direct bindings
3. **Rust `Relm4` (declarative)** — idiomatic Elm/TEA over GTK4 + Libadwaita (`#[relm4::component]`, `SimpleComponent`, `view!`, `#[tracker::track]`), the direct architectural peer of `adw.app`
4. **Blood `blood-gtk` (direct)** — zero-`std.Unsafe` Blood direct bindings (`gobject` + `gtk` + `adw`)
5. **Blood `blood-gtk` (`adw.app` declarative)** — zero-`std.Unsafe` declarative Elm/TEA SoA reconciler (`adw.app`, measured both with and without `v.memo`)

Raw machine-readable data: [`results.json`](./results.json) · Automated harness: [`run_benchmarks.py`](./run_benchmarks.py)

---

## Hardware, OS & Toolchain Matrix

| Component | Details |
| --- | --- |
| **OS / Kernel** | Fedora 45 (`Linux 7.3.9-300.fc45.x86_64`, `glibc 2.44`) |
| **CPU** | AMD Ryzen 7 5700X (8C / 16T, AVX2, FMA, BMI2) |
| **GPU / Driver** | NVIDIA GeForce RTX 3060 12 GiB (Driver `620.85.02`) |
| **Display** | Live Wayland (`WAYLAND_DISPLAY=wayland-1`, clean `XDG_CONFIG_HOME=/tmp/clean-adw-cfg`) |
| **GTK / Libadwaita** | `gtk4 4.24.2`, `libadwaita-1 1.10.0` |
| **C23 Toolchain** | `clang 23.1.8` (`-std=c23 -O3 -march=native -flto=full -ffunction-sections -fdata-sections -Wl,--gc-sections -s`) |
| **Rust Toolchain** | `rustc 1.99.0` (`opt-level = 3`, `lto = "fat"`, `codegen-units = 1`, `panic = "abort"`, `strip = true`, `RUSTFLAGS="-C target-cpu=native"`; `gtk4 0.11.5`, `libadwaita 0.9.2`, `relm4 0.11.0`, `tracker 0.2`, `memchr 2.8.4`) |
| **Blood Toolchain** | `blood 0.0.22` (`blood build --release --opt 3 --lto full`, plus `strip` for stripped size) |

### Fairness & Verification Controls
- **No artificial handicaps**: C23 uses `-O3 -march=native -flto=full` + glibc AVX2 `memmem`; Rust uses `opt-level=3`, `lto="fat"`, `codegen-units=1`, `target-cpu=native`, and SIMD `memchr::memmem::Finder`; Blood uses `--release --opt 3 --lto full`.
- **Network excluded from Rust compile times**: `cargo fetch` runs before timing clean offline `cargo build --release --offline`.
- **Real 1-line code-edit incremental rebuilds**: incremental times mutate an actual string literal in `main.c` / `main.rs` / `main.blood` (forcing real codegen + LTO + link), rather than a comment-only touch.
- **Warm GPU P-state**: Vulkan startup timings run after 2 GPU warmup launches so the first binary is not penalized by cold GPU clock ramp-up.
- **Exact output verification**: every implementation asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, and on `vlist-100k` asserts exact byte-for-byte output equivalence (`matched_err == 5000`, `matched_vulkan == 16667`, `bytes_err == 618403`, `bytes_vulkan == 2101728`).

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Code Incremental Rebuild |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 2.99 s | **0.88 s** |
| **Rust `gtk4-rs` (direct)** | 364.5 KB (373,272 B) | 2,098.1 KB (2.05 MB) | 113 | 147.41 s | 4.04 s |
| **Rust `Relm4` (declarative)** | 466.9 KB (478,096 B) | 2,273.6 KB (2.22 MB) | 113 | 81.21 s | 5.57 s |
| **Blood `blood-gtk` (direct)** | 591.7 KB (605,920 B) | 592.0 KB (606,248 B) | 113 | **1.67 s** | 0.89 s |
| **Blood `adw.app` (declarative)** | 739.8 KB (757,552 B) | 740.1 KB (757,872 B) | 113 | 2.89 s | 1.14 s |

> **Note on Blood AST caching**: On a comment-only edit (no AST change), Blood's content-addressed `--db` finishes in `0.06–0.07 s`. The table above reports **real 1-line code edits** that recompile and re-link with full LTO. All 5 binaries dynamically link the exact same 113 GTK4/Libadwaita/Wayland/Vulkan system shared libraries.

---

## 2. Cold Startup to First Painted Frame

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, `AdwToolbarView` + `AdwHeaderBar` + `AdwWindowTitle` + `GtkScrolledWindow` + 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick (median of 5 runs):

| Implementation | Cairo GSK Median (min–max) | Vulkan GSK Median (min–max) |
| --- | ---: | ---: |
| **C23 (direct)** | 139.3 ms (138.2–180.7) | 370.5 ms (359.1–373.7) |
| **Rust `gtk4-rs` (direct)** | 148.5 ms (138.8–165.7) | **369.5 ms** (357.1–375.6) |
| **Rust `Relm4` (declarative)** | **134.0 ms** (132.4–142.0) | 383.4 ms (367.8–390.4) |
| **Blood `blood-gtk` (direct)** | 135.1 ms (133.8–140.0) | 385.3 ms (366.8–407.6) |
| **Blood `adw.app` (declarative)** | 148.9 ms (143.5–157.8) | 382.1 ms (377.2–605.9) |

**Takeaway**: All five implementations sit in a tight ~15 ms band on both Cairo (~134–149 ms) and hardware Vulkan (~370–385 ms). Cold startup is >95% GTK4/Libadwaita/Wayland/NVIDIA Vulkan initialization; language/framework startup overhead is essentially noise.

---

## 3. Live Memory (RAM) (50 Labels + 100,000-Row Virtualized `GtkListView`)

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames with all 100,000 synthetic rows loaded into the recycled `GtkListView`:

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | RSS | PSS | Private Dirty | Peak RSS (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **89.79 MB** | 76.07 MB | **41.12 MB** | **89.79 MB** |
| **Rust `gtk4-rs` (direct)** | 90.14 MB | **70.74 MB** | 41.34 MB | 92.37 MB |
| **Rust `Relm4` (declarative)** | 90.32 MB | 76.73 MB | 41.59 MB | 90.32 MB |
| **Blood `blood-gtk` (direct)** | 90.57 MB | 76.85 MB | 41.16 MB | 90.57 MB |
| **Blood `adw.app` (declarative)** | 122.42 MB | 93.65 MB | 72.64 MB | 122.42 MB |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | RSS | PSS | Private Dirty | Peak RSS (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **191.24 MB** | **177.15 MB** | **64.38 MB** | **206.07 MB** |
| **Rust `gtk4-rs` (direct)** | 204.85 MB | 191.68 MB | 79.39 MB | 219.68 MB |
| **Rust `Relm4` (declarative)** | 204.66 MB | 191.41 MB | 79.65 MB | 219.49 MB |
| **Blood `blood-gtk` (direct)** | 205.44 MB | 192.17 MB | 80.67 MB | 220.27 MB |
| **Blood `adw.app` (declarative)** | 230.55 MB | 203.77 MB | 106.40 MB | 245.38 MB |

**Takeaway**:
- **Blood `blood-direct` matches C23, `gtk4-rs`, and `Relm4` to within <1 MB** on Cairo (~90 MB RSS, ~41 MB Private Dirty) and matches `gtk4-rs`/`Relm4` on Vulkan (~205 MB RSS).
- **Why `blood-adw-app` uses +32 MB Private Dirty (+25–32 MB RSS) on the 100K-row `VList` workload**: in `adw.app`, `v.vlist` passes the full ~12.6 MB 100,000-row TSV buffer as a string prop (`str1`), so copies are retained simultaneously in `State.rows_tsv` (~12.6 MB), `Decl.text_pool` (~12.6 MB), `CommittedNode.str1` (~12.6 MB), and the C shim's `BloodVListState.arena` (~12.6 MB). Meanwhile C23, `gtk4-rs`, `Relm4`, and `blood-direct` drop the temporary build buffer after loading the arena. Passing `vlist` data by handle/revision instead of cloning into `Decl.text_pool` and `CommittedNode.str1` would immediately reclaim that ~32 MB in `adw.app`.

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 3 Trials)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 3 trials):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.466 µs/iter** | **24.28 µs/iter** | Zero-alloc `Bytes` + `GtkSys.label_set_text` |
| **Rust `gtk4-rs` (direct)** | 0.508 µs/iter | 25.90 µs/iter | Reused `String` + `Label::set_text` |
| **C23 (direct)** | 0.637 µs/iter | 27.54 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **2.705 µs/iter** *(2 memo skips, 1 mut)* | — | Full TEA `on` + `View` + `Reconciler.commit` |
| **Blood `adw.app` (SoA diff, no memo)** | 5.874 µs/iter *(50 nodes diffed, 1 mut)* | 34.78 µs/iter *(50 muts)* | Full TEA `on` + 50-node SoA rebuild & diff |
| **Rust `Relm4` (`#[tracker::track]`)** | 7.796 µs/iter | 31.78 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Architectural notes (transparency matters!)**:
- Among **direct bindings**, Blood `blood-direct` (`0.466 µs` / `24.28 µs`), Rust `gtk4-rs` (`0.508 µs` / `25.90 µs`), and C23 (`0.637 µs` / `27.54 µs`) are all at the GTK4 `gtk_label_set_text` floor (~0.47–0.55 µs per label). Blood's tiny edge over C23 here comes purely from `Bytes.push_u64` integer formatting vs libc `snprintf` format-string parsing; C23 with a manual integer-to-ASCII helper would match Blood's `0.47 µs`.
- Among **declarative Elm/TEA frameworks**:
  - **`adw.app` (`2.71 µs` with `v.memo`, `5.87 µs` without `v.memo`) beats `Relm4` (`7.80 µs`) by 2.9× (with memo) / 1.3× (without memo) on `update-single`** — primarily because `adw.app`'s synchronous SoA reconciler runs in-thread without bouncing every message through an async channel and `GMainContext::iteration`, whereas Relm4 dispatches `controller.emit()` through an async channel polled by GLib's `MainContext`.
  - **On `update-batch50`, `Relm4` (`31.78 µs`) beats `adw.app` (`34.78 µs`) by ~9%** because once the ~6 µs async channel dispatch is amortized across 50 label mutations, Relm4's macro-generated `view!` directly calls `label.set_text(&model.labels[j])` with zero runtime tree diffing, whereas `adw.app` allocates fresh `"Row ${j} iter ${it}"` strings, packs 50 SoA nodes into `Decl.text_pool`, and diffs all 50 nodes against `CommittedNode`.

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), 1 warmup + 5 timed runs × 3 trials (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Rust `gtk4-rs` (direct)** | **2.54 ms** | **2.17 ms** | **26.45 ms** | **25.09 ms** |
| **Rust `Relm4` (declarative)** | 2.64 ms | 2.25 ms | 27.21 ms | 27.47 ms |
| **C23 (direct)** | 7.25 ms | 3.83 ms | 31.39 ms | 32.90 ms |
| **Blood `blood-gtk` (direct)** | 6.47 ms | 5.13 ms | 31.88 ms | 30.75 ms |
| **Blood `adw.app` (declarative)** | 6.38 ms | 5.07 ms | 31.39 ms | 31.15 ms |

**Takeaway**:
- **Rust (`gtk4-rs` and `Relm4`) clearly wins pure compute** (`2.17–2.64 ms` — **2.3–2.5× faster than Blood** and **1.7–2.8× faster than C23**!) because `memchr::memmem::Finder::new(query)` hoists AVX2 SIMD needle precomputation outside the 100,000-row loop, whereas C23's libc `memmem()` pays per-call needle setup on every non-matching row and Blood's `str.contains()` runs pure-Blood scalar/byte scanning.
- **On end-to-end `GtkListView` refresh**, GTK4's `gtk_string_list_splice` + visible-row layout/binding consumes ~24–25 ms across all five implementations, bringing every language into a tight **25.1–32.9 ms** window (well within a 16–33 ms interactive filter response for 100,000 rows!).

---

## Candid Summary: Where Each Stack Wins

| Category | Winner | Why |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB` stripped) | Zero language runtime; Rust is `365–467 KB`, Blood is `592–740 KB` (includes Blood stdlib/runtime). |
| **Lowest Memory (RAM)** | **C23 / `gtk4-rs` / `Relm4` / `blood-direct`** (`~90 MB` Cairo, `~191–205 MB` Vulkan) | All four direct/arena implementations share the exact same GTK4 memory floor. `adw.app` pays `+32 MB` on the 100K-row `VList` due to caching the 12.6 MB TSV string prop in `State` + `Decl` + `CommittedNode`. |
| **Fastest Clean & Incremental Builds** | **Blood** (`1.67–2.89 s` clean, `0.89–1.14 s` incremental) & **C23** (`2.99 s` clean, `0.88 s` incremental) | Blood builds **28–88× faster from scratch** and **4.5–4.9× faster incrementally** than Rust `gtk4-rs`/`Relm4` at full LTO, while still delivering zero-`std.Unsafe` compile-time memory safety and linear GObject leak checking. |
| **Fastest Pure-Compute 100K Scan** | **Rust (`gtk4-rs` & `Relm4`)** (`2.17–2.64 ms`) | Precomputed AVX2 `memchr::memmem::Finder` crushes per-call `memmem` (C23) and pure-Blood `str.contains` by ~2–2.8×. |
| **Fastest Direct Widget Mutation** | **Blood `blood-direct` / Rust `gtk4-rs` / C23** (`0.47–0.64 µs` single, `24.3–27.5 µs` batch-50) | All three hit the GTK4 `gtk_label_set_text` floor (~0.5 µs/label) with zero meaningful language overhead. |
| **Fastest Declarative Single-Widget Update** | **Blood `adw.app` (SoA + `v.memo`)** (`2.71 µs`, or `5.87 µs` without memo) | Synchronous SoA slab diffing + O(1) `v.memo` skipping avoids Relm4's async channel + `GMainContext` round-trip (`7.80 µs`), while Relm4 edges out `adw.app` on full 50-widget batch rewrites (`31.8 µs` vs `34.8 µs`). |
