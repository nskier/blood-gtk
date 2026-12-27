# GTK4 + Libadwaita Cross-Language 6-Way Benchmark Report

A stack-optimized 6-way benchmark comparing **six** GTK4 + Libadwaita implementations running the same end-to-end workloads on live Wayland (both `GSK_RENDERER=cairo` and default Vulkan GSK on an NVIDIA RTX 3060) on **Blood `0.0.25`**:

1. **C23 (direct GTK4 + Libadwaita)** — raw imperative C baseline (`-std=c23 -O3 -march=native -flto=full`)
2. **C23 + `.ui` (`GtkBuilder` template)** — idiomatic GNOME C23 workflow using C23 `#embed "window.ui"` + `gtk_builder_new_from_string` (`-std=c23 -O3 -march=native -flto=full`)
3. **Rust `gtk4-rs` + `libadwaita` (direct)** — idiomatic safe Rust direct bindings (`opt-level=3`, `lto="fat"`, `target-cpu=native`, `memchr` AVX2)
4. **Rust `Relm4` (declarative)** — idiomatic Elm/TEA over GTK4 + Libadwaita (`#[relm4::component]`, `SimpleComponent`, `view!`, `#[tracker::track]`), the direct architectural peer of `adw.app`
5. **Blood `blood-gtk` (direct)** — zero-`std.Unsafe` Blood direct bindings (`gobject` + `gtk` + `adw`) using `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, direct `libgtk-4`/`libadwaita-1` FFI, `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, `@overflow(wrap)`, SWAR `blood_gtk_label_set_text`, and fused-AVX2 / LZ4 block-compressed zero-GObject `BloodVListModel`
6. **Blood `blood-gtk` (`adw.app` declarative)** — zero-`std.Unsafe` declarative Elm/TEA SoA `HotNode` + flat steady-frame reconciler with true O(1) lazy `v.memo` skipping (measured both with and without `v.memo`)

Raw machine-readable data: [`results.json`](./results.json) · Automated harness: [`run_benchmarks.py`](./run_benchmarks.py)

---

## Hardware, OS & Toolchain Matrix

| Component | Details |
| --- | --- |
| **OS / Kernel** | Fedora 45 (`Linux 7.3.9-300.fc45.x86_64`, `glibc 2.44`) |
| **CPU** | AMD Ryzen 7 5700X (8C / 16T, Zen 3 — AVX2, FMA, BMI2) |
| **GPU / Driver** | NVIDIA GeForce RTX 3060 (Driver `620.85.02`) |
| **Display** | Live Wayland (`WAYLAND_DISPLAY=wayland-1`, clean `XDG_CONFIG_HOME=/tmp/clean-adw-cfg`) |
| **GTK / Libadwaita** | `gtk4 4.24.2`, `libadwaita-1 1.10.0` |
| **C23 Toolchain** | `clang 23.1.8` (`-std=c23 -O3 -march=native -flto=full -ffunction-sections -fdata-sections -Wl,--gc-sections -s`) |
| **Rust Toolchain** | `rustc 1.99.0` (`opt-level = 3`, `lto = "fat"`, `codegen-units = 1`, `panic = "abort"`, `strip = true`, `RUSTFLAGS="-C target-cpu=native"`; `gtk4 0.11.5`, `libadwaita 0.9.2`, `relm4 0.11.0`, `tracker 0.2`, `memchr 2.8.4`) |
| **Blood Toolchain** | `blood 0.0.25` (`BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build --release --opt 3 --lto full --strip-blame`, plus `strip` for stripped size) |

