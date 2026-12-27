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
- **Declarative dispatch path difference**: `blood-adw-app` drives `on` + `View.reset` + `Reconciler.commit_view` directly in the loop (reported both with `v.memo` at `0.818 µs` and without `v.memo` at `1.725 µs`), whereas `Relm4` dispatches via `controller.emit` + `GMainContext::iteration` (`9.265 µs`). Both include native `gtk_label_set_text` mutation; `Relm4` also pays its standard channel + GLib context poll overhead.
- **20-round interleaved startup**: both Cairo and Vulkan cold startup run 20 round-robin rounds across all 6 binaries with rotated execution order (`(round + i) % 6`) after GPU P-state warmup. Because all six implementations cluster within ~2.2 ms on Cairo and ~14 ms on Vulkan, cold startup is dominated (>98%) by GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime differences.
- **Transparent RAM separation (`rss-base` vs `rss-hold` vs `rss-delta`)**: every implementation is measured BOTH as an idle 50-label window (`rss-base`, 0 list rows — exposing GTK4/Libadwaita/Vulkan/LLVM's fixed floor) AND with all 100,000 rows loaded (`rss-hold`), reporting the **Net 100K Workload Delta (`100K − base`)**. Note that the synthetic log corpus is highly repetitive, which favors `BloodVListModel`'s LZ4 block compression in `rss-hold` (filtered `ERR`/`vulkan` payloads are below the 2.5 MB threshold and uncompressed).
- **Median-of-3 real incremental rebuilds**: mutates an actual string literal / `.ui` title across 3 distinct edits (`v2`, `v3`, `v4`) so cached hits cannot skew results.
- **Harness assertions**: every binary asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, `rows == 0` (`rss-base`), `rows == 100000` (`rss-hold`), and matched row/byte counts. Native shim ASan+UBSan and ABI verification live separately in `tests/run_native_checks.sh`.

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Incremental Rebuild *(med. of 3)* |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 0.95 s | **0.75 s** |
| **C23 + `.ui` (`GtkBuilder`)** | 43.4 KB (44,400 B) | 48.3 KB (49,480 B) | 113 | **0.77 s** | 0.79 s |
| **Rust `gtk4-rs` (direct)** | 365.5 KB (374,288 B) | 2,080.0 KB (2.03 MB) | 113 | 63.19 s | 4.19 s |
| **Rust `Relm4` (declarative)** | 469.7 KB (480,936 B) | 2,256.8 KB (2.20 MB) | 113 | 83.49 s | 5.56 s |
| **Blood `blood-gtk` (direct)** | 222.6 KB (227,984 B) | 223.0 KB (228,384 B) | 113 | 2.39 s | 1.06 s |
| **Blood `adw.app` (declarative)** | 350.6 KB (359,056 B) | 351.0 KB (359,456 B) | 113 | 2.61 s | 1.20 s |

**Workspace `blood check` (all 14 packages, 2,609 GIR bindings, Blood `0.0.25`):**
- **Cold (fresh `--db`, median of 3):** **`4.61 s`** (`[4.611, 4.579, 4.618]`)
- **Warm (cached `--db`, median of 3):** **`0.012 s`** (`[0.008, 0.012, 0.012]`)

**Key highlights**:
- **Smaller than Rust in both tiers:** Declarative `blood-adw-app` (`350.6 KB`) is **14.9 KB smaller than direct imperative `Rust gtk4-rs` (`365.5 KB`)** and **119.1 KB (-25.4%) smaller than `Rust Relm4` (`469.7 KB`)**; `blood-direct` (`222.6 KB`) is **142.9 KB (-39.1%) smaller than `Rust gtk4-rs`** (C shims in `pkg/gtk` currently link all 4 C translation units until Blood supports `-ffunction-sections -fdata-sections` on `c_sources`, tracked in `anomalyco/blood#8343`). C23 (`27.4 KB`) and C23 + `.ui` (`43.4 KB`) remain smallest overall because C links zero language runtime.
- **Build speed:** Full-LTO clean Blood builds (`2.39–2.61 s`) are **26–32× faster than Rust** (`63.19–83.49 s`), and uncached median-of-3 full-LTO incremental rebuilds (`1.06–1.20 s`) are **3.9–4.6× faster than Rust** (`4.19–5.56 s`).

---

## 2. Cold Startup to First Painted Frame (20 Interleaved Round-Robin Rounds)

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick across **20 interleaved rounds** (order rotated every round):

| Implementation | Cairo Median | Cairo Trimmed Mean | Cairo p10–p90 | Vulkan Median | Vulkan Trimmed Mean | Vulkan p10–p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **141.0 ms** | 143.2 ms | 138.9–152.4 ms | 390.8 ms | 395.1 ms | 375.1–425.6 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 143.2 ms | 144.3 ms | 140.2–153.4 ms | 400.9 ms | 402.1 ms | 383.5–420.9 ms |
| **Rust `gtk4-rs` (direct)** | 142.5 ms | 143.3 ms | 139.7–**149.7 ms** | 387.5 ms | **387.0 ms** | 371.2–**400.4 ms** |
| **Rust `Relm4` (declarative)** | 141.6 ms | **142.3 ms** | **138.3**–150.9 ms | **386.5 ms** | 392.7 ms | 376.3–426.0 ms |
| **Blood `blood-gtk` (direct)** | 142.4 ms | 146.3 ms | 141.1–157.9 ms | 387.4 ms | 389.8 ms | **370.0**–427.8 ms |
| **Blood `adw.app` (declarative)** | 142.9 ms | 143.8 ms | 139.5–154.8 ms | 388.9 ms | 388.6 ms | 372.6–401.8 ms |

**Takeaway**: All six stacks cluster tightly on cold startup — within a **2.2 ms** band on Cairo (`141.0–143.2 ms`) and **14.4 ms** on Vulkan (`386.5–400.9 ms`), with Blood `direct` (`387.4 ms`) and `adw.app` (`388.9 ms`) within 1–2 ms of the fastest Vulkan median and ahead of both C23 binaries. Cold startup is >98% GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime overhead.

---

## 3. Live Memory (RAM) — Idle Baseline vs 100K Rows vs Net Workload Delta

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames for BOTH:
- **`rss-base`**: idle `800×600` 50-label window (0 list rows — measures GTK4 + Libadwaita + Vulkan/LLVM fixed floor), and
- **`rss-hold`**: the exact same app with **100,000 synthetic rows** loaded into the recycled `GtkListView`, plus
- **Net 100K Workload Delta (`100K − base`)**: isolates the true memory cost of each stack's 100K list workload.

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 63.65 MB *(13.25)* | 92.96 MB *(42.21)* | +29.31 MB | +28.96 MB | 92.96 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 63.99 MB *(13.38)* | 93.14 MB *(42.25)* | +29.15 MB | +28.87 MB | 93.14 MB |
| **Rust `gtk4-rs` (direct)** | 64.49 MB *(13.43)* | 93.57 MB *(42.42)* | +29.08 MB | +28.99 MB | 93.57 MB |
| **Rust `Relm4` (declarative)** | 64.55 MB *(13.42)* | 93.57 MB *(42.41)* | +29.02 MB | +28.99 MB | 93.57 MB |
| **Blood `blood-gtk` (direct)** | **62.52 MB** *(**11.87**)* | **71.84 MB** *(**21.25**)* | **+9.32 MB** | +9.38 MB | **71.84 MB** |
| **Blood `adw.app` (declarative)** | 62.82 MB *(11.96)* | 72.14 MB *(21.27)* | **+9.32 MB** | **+9.31 MB** | 72.14 MB |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 162.71 MB *(34.69)* | 191.74 MB *(63.78)* | +29.03 MB | +29.09 MB | 206.57 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 162.92 MB *(34.81)* | 191.99 MB *(64.07)* | +29.07 MB | +29.26 MB | 206.82 MB |
| **Rust `gtk4-rs` (direct)** | 163.29 MB *(35.00)* | 192.25 MB *(63.96)* | +28.96 MB | +28.96 MB | 207.08 MB |
| **Rust `Relm4` (declarative)** | 161.93 MB *(34.92)* | 191.95 MB *(63.71)* | +30.02 MB | +28.79 MB | 206.78 MB |
| **Blood `blood-gtk` (direct)** | 161.32 MB *(**33.30**)* | 171.22 MB *(43.06)* | **+9.90 MB** | +9.76 MB | 186.05 MB |
| **Blood `adw.app` (declarative)** | **160.98 MB** *(33.44)* | **171.17 MB** *(**43.04**)* | +10.19 MB | **+9.60 MB** | **186.00 MB** |

**Why Blood uses 3.0–3.1× less Net 100K Workload RAM (~21 MB less total RSS, ~19.5–20 MB less Private Dirty) than C23 and Rust**:
1. **Idle baseline (`rss-base`)**: GTK4, Libadwaita, fonts, and the Vulkan/LLVM stack account for the fixed `~62–65 MB` (Cairo) / `~161–163 MB` (Vulkan) floor across all six stacks. Blood's `std.mem.trim_heap()` + lazy event buffers keep private heap lean (`11.9–12.0 MB` Cairo Dirty vs `13.3–13.4 MB`; `33.3–33.4 MB` Vulkan Dirty vs `34.7–35.0 MB`).
2. **100K virtualized list (`rss-hold`)**: `BloodVListModel` eliminates both GTK's 100,000 `GtkStringObject` GObjects (~10 MB) and the uncompressed 11.89 MiB raw text arena + 400 KB offset table via **transparent headerless LZ4 block compression** (256-row blocks, raw fallback for incompressible blocks, 4-slot viewport decode cache, thresholded at `> 2.5 MB` so filtered `vlist-100k` payloads stay uncompressed).
3. **Result**: Net 100K workload `Private_Dirty` is **`+9.31–9.38 MB` (Cairo) / `+9.60–9.76 MB` (Vulkan)** — **3.0–3.1× smaller** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` (`+28.8–29.3 MB`).

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 5 Trials)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 5 trials):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.461 µs/iter** | **24.46 µs/iter** | SWAR `blood_gtk_label_set_text` (0 PLT `memcpy`/`memchr`) |
| **Rust `gtk4-rs` (direct)** | 0.519 µs/iter | 28.19 µs/iter | Reused `String` + `Label::set_text` |
| **C23 (direct)** | 0.545 µs/iter | 33.36 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **C23 + `.ui` (`GtkBuilder`)** | 0.611 µs/iter | 30.05 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **0.818 µs/iter** *(2 lazy O(1) skips, 1 mut)* | — | Flat `try_commit_flat` + true O(1) lazy `v.memo` + inline `<=16B` text |
| **Blood `adw.app` (SoA diff, no memo)** | 1.725 µs/iter *(50 nodes diffed, 1 mut)* | 25.00 µs/iter *(50 muts)* | Zero-recursion flat `HotNode` stream + `View.reset`/`commit_view` |
| **Rust `Relm4` (`#[tracker::track]`)** | 9.265 µs/iter | 43.35 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Takeaway**:
- **Direct tier**: **Blood `direct` wins both `update-single` (`0.461 µs`) and `update-batch50` (`24.46 µs`)**, ahead of Rust `gtk4-rs` (`0.519` / `28.19 µs`), C23 (`0.545` / `33.36 µs`), and C23 + `.ui` (`0.611` / `30.05 µs`).
- **Declarative Elm/TEA tier**:
  - **`adw.app` with `v.memo` (`0.818 µs`) is 11.3× faster than Rust `Relm4` (`9.265 µs`)** — **357 ns** above raw `gtk_label_set_text`.
  - **Without `v.memo` (`1.725 µs`, diffing all 50 nodes every frame)**, `adw.app` is **5.4× faster than `Relm4` with `#[tracker::track]`**.
  - **On `update-batch50` (`25.00 µs`)**, declarative `adw.app` is **1.73× faster than `Rust Relm4` (`43.35 µs`)** and faster than direct `Rust gtk4-rs` (`28.19 µs`), `C23 + .ui` (`30.05 µs`), and `C23` (`33.36 µs`).

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), single-threaded, 1 warmup + 5 timed runs × 5 trials (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Blood `blood-gtk` (direct)** | **0.843 ms** | **0.957 ms** | **8.023 ms** | **1.616 ms** |
| **Blood `adw.app` (declarative)** | 0.864 ms | 0.962 ms | 8.062 ms | 1.943 ms |
| **Rust `gtk4-rs` (direct)** | 2.729 ms | 2.245 ms | 76.622 ms | 77.435 ms |
| **Rust `Relm4` (declarative)** | 3.061 ms | 2.509 ms | 76.726 ms | 78.492 ms |
| **C23 (direct)** | 5.812 ms | 3.542 ms | 83.720 ms | 82.136 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 5.304 ms | 3.430 ms | 80.960 ms | 80.511 ms |

**Takeaway**:
- **Sub-millisecond single-threaded 100K compute (`0.843 / 0.957 ms`)**: **2.3–3.6× faster than Rust `memchr` AVX2** and **3.6–6.9× faster than C23**.
- **End-to-end live `GtkListView` refresh** (model update + main-context drain): **9.5–50.8× faster** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` using `GtkStringList`.

---

## Summary: Where Each Stack Wins

| Category | Winner | Result |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB`) / **C23 + `.ui`** (`43.4 KB`); **Blood beats Rust** | Blood **`222.6 KB`** direct / **`350.6 KB`** declarative (smaller than direct Rust `gtk4-rs` `365.5 KB` and `Relm4` `469.7 KB`) |
| **Fastest Clean & Incremental Builds** | **C23 / C23 + `.ui`** (`0.77–0.95 s` clean, `0.75–0.79 s` incr); **Blood crushes Rust** | Blood **`2.39–2.61 s` clean** (**26–32× faster than Rust**), **`1.06–1.20 s` incr** (**3.9–4.6× faster than Rust**); workspace `blood check`: **`4.61 s` cold / `0.012 s` warm** |
| **Cold Startup (20× Interleaved)** | **C23** (Cairo `141.0 ms`) / **Rust `Relm4`** (Vulkan `386.5 ms`) | All 6 tied within `2.2 ms` on Cairo (`141.0–143.2 ms`); Blood within `0.9–2.3 ms` on Vulkan (`387.4–388.9 ms`) |
| **Lowest 100K RAM (Cairo & Vulkan)** | **Blood** (`direct` & `adw.app`) | 100K **`71.8 / 171.2 MB`** (**~21 MB less**), **Net 100K Delta `+9.3 / +9.6 MB` Dirty** (**3.0–3.1× less net RAM** than C23 & Rust) |
| **Fastest Direct Widget Updates** | **Blood `direct`** | **`0.461 µs`** single / **`24.46 µs`** batch-50 (**#1 overall** on both) |
| **Fastest Declarative Widget Updates** | **Blood `adw.app`** | **`0.818 µs`** single memo (**11.3× vs Relm4**), `1.725 µs` no-memo (**5.4× vs Relm4**), **`25.00 µs`** batch-50 (**1.73× vs Relm4**, faster than direct C23 & `gtk4-rs`) |
| **Fastest 100K Compute & Live `GtkListView`** | **Blood** (`direct` & `adw.app`) | **`0.84 / 0.96 ms`** compute (**2.3–6.9× faster**), **`8.02 / 1.62 ms`** live `GtkListView` (**9.5–50.8× faster**) |
