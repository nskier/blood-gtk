# GTK4 + Libadwaita Cross-Language 6-Way Benchmark Report

A stack-optimized 6-way benchmark comparing **six** GTK4 + Libadwaita implementations running the same end-to-end workloads on live Wayland (both `GSK_RENDERER=cairo` and default Vulkan GSK on an NVIDIA RTX 3060) on **Blood `0.0.28`**:

1. **C23 (direct GTK4 + Libadwaita)** — raw imperative C baseline (`-std=c23 -O3 -march=native -flto=full`)
2. **C23 + `.ui` (`GtkBuilder` template)** — idiomatic GNOME C23 workflow using C23 `#embed "window.ui"` + `gtk_builder_new_from_string` (`-std=c23 -O3 -march=native -flto=full`)
3. **Rust `gtk4-rs` + `libadwaita` (direct)** — idiomatic safe Rust direct bindings (`opt-level=3`, `lto="fat"`, `target-cpu=native`, `memchr` AVX2)
4. **Rust `Relm4` (declarative)** — idiomatic Elm/TEA over GTK4 + Libadwaita (`#[relm4::component]`, `SimpleComponent`, `view!`, `#[tracker::track]`), the direct architectural peer of `adw.app`
5. **Blood `blood-gtk` (direct)** — zero-`std.Unsafe` Blood direct bindings (`gobject` + `gtk` + `adw`) using `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, direct `libgtk-4`/`libadwaita-1` FFI, section-GC'd C23 shims (`-ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables`), `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, `@overflow(wrap)`, SWAR `blood_gtk_label_set_text`, and fused-AVX2 / LZ4 block-compressed zero-GObject `BloodVListModel`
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
| **Blood Toolchain** | `blood 0.0.28` (`BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build --release --opt 3 --lto full --strip-blame`, plus `strip` for stripped size; `c_flags` with `-ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables`) |