### Scope, Controls & Caveats
- **Maximum optimization on every stack**: C23 and C23 + `.ui` use `-O3 -march=native -flto=full -s` + glibc AVX2 `memmem`; Rust uses `opt-level=3`, `lto="fat"`, `codegen-units=1`, `panic="abort"`, `strip=true`, `target-cpu=native`, `#[tracker::track]`, and AVX2 `memchr::memmem::Finder`; Blood uses `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, `--release --opt 3 --lto full --strip-blame`, single-threaded `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, and `@overflow(wrap)`.
- **Stack-specific list model vs matched algorithm**: every implementation scans all 100,000 synthetic rows single-threaded and formats every matching row (`matched_err == 5000`, `matched_vulkan == 16667`, `bytes_err == 618403`, `bytes_vulkan == 2101728`). For the GTK list-view update and 100K memory rows, C and Rust use standard `GtkStringList` replacement (`gtk_string_list_splice`), whereas Blood uses its custom zero-GObject-per-row `BloodVListModel` (packed arena + LZ4 block compression above 2.5 MB + weak-ref live-item identity table). This measures each stack's idiomatic optimized list path rather than identical `GListModel` implementations.
- **Declarative dispatch path difference**: `blood-adw-app` drives `on` + `View.reset` + `Reconciler.commit_view` directly in the loop (reported both with `v.memo` at `0.837 µs` and without `v.memo` at `1.992 µs`), whereas `Relm4` dispatches via `controller.emit` + `GMainContext::iteration` (`9.065 µs`). Both include native `gtk_label_set_text` mutation; `Relm4` also pays its standard channel + GLib context poll overhead.
- **20-round interleaved startup**: both Cairo and Vulkan cold startup run 20 round-robin rounds across all 6 binaries with rotated execution order (`(round + i) % 6`) after GPU P-state warmup. Because all six implementations cluster within ~1.9 ms on Cairo and ~9 ms on Vulkan, cold startup is dominated (>98%) by GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime differences.
- **Transparent RAM separation (`rss-base` vs `rss-hold` vs `rss-delta`)**: every implementation is measured BOTH as an idle 50-label window (`rss-base`, 0 list rows — exposing GTK4/Libadwaita/Vulkan/LLVM's fixed floor) AND with all 100,000 rows loaded (`rss-hold`), reporting the **Net 100K Workload Delta (`100K − base`)**. Note that the synthetic log corpus is highly repetitive, which favors `BloodVListModel`'s LZ4 block compression in `rss-hold` (filtered `ERR`/`vulkan` payloads are below the 2.5 MB threshold and uncompressed).
- **Median-of-3 real incremental rebuilds**: mutates an actual string literal / `.ui` title across 3 distinct edits (`v2`, `v3`, `v4`) so cached hits cannot skew results.
- **Harness assertions**: every binary asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, `rows == 0` (`rss-base`), `rows == 100000` (`rss-hold`), and matched row/byte counts. Native shim ASan+UBSan and ABI verification live separately in `tests/run_native_checks.sh`.

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Incremental Rebuild *(med. of 3)* |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 1.42 s | **0.96 s** |
| **C23 + `.ui` (`GtkBuilder`)** | 43.4 KB (44,400 B) | 48.3 KB (49,480 B) | 113 | **1.25 s** | 1.18 s |
| **Rust `gtk4-rs` (direct)** | 365.5 KB (374,288 B) | 2,080.0 KB (2.03 MB) | 113 | 89.87 s | 6.59 s |
| **Rust `Relm4` (declarative)** | 469.7 KB (480,936 B) | 2,256.8 KB (2.20 MB) | 113 | 78.83 s | 5.31 s |
| **Blood `blood-gtk` (direct)** | 222.6 KB (227,984 B) | 223.0 KB (228,384 B) | 113 | 6.44 s | 1.57 s |
| **Blood `adw.app` (declarative)** | 350.6 KB (359,056 B) | 351.0 KB (359,456 B) | 113 | 4.95 s | 1.89 s |

**Workspace `blood check` (all 14 packages, 2,609 GIR bindings, Blood `0.0.25`):**
- **Cold (fresh `--db`, median of 3):** **`5.21 s`** (`[5.210, 4.987, 5.528]`)
- **Warm (cached `--db`, median of 3):** **`0.010 s`** (`[0.010, 0.009, 0.010]`)

**Key highlights**:
- **Smaller than Rust in both tiers:** Declarative `blood-adw-app` (`350.6 KB`) is **14.9 KB smaller than direct imperative `Rust gtk4-rs` (`365.5 KB`)** and **119.1 KB (-25.4%) smaller than `Rust Relm4` (`469.7 KB`)**; `blood-direct` (`222.6 KB`) is **142.9 KB (-39.1%) smaller than `Rust gtk4-rs`** (C shims in `pkg/gtk` currently link all 4 C translation units until Blood supports `-ffunction-sections -fdata-sections` on `c_sources`, tracked in `anomalyco/blood#8343`). C23 (`27.4 KB`) and C23 + `.ui` (`43.4 KB`) remain smallest overall because C links zero language runtime.
- **Build speed:** Full-LTO clean Blood builds (`4.95–6.44 s`) are **12–18× faster than Rust** (`78.83–89.87 s`), and uncached median-of-3 full-LTO incremental rebuilds (`1.57–1.89 s`) are **2.8–4.2× faster than Rust** (`5.31–6.59 s`).

---

## 2. Cold Startup to First Painted Frame (20 Interleaved Round-Robin Rounds)

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick across **20 interleaved rounds** (order rotated every round):

| Implementation | Cairo Median | Cairo Trimmed Mean | Cairo p10–p90 | Vulkan Median | Vulkan Trimmed Mean | Vulkan p10–p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **140.7 ms** | **141.2 ms** | 139.1–**146.8 ms** | 383.6 ms | 385.5 ms | 372.4–406.7 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 141.0 ms | 142.7 ms | 138.9–158.7 ms | 387.9 ms | 389.1 ms | 377.1–**403.2 ms** |
| **Rust `gtk4-rs` (direct)** | 141.7 ms | 142.2 ms | 137.3–149.2 ms | 386.2 ms | 389.1 ms | **369.3**–428.0 ms |
| **Rust `Relm4` (declarative)** | 141.8 ms | 143.2 ms | **137.2**–157.5 ms | 384.2 ms | **385.3 ms** | 370.1–425.7 ms |
| **Blood `blood-gtk` (direct)** | 141.6 ms | 143.8 ms | 138.2–156.2 ms | **383.2 ms** | 386.5 ms | 369.5–406.6 ms |
| **Blood `adw.app` (declarative)** | 142.6 ms | 143.6 ms | 138.2–153.6 ms | 392.3 ms | 391.2 ms | 371.8–409.3 ms |

**Takeaway**: All six stacks cluster tightly on cold startup — within a **1.9 ms** band on Cairo (`140.7–142.6 ms`) and **9.1 ms** on Vulkan (`383.2–392.3 ms`), with Blood `direct` (`383.2 ms`) lowest on the 20-round Vulkan median. Cold startup is >98% GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime overhead.

---

## 3. Live Memory (RAM) — Idle Baseline vs 100K Rows vs Net Workload Delta

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames for BOTH:
- **`rss-base`**: idle `800×600` 50-label window (0 list rows — measures GTK4 + Libadwaita + Vulkan/LLVM fixed floor), and
- **`rss-hold`**: the exact same app with **100,000 synthetic rows** loaded into the recycled `GtkListView`, plus
- **Net 100K Workload Delta (`100K − base`)**: isolates the true memory cost of each stack's 100K list workload.

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 63.99 MB *(13.27)* | 92.63 MB *(42.16)* | +28.64 MB | +28.89 MB | 92.63 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 63.93 MB *(13.36)* | 92.91 MB *(42.23)* | +28.98 MB | +28.87 MB | 92.91 MB |
| **Rust `gtk4-rs` (direct)** | 64.26 MB *(13.42)* | 93.14 MB *(42.41)* | +28.88 MB | +28.99 MB | 93.14 MB |
| **Rust `Relm4` (declarative)** | 64.48 MB *(13.41)* | 93.25 MB *(42.42)* | +28.77 MB | +29.01 MB | 93.25 MB |
| **Blood `blood-gtk` (direct)** | **62.42 MB** *(**11.86**)* | 72.34 MB *(**21.25**)* | +9.92 MB | **+9.39 MB** | 72.34 MB |
| **Blood `adw.app` (declarative)** | 63.03 MB *(11.95)* | **72.27 MB** *(21.34)* | **+9.24 MB** | **+9.39 MB** | **72.27 MB** |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 162.46 MB *(34.87)* | 191.56 MB *(64.01)* | +29.10 MB | +29.14 MB | 206.39 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 162.57 MB *(34.82)* | 191.50 MB *(64.34)* | +28.93 MB | +29.52 MB | 206.33 MB |
| **Rust `gtk4-rs` (direct)** | 161.70 MB *(34.49)* | 191.52 MB *(63.95)* | +29.82 MB | +29.46 MB | 206.35 MB |
| **Rust `Relm4` (declarative)** | 162.93 MB *(34.93)* | 191.93 MB *(64.02)* | +29.00 MB | +29.09 MB | 206.75 MB |
| **Blood `blood-gtk` (direct)** | 161.31 MB *(**33.28**)* | **170.51 MB** *(**42.86**)* | **+9.20 MB** | +9.58 MB | **185.34 MB** |
| **Blood `adw.app` (declarative)** | **161.04 MB** *(33.34)* | 170.92 MB *(42.90)* | +9.88 MB | **+9.56 MB** | 185.75 MB |

**Why Blood uses 3.0–3.1× less Net 100K Workload RAM (~20–21 MB less total RSS, ~19.5–20 MB less Private Dirty) than C23 and Rust**:
1. **Idle baseline (`rss-base`)**: GTK4, Libadwaita, fonts, and the Vulkan/LLVM stack account for the fixed `~62–64 MB` (Cairo) / `~161–163 MB` (Vulkan) floor across all six stacks. Blood's `std.mem.trim_heap()` + lazy event buffers keep private heap lean (`11.9 MB` Cairo Dirty vs `13.3–13.4 MB`; `33.3 MB` Vulkan Dirty vs `34.5–34.9 MB`).
2. **100K virtualized list (`rss-hold`)**: `BloodVListModel` eliminates both GTK's 100,000 `GtkStringObject` GObjects (~10 MB) and the uncompressed 11.89 MiB raw text arena + 400 KB offset table via **transparent headerless LZ4 block compression** (256-row blocks, raw fallback for incompressible blocks, 4-slot viewport decode cache, thresholded at `> 2.5 MB` so filtered `vlist-100k` payloads stay uncompressed).
3. **Result**: Net 100K workload `Private_Dirty` is **`+9.39 MB` (Cairo) / `+9.56–9.58 MB` (Vulkan)** — **3.0–3.1× smaller** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` (`+28.9–29.5 MB`).

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 3 Trials)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 3 trials):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.467 µs/iter** | 24.37 µs/iter | SWAR `blood_gtk_label_set_text` (0 PLT `memcpy`/`memchr`) |
| **Rust `gtk4-rs` (direct)** | 0.494 µs/iter | 27.66 µs/iter | Reused `String` + `Label::set_text` |
| **C23 (direct)** | 0.529 µs/iter | 28.50 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **C23 + `.ui` (`GtkBuilder`)** | 0.627 µs/iter | 29.27 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **0.837 µs/iter** *(2 lazy O(1) skips, 1 mut)* | — | Flat `try_commit_flat` + true O(1) lazy `v.memo` + inline `<=16B` text |
| **Blood `adw.app` (SoA diff, no memo)** | 1.992 µs/iter *(50 nodes diffed, 1 mut)* | **24.35 µs/iter** *(50 muts)* | Zero-recursion flat `HotNode` stream + `View.reset`/`commit_view` |
| **Rust `Relm4` (`#[tracker::track]`)** | 9.065 µs/iter | 42.35 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Takeaway**:
- **Direct tier**: **Blood `direct` leads `update-single` (`0.467 µs`)**, ahead of Rust `gtk4-rs` (`0.494 µs`), C23 (`0.529 µs`), and C23 + `.ui` (`0.627 µs`).
- **Declarative Elm/TEA tier**:
  - **`adw.app` with `v.memo` (`0.837 µs`) is 10.8× faster than Rust `Relm4` (`9.065 µs`)** — **370 ns** above raw `gtk_label_set_text`.
  - **Without `v.memo` (`1.992 µs`, diffing all 50 nodes every frame)**, `adw.app` is **4.5× faster than `Relm4` with `#[tracker::track]`**.
  - **On `update-batch50` (`24.35 µs`)**, declarative `adw.app` ties `blood-direct` (`24.37 µs`) and beats direct `Rust gtk4-rs` (`27.66 µs`), `C23` (`28.50 µs`), `C23 + .ui` (`29.27 µs`), and `Rust Relm4` (`42.35 µs`).

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), single-threaded, 1 warmup + 5 timed runs × 3 trials (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Blood `blood-gtk` (direct)** | **0.847 ms** | **0.952 ms** | 8.594 ms | 2.035 ms |
| **Blood `adw.app` (declarative)** | 0.922 ms | 1.040 ms | **8.028 ms** | **1.896 ms** |
| **Rust `gtk4-rs` (direct)** | 2.684 ms | 2.255 ms | 75.064 ms | 75.548 ms |
| **Rust `Relm4` (declarative)** | 2.756 ms | 2.332 ms | 75.739 ms | 76.844 ms |
| **C23 (direct)** | 5.207 ms | 3.246 ms | 78.768 ms | 79.020 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 5.421 ms | 3.389 ms | 77.972 ms | 78.759 ms |

**Takeaway**:
- **Sub-millisecond single-threaded 100K compute (`0.847 / 0.952 ms`)**: **2.4–3.2× faster than Rust `memchr` AVX2** and **3.4–6.1× faster than C23**.
- **End-to-end live `GtkListView` refresh** (model update + main-context drain): **9–41× faster** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` using `GtkStringList`.

---

## Summary: Where Each Stack Wins

| Category | Winner | Result |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB`) / **C23 + `.ui`** (`43.4 KB`); **Blood beats Rust** | Blood **`222.6 KB`** direct / **`350.6 KB`** declarative (smaller than direct Rust `gtk4-rs` `365.5 KB` and `Relm4` `469.7 KB`) |
| **Fastest Clean & Incremental Builds** | **C23 / C23 + `.ui`** (`1.25–1.42 s` clean, `0.96–1.18 s` incr); **Blood crushes Rust** | Blood **`4.95–6.44 s` clean** (**12–18× faster than Rust**), **`1.57–1.89 s` incr** (**2.8–4.2× faster than Rust**); workspace `blood check`: **`5.21 s` cold / `0.010 s` warm** |
| **Cold Startup (20× Interleaved)** | **C23** (Cairo `140.7 ms`) / **Blood `direct`** (Vulkan `383.2 ms`) | All 6 tied within `1.9 ms` on Cairo and `9.1 ms` on Vulkan |
| **Lowest 100K RAM (Cairo & Vulkan)** | **Blood** (`direct` & `adw.app`) | 100K **`72.3 / 170.5 MB`** (**~20–21 MB less**), **Net 100K Delta `+9.4 / +9.6 MB` Dirty** (**3.0–3.1× less net RAM** than C23 & Rust) |
| **Fastest Direct Widget Updates** | **Blood `direct`** | **`0.467 µs`** single / `24.37 µs` batch-50 |
| **Fastest Declarative Widget Updates** | **Blood `adw.app`** | **`0.837 µs`** single memo (**10.8× vs Relm4**), `1.992 µs` no-memo (**4.5× vs Relm4**), **`24.35 µs`** batch-50 (**#1 overall**) |
| **Fastest 100K Compute & Live `GtkListView`** | **Blood** (`direct` & `adw.app`) | **`0.85 / 0.95 ms`** compute (**2.4–6.1× faster**), **`8.03 / 1.90 ms`** live `GtkListView` (**9–41× faster**) |