### Scope, Controls & Caveats
- **Maximum optimization on every stack**: C23 and C23 + `.ui` use `-O3 -march=native -flto=full -s` + glibc AVX2 `memmem`; Rust uses `opt-level=3`, `lto="fat"`, `codegen-units=1`, `panic="abort"`, `strip=true`, `target-cpu=native`, `#[tracker::track]`, and AVX2 `memchr::memmem::Finder`; Blood uses `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, `--release --opt 3 --lto full --strip-blame`, section-GC'd C23 shims, single-threaded `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, and `@overflow(wrap)`.
- **Stack-specific list model vs matched algorithm**: every implementation scans all 100,000 synthetic rows single-threaded and formats every matching row (`matched_err == 5000`, `matched_vulkan == 16667`, `bytes_err == 618403`, `bytes_vulkan == 2101728`). For the GTK list-view update and 100K memory rows, C and Rust use standard `GtkStringList` replacement (`gtk_string_list_splice`), whereas Blood uses its custom zero-GObject-per-row `BloodVListModel` (packed arena + LZ4 block compression above 2.5 MB + weak-ref live-item identity table). This measures each stack's idiomatic optimized list path rather than identical `GListModel` implementations.
- **Declarative dispatch path difference**: `blood-adw-app` drives `on` + `View.reset` + `Reconciler.commit_view` directly in the loop (reported both with `v.memo` at `0.729 µs` and without `v.memo` at `1.488 µs`), whereas `Relm4` dispatches via `controller.emit` + `GMainContext::iteration` (`9.566 µs`). Both include native `gtk_label_set_text` mutation; `Relm4` also pays its standard channel + GLib context poll overhead.
- **20-round interleaved startup**: both Cairo and Vulkan cold startup run 20 round-robin rounds across all 6 binaries with rotated execution order (`(round + i) % 6`) after GPU P-state warmup. Because all six implementations cluster within ~5.4 ms on Cairo and ~19.4 ms on Vulkan, cold startup is dominated (>95%) by GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime differences.
- **Transparent RAM separation (`rss-base` vs `rss-hold` vs `rss-delta`)**: every implementation is measured BOTH as an idle 50-label window (`rss-base`, 0 list rows — exposing GTK4/Libadwaita/Vulkan/LLVM's fixed floor) AND with all 100,000 rows loaded (`rss-hold`), reporting the **Net 100K Workload Delta (`100K − base`)**. Note that the synthetic log corpus is highly repetitive, which favors `BloodVListModel`'s LZ4 block compression in `rss-hold` (filtered `ERR`/`vulkan` payloads are below the 2.5 MB threshold and uncompressed).
- **Median-of-3 real incremental rebuilds**: mutates an actual string literal / `.ui` title across 3 distinct edits (`v2`, `v3`, `v4`) so cached hits cannot skew results.
- **Harness assertions**: every binary asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, `rows == 0` (`rss-base`), `rows == 100000` (`rss-hold`), and matched row/byte counts. Native shim ASan+UBSan and ABI verification live separately in `tests/run_native_checks.sh`.

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Incremental Rebuild *(med. of 3)* |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 1.00 s | **0.75 s** |
| **C23 + `.ui` (`GtkBuilder`)** | 43.4 KB (44,400 B) | 48.3 KB (49,480 B) | 113 | **0.79 s** | 0.79 s |
| **Rust `gtk4-rs` (direct)** | 365.5 KB (374,288 B) | 2,080.0 KB (2.03 MB) | 113 | 62.64 s | 4.29 s |
| **Rust `Relm4` (declarative)** | 469.7 KB (480,936 B) | 2,256.8 KB (2.20 MB) | 113 | 72.98 s | 5.74 s |
| **Blood `blood-gtk` (direct)** | 194.6 KB (199,312 B) | 195.0 KB (199,712 B) | 113 | 2.65 s | 1.60 s |
| **Blood `adw.app` (declarative)** | 318.6 KB (326,288 B) | 319.0 KB (326,688 B) | 113 | 2.97 s | 1.70 s |

**Workspace `blood check` (all 14 packages, 2,609 GIR bindings, Blood `0.0.28`):**
- **Cold (fresh `--db`, median of 3):** **`3.93 s`** (`[3.933, 3.996, 3.866]`)
- **Warm (cached `--db`, median of 3):** **`0.011 s`** (`[0.011, 0.011, 0.008]`)

**Key highlights**:
- **Smaller than Rust in both tiers:** With `-ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables` dropping unused C shim code, `blood-direct` (`194.6 KB`) is **170.9 KB (-46.7%) smaller than direct `Rust gtk4-rs` (`365.5 KB`)**, and declarative `blood-adw-app` (`318.6 KB`) is **46.9 KB smaller than direct `Rust gtk4-rs`** and **151.0 KB (-32.2%) smaller than `Rust Relm4` (`469.7 KB`)**. C23 (`27.4 KB`) and C23 + `.ui` (`43.4 KB`) remain smallest overall because C links zero language runtime.
- **Build speed:** Full-LTO clean Blood builds (`2.65–2.97 s`) are **23.7–24.6× faster than Rust** (`62.64–72.98 s`), and uncached median-of-3 full-LTO incremental rebuilds (`1.60–1.70 s`) are **2.7–3.4× faster than Rust** (`4.29–5.74 s`).

---

## 2. Cold Startup to First Painted Frame (20 Interleaved Round-Robin Rounds)

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick across **20 interleaved rounds** (order rotated every round):

| Implementation | Cairo Median | Cairo Trimmed Mean | Cairo p10–p90 | Vulkan Median | Vulkan Trimmed Mean | Vulkan p10–p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 152.5 ms | 154.5 ms | 144.6–165.7 ms | 434.2 ms | 432.6 ms | 385.7–505.0 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 152.3 ms | 153.4 ms | **143.2**–168.5 ms | 430.3 ms | 441.2 ms | 402.8–507.7 ms |
| **Rust `gtk4-rs` (direct)** | 150.2 ms | 150.7 ms | 143.6–**159.7 ms** | 419.2 ms | 431.9 ms | 401.5–501.0 ms |
| **Rust `Relm4` (declarative)** | 153.3 ms | 155.3 ms | 143.9–168.1 ms | 431.2 ms | 436.3 ms | 386.3–**499.1 ms** |
| **Blood `blood-gtk` (direct)** | 151.7 ms | 152.8 ms | 146.7–162.8 ms | **417.6 ms** | **422.2 ms** | **378.6**–502.7 ms |
| **Blood `adw.app` (declarative)** | **147.9 ms** | **150.1 ms** | 143.8–164.8 ms | 437.0 ms | 445.3 ms | 389.7–519.4 ms |

**Takeaway**: All six stacks cluster tightly on cold startup — within a **5.4 ms** band on Cairo (`147.9–153.3 ms`) and **19.4 ms** on Vulkan (`417.6–437.0 ms`), with Blood `adw.app` #1 on Cairo (`147.9 ms` median / `150.1 ms` trimmed mean) and Blood `direct` #1 on Vulkan (`417.6 ms` median / `422.2 ms` trimmed mean). Cold startup is dominated by GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime overhead.

---

## 3. Live Memory (RAM) — Idle Baseline vs 100K Rows vs Net Workload Delta

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames for BOTH:
- **`rss-base`**: idle `800×600` 50-label window (0 list rows — measures GTK4 + Libadwaita + Vulkan/LLVM fixed floor), and
- **`rss-hold`**: the exact same app with **100,000 synthetic rows** loaded into the recycled `GtkListView`, plus
- **Net 100K Workload Delta (`100K − base`)**: isolates the true memory cost of each stack's 100K list workload.

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 61.78 MB *(13.22)* | 90.47 MB *(41.77)* | +28.69 MB | +28.55 MB | 90.47 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 62.04 MB *(13.32)* | 90.55 MB *(41.79)* | +28.51 MB | +28.47 MB | 90.55 MB |
| **Rust `gtk4-rs` (direct)** | 62.36 MB *(13.39)* | 91.20 MB *(41.98)* | +28.84 MB | +28.59 MB | 92.59 MB |
| **Rust `Relm4` (declarative)** | 62.66 MB *(13.38)* | 91.21 MB *(41.91)* | +28.55 MB | +28.53 MB | 91.21 MB |
| **Blood `blood-gtk` (direct)** | **60.95 MB** *(**11.85**)* | 69.67 MB *(**20.79**)* | +8.72 MB | **+8.94 MB** | 69.67 MB |
| **Blood `adw.app` (declarative)** | 61.08 MB *(11.90)* | **69.45 MB** *(20.85)* | **+8.37 MB** | +8.95 MB | **69.45 MB** |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 163.30 MB *(34.99)* | 192.09 MB *(64.01)* | +28.79 MB | +29.02 MB | 206.91 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 163.37 MB *(34.82)* | 192.41 MB *(63.79)* | +29.04 MB | +28.97 MB | 207.24 MB |
| **Rust `gtk4-rs` (direct)** | 163.93 MB *(34.89)* | 192.80 MB *(64.65)* | +28.87 MB | +29.76 MB | 207.62 MB |
| **Rust `Relm4` (declarative)** | 163.91 MB *(34.99)* | 192.66 MB *(63.57)* | +28.75 MB | +28.58 MB | 207.48 MB |
| **Blood `blood-gtk` (direct)** | **161.96 MB** *(33.26)* | **171.55 MB** *(43.20)* | +9.59 MB | +9.94 MB | **186.38 MB** |
| **Blood `adw.app` (declarative)** | 162.45 MB *(**32.97**)* | 171.67 MB *(**42.90**)* | **+9.22 MB** | **+9.93 MB** | 186.50 MB |

**Why Blood uses 2.9–3.2× less Net 100K Workload RAM (~21 MB less total RSS, ~19–20 MB less Private Dirty) than C23 and Rust**:
1. **Idle baseline (`rss-base`)**: GTK4, Libadwaita, fonts, and the Vulkan/LLVM stack account for the fixed `~61–63 MB` (Cairo) / `~162–164 MB` (Vulkan) floor across all six stacks. Blood's `std.mem.trim_heap()` + lazy event buffers keep private heap lean (`11.85–11.90 MB` Cairo Dirty vs `13.22–13.39 MB`; `32.97–33.26 MB` Vulkan Dirty vs `34.82–34.99 MB`).
2. **100K virtualized list (`rss-hold`)**: `BloodVListModel` eliminates both GTK's 100,000 `GtkStringObject` GObjects (~10 MB) and the uncompressed 11.89 MiB raw text arena + 400 KB offset table via **transparent headerless LZ4 block compression** (256-row blocks, raw fallback for incompressible blocks, 4-slot viewport decode cache, thresholded at `> 2.5 MB` so filtered `vlist-100k` payloads stay uncompressed).
3. **Result**: Net 100K workload `Private_Dirty` is **`+8.94–8.95 MB` (Cairo) / `+9.93–9.94 MB` (Vulkan)** — **2.9–3.2× smaller** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` (`+28.5–29.8 MB`).

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 5 Interleaved Rounds)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 5 interleaved round-robin rounds):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.466 µs/iter** | **22.42 µs/iter** | SWAR `blood_gtk_label_set_text` (0 PLT `memcpy`/`memchr`) |
| **Rust `gtk4-rs` (direct)** | 0.498 µs/iter | 26.39 µs/iter | Reused `String` + `Label::set_text` |
| **C23 (direct)** | 0.538 µs/iter | 28.38 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **C23 + `.ui` (`GtkBuilder`)** | 0.548 µs/iter | 28.45 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **0.729 µs/iter** *(2 lazy O(1) skips, 1 mut)* | — | Flat `try_commit_flat` + true O(1) lazy `v.memo` + inline `<=16B` text |
| **Blood `adw.app` (SoA diff, no memo)** | 1.488 µs/iter *(50 nodes diffed, 1 mut)* | 24.10 µs/iter *(50 muts)* | Zero-recursion flat `HotNode` stream + `View.reset`/`commit_view` |
| **Rust `Relm4` (`#[tracker::track]`)** | 9.566 µs/iter | 35.68 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Takeaway**:
- **Direct tier**: **Blood `direct` wins both `update-single` (`0.466 µs`) and `update-batch50` (`22.42 µs`)**, ahead of Rust `gtk4-rs` (`0.498` / `26.39 µs`), C23 (`0.538` / `28.38 µs`), and C23 + `.ui` (`0.548` / `28.45 µs`).
- **Declarative Elm/TEA tier**:
  - **`adw.app` with `v.memo` (`0.729 µs`) is 13.1× faster than Rust `Relm4` (`9.566 µs`)** — **262 ns** above raw `gtk_label_set_text`.
  - **Without `v.memo` (`1.488 µs`, diffing all 50 nodes every frame)**, `adw.app` is **6.4× faster than `Relm4` with `#[tracker::track]`**.
  - **On `update-batch50` (`24.10 µs`)**, declarative `adw.app` is **1.48× faster than `Rust Relm4` (`35.68 µs`)** and faster than direct `Rust gtk4-rs` (`26.39 µs`), `C23` (`28.38 µs`), and `C23 + .ui` (`28.45 µs`).

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), single-threaded, 1 warmup + 5 timed runs × 5 interleaved rounds (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Blood `blood-gtk` (direct)** | 0.901 ms | 0.998 ms | **1.474 ms** | 8.644 ms |
| **Blood `adw.app` (declarative)** | **0.844 ms** | **0.955 ms** | 1.763 ms | **8.616 ms** |
| **Rust `gtk4-rs` (direct)** | 2.650 ms | 2.208 ms | 74.061 ms | 74.643 ms |
| **Rust `Relm4` (declarative)** | 2.726 ms | 2.313 ms | 74.034 ms | 75.102 ms |
| **C23 (direct)** | 5.168 ms | 3.183 ms | 76.770 ms | 76.914 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 5.096 ms | 3.147 ms | 76.667 ms | 76.609 ms |

**Takeaway**:
- **Sub-millisecond single-threaded 100K compute (`0.844 / 0.955 ms`)**: **2.3–3.2× faster than Rust `memchr` AVX2** and **3.3–6.1× faster than C23**.
- **End-to-end live `GtkListView` refresh** (model update + main-context drain): **8.7–52.1× faster** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` using `GtkStringList` (with O(1) `BloodLiveIndex` bringing declarative `adw.app`'s `vulkan` refresh down from `13.55 ms` to `8.62 ms`).

---

## Summary: Where Each Stack Wins

| Category | Winner | Result |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB`) / **C23 + `.ui`** (`43.4 KB`); **Blood beats Rust** | Blood **`194.6 KB`** direct (**-46.7% vs `gtk4-rs`**) / **`318.6 KB`** declarative (**-32.2% vs `Relm4`**, smaller than direct `gtk4-rs` `365.5 KB`) |
| **Fastest Clean & Incremental Builds** | **C23 / C23 + `.ui`** (`0.79–1.00 s` clean, `0.75–0.79 s` incr); **Blood crushes Rust** | Blood **`2.65–2.97 s` clean** (**23.7–24.6× faster than Rust**), **`1.60–1.70 s` incr** (**2.7–3.4× faster than Rust**); workspace `blood check`: **`3.93 s` cold / `0.011 s` warm** |
| **Cold Startup (20× Interleaved)** | **Blood `adw.app`** (Cairo `147.9 ms`) / **Blood `direct`** (Vulkan `417.6 ms`) | All 6 clustered within `5.4 ms` on Cairo (`147.9–153.3 ms`) and `19.4 ms` on Vulkan (`417.6–437.0 ms`) |
| **Lowest 100K RAM (Cairo & Vulkan)** | **Blood** (`adw.app` & `direct`) | 100K **`69.5 / 171.6 MB`** (**~21 MB less**), **Net 100K Delta `+8.94 / +9.93 MB` Dirty** (**2.9–3.2× less net RAM** than C23 & Rust) |
| **Fastest Direct Widget Updates** | **Blood `direct`** | **`0.466 µs`** single / **`22.42 µs`** batch-50 (**#1 overall** on both) |
| **Fastest Declarative Widget Updates** | **Blood `adw.app`** | **`0.729 µs`** single memo (**13.1× vs Relm4**), `1.488 µs` no-memo (**6.4× vs Relm4**), **`24.10 µs`** batch-50 (**1.48× vs Relm4**, faster than direct C23 & `gtk4-rs`) |
| **Fastest 100K Compute & Live `GtkListView`** | **Blood** (`adw.app` & `direct`) | **`0.84 / 0.96 ms`** compute (**2.3–6.1× faster**), **`1.47 / 8.62 ms`** live `GtkListView` (**8.7–52.1× faster**) |
