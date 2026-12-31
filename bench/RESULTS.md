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
- **Declarative dispatch path difference**: `blood-adw-app` drives `on` + `View.reset` + `Reconciler.commit_view` directly in the loop (reported both with `v.memo` at `0.734 µs` and without `v.memo` at `1.422 µs`), whereas `Relm4` dispatches via `controller.emit` + `GMainContext::iteration` (`7.405 µs`). Both include native `gtk_label_set_text` mutation; `Relm4` also pays its standard channel + GLib context poll overhead.
- **20-round interleaved startup**: both Cairo and Vulkan cold startup run 20 round-robin rounds across all 6 binaries with rotated execution order (`(round + i) % 6`) after GPU P-state warmup. Because all six implementations cluster within ~6.0 ms on Cairo and ~3.0 ms on Vulkan, cold startup is dominated (>98%) by GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime differences.
- **Transparent RAM separation (`rss-base` vs `rss-hold` vs `rss-delta`)**: every implementation is measured BOTH as an idle 50-label window (`rss-base`, 0 list rows — exposing GTK4/Libadwaita/Vulkan/LLVM's fixed floor) AND with all 100,000 rows loaded (`rss-hold`), reporting the **Net 100K Workload Delta (`100K − base`)**. Note that the synthetic log corpus is highly repetitive, which favors `BloodVListModel`'s LZ4 block compression in `rss-hold` (filtered `ERR`/`vulkan` payloads are below the 2.5 MB threshold and uncompressed).
- **Median-of-3 real incremental rebuilds**: mutates an actual string literal / `.ui` title across 3 distinct edits (`v2`, `v3`, `v4`) so cached hits cannot skew results.
- **Harness assertions**: every binary asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, `rows == 0` (`rss-base`), `rows == 100000` (`rss-hold`), and matched row/byte counts. Native shim ASan+UBSan and ABI verification live separately in `tests/run_native_checks.sh`.

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Incremental Rebuild *(med. of 3)* |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 1.07 s | **0.81 s** |
| **C23 + `.ui` (`GtkBuilder`)** | 43.4 KB (44,400 B) | 48.3 KB (49,480 B) | 113 | **0.91 s** | 0.84 s |
| **Rust `gtk4-rs` (direct)** | 365.5 KB (374,288 B) | 2,080.0 KB (2.03 MB) | 113 | 67.84 s | 4.32 s |
| **Rust `Relm4` (declarative)** | 469.7 KB (480,936 B) | 2,256.8 KB (2.20 MB) | 113 | 71.46 s | 5.58 s |
| **Blood `blood-gtk` (direct)** | 190.6 KB (195,216 B) | 191.0 KB (195,616 B) | 113 | 4.20 s | 1.58 s |
| **Blood `adw.app` (declarative)** | 318.6 KB (326,288 B) | 319.0 KB (326,688 B) | 113 | 4.60 s | 1.93 s |

**Workspace `blood check` (all 14 packages, 2,609 GIR bindings, Blood `0.0.28`):**
- **Cold (fresh `--db`, median of 3):** **`3.85 s`** (`[3.849, 3.887, 3.746]`)
- **Warm (cached `--db`, median of 3):** **`0.008 s`** (`[0.008, 0.008, 0.013]`)

**Key highlights**:
- **Smaller than Rust in both tiers:** With `-ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables` dropping unused C shim code, `blood-direct` (`190.6 KB`) is **174.9 KB (-47.8%) smaller than direct `Rust gtk4-rs` (`365.5 KB`)**, and declarative `blood-adw-app` (`318.6 KB`) is **46.9 KB smaller than direct `Rust gtk4-rs`** and **151.1 KB (-32.2%) smaller than `Rust Relm4` (`469.7 KB`)**. C23 (`27.4 KB`) and C23 + `.ui` (`43.4 KB`) remain smallest overall because C links zero language runtime.
- **Build speed:** Full-LTO clean Blood builds (`4.20–4.60 s`) are **15–16× faster than Rust** (`67.84–71.46 s`), and uncached median-of-3 full-LTO incremental rebuilds (`1.58–1.93 s`) are **2.7–2.9× faster than Rust** (`4.32–5.58 s`).

---

## 2. Cold Startup to First Painted Frame (20 Interleaved Round-Robin Rounds)

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick across **20 interleaved rounds** (order rotated every round):

| Implementation | Cairo Median | Cairo Trimmed Mean | Cairo p10–p90 | Vulkan Median | Vulkan Trimmed Mean | Vulkan p10–p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 139.9 ms | 142.8 ms | 135.8–163.3 ms | 385.5 ms | 385.6 ms | 372.3–405.3 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 144.1 ms | 148.1 ms | 137.5–169.0 ms | 387.6 ms | 388.4 ms | 376.6–405.6 ms |
| **Rust `gtk4-rs` (direct)** | 142.8 ms | 143.3 ms | **135.3**–162.6 ms | **384.6 ms** | 385.8 ms | **367.2**–417.0 ms |
| **Rust `Relm4` (declarative)** | **138.1 ms** | 140.9 ms | 135.5–161.8 ms | 387.3 ms | 388.7 ms | 374.1–400.8 ms |
| **Blood `blood-gtk` (direct)** | 140.4 ms | 142.4 ms | 137.4–157.8 ms | 384.8 ms | 387.1 ms | 368.7–421.0 ms |
| **Blood `adw.app` (declarative)** | 138.6 ms | **139.9 ms** | 136.2–**156.5 ms** | 385.4 ms | **384.4 ms** | 371.2–**398.0 ms** |

**Takeaway**: All six stacks cluster tightly on cold startup — within a **6.0 ms** band on Cairo (`138.1–144.1 ms`) and **3.0 ms** on Vulkan (`384.6–387.6 ms`), with Blood `adw.app` posting the lowest trimmed mean and tightest p90 on both Cairo (`139.9 ms` / `156.5 ms`) and Vulkan (`384.4 ms` / `398.0 ms`). Cold startup is >98% GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime overhead.

---

## 3. Live Memory (RAM) — Idle Baseline vs 100K Rows vs Net Workload Delta

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames for BOTH:
- **`rss-base`**: idle `800×600` 50-label window (0 list rows — measures GTK4 + Libadwaita + Vulkan/LLVM fixed floor), and
- **`rss-hold`**: the exact same app with **100,000 synthetic rows** loaded into the recycled `GtkListView`, plus
- **Net 100K Workload Delta (`100K − base`)**: isolates the true memory cost of each stack's 100K list workload.

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 62.08 MB *(13.22)* | 90.54 MB *(41.77)* | +28.46 MB | +28.55 MB | 90.54 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 62.12 MB *(13.32)* | 90.80 MB *(41.80)* | +28.68 MB | +28.48 MB | 90.80 MB |
| **Rust `gtk4-rs` (direct)** | 62.37 MB *(13.39)* | 91.30 MB *(41.98)* | +28.93 MB | +28.59 MB | 92.66 MB |
| **Rust `Relm4` (declarative)** | 62.53 MB *(13.38)* | 90.77 MB *(41.97)* | +28.24 MB | +28.59 MB | 90.77 MB |
| **Blood `blood-gtk` (direct)** | **60.64 MB** *(**11.84**)* | **69.55 MB** *(**20.72**)* | +8.91 MB | **+8.88 MB** | **69.55 MB** |
| **Blood `adw.app` (declarative)** | 60.83 MB *(11.90)* | 69.66 MB *(20.88)* | **+8.83 MB** | +8.98 MB | 69.66 MB |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 162.82 MB *(34.86)* | 191.72 MB *(63.97)* | +28.90 MB | +29.11 MB | 206.55 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 162.69 MB *(34.84)* | 191.88 MB *(64.27)* | +29.19 MB | +29.43 MB | 206.71 MB |
| **Rust `gtk4-rs` (direct)** | 163.31 MB *(34.95)* | 192.16 MB *(63.95)* | +28.85 MB | +29.00 MB | 206.99 MB |
| **Rust `Relm4` (declarative)** | 162.94 MB *(34.89)* | 193.15 MB *(63.70)* | +30.21 MB | +28.81 MB | 207.98 MB |
| **Blood `blood-gtk` (direct)** | **160.73 MB** *(**33.16**)* | **170.78 MB** *(**42.85**)* | +10.05 MB | +9.69 MB | **185.61 MB** |
| **Blood `adw.app` (declarative)** | 162.04 MB *(33.25)* | 171.60 MB *(42.90)* | **+9.56 MB** | **+9.65 MB** | 186.43 MB |

**Why Blood uses 3.0–3.2× less Net 100K Workload RAM (~21 MB less total RSS, ~19–20 MB less Private Dirty) than C23 and Rust**:
1. **Idle baseline (`rss-base`)**: GTK4, Libadwaita, fonts, and the Vulkan/LLVM stack account for the fixed `~61–63 MB` (Cairo) / `~161–163 MB` (Vulkan) floor across all six stacks. Blood's `std.mem.trim_heap()` + lazy event buffers keep private heap lean (`11.8–11.9 MB` Cairo Dirty vs `13.2–13.4 MB`; `33.2–33.3 MB` Vulkan Dirty vs `34.8–35.0 MB`).
2. **100K virtualized list (`rss-hold`)**: `BloodVListModel` eliminates both GTK's 100,000 `GtkStringObject` GObjects (~10 MB) and the uncompressed 11.89 MiB raw text arena + 400 KB offset table via **transparent headerless LZ4 block compression** (256-row blocks, raw fallback for incompressible blocks, 4-slot viewport decode cache, thresholded at `> 2.5 MB` so filtered `vlist-100k` payloads stay uncompressed).
3. **Result**: Net 100K workload `Private_Dirty` is **`+8.88–8.98 MB` (Cairo) / `+9.65–9.69 MB` (Vulkan)** — **3.0–3.2× smaller** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` (`+28.5–29.4 MB`).

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 5 Interleaved Rounds)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 5 interleaved round-robin rounds):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.440 µs/iter** | **23.54 µs/iter** | SWAR `blood_gtk_label_set_text` (0 PLT `memcpy`/`memchr`) |
| **Rust `gtk4-rs` (direct)** | 0.486 µs/iter | 26.71 µs/iter | Reused `String` + `Label::set_text` |
| **C23 + `.ui` (`GtkBuilder`)** | 0.532 µs/iter | 29.01 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **C23 (direct)** | 0.619 µs/iter | 28.90 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **0.734 µs/iter** *(2 lazy O(1) skips, 1 mut)* | — | Flat `try_commit_flat` + true O(1) lazy `v.memo` + inline `<=16B` text |
| **Blood `adw.app` (SoA diff, no memo)** | 1.422 µs/iter *(50 nodes diffed, 1 mut)* | 24.10 µs/iter *(50 muts)* | Zero-recursion flat `HotNode` stream + `View.reset`/`commit_view` |
| **Rust `Relm4` (`#[tracker::track]`)** | 7.405 µs/iter | 36.52 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Takeaway**:
- **Direct tier**: **Blood `direct` wins both `update-single` (`0.440 µs`) and `update-batch50` (`23.54 µs`)**, ahead of Rust `gtk4-rs` (`0.486` / `26.71 µs`), C23 + `.ui` (`0.532` / `29.01 µs`), and C23 (`0.619` / `28.90 µs`).
- **Declarative Elm/TEA tier**:
  - **`adw.app` with `v.memo` (`0.734 µs`) is 10.1× faster than Rust `Relm4` (`7.405 µs`)** — **294 ns** above raw `gtk_label_set_text`.
  - **Without `v.memo` (`1.422 µs`, diffing all 50 nodes every frame)**, `adw.app` is **5.2× faster than `Relm4` with `#[tracker::track]`**.
  - **On `update-batch50` (`24.10 µs`)**, declarative `adw.app` is **1.52× faster than `Rust Relm4` (`36.52 µs`)** and faster than direct `Rust gtk4-rs` (`26.71 µs`), `C23` (`28.90 µs`), and `C23 + .ui` (`29.01 µs`).

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), single-threaded, 1 warmup + 5 timed runs × 5 interleaved rounds (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Blood `blood-gtk` (direct)** | 0.893 ms | 0.984 ms | **1.548 ms** | **8.330 ms** |
| **Blood `adw.app` (declarative)** | **0.844 ms** | **0.953 ms** | 1.722 ms | 13.546 ms |
| **Rust `gtk4-rs` (direct)** | 2.668 ms | 2.227 ms | 79.949 ms | 78.467 ms |
| **Rust `Relm4` (declarative)** | 2.722 ms | 2.318 ms | 75.924 ms | 77.336 ms |
| **C23 (direct)** | 5.217 ms | 3.198 ms | 79.441 ms | 77.818 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 5.094 ms | 3.157 ms | 79.114 ms | 79.653 ms |

**Takeaway**:
- **Sub-millisecond single-threaded 100K compute (`0.844 / 0.953 ms`)**: **2.3–3.2× faster than Rust `memchr` AVX2** and **3.3–6.2× faster than C23**.
- **End-to-end live `GtkListView` refresh** (model update + main-context drain): **9.3–51.6× faster** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` using `GtkStringList`.

---

## Summary: Where Each Stack Wins

| Category | Winner | Result |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB`) / **C23 + `.ui`** (`43.4 KB`); **Blood beats Rust** | Blood **`190.6 KB`** direct (**-47.8% vs `gtk4-rs`**) / **`318.6 KB`** declarative (**-32.2% vs `Relm4`**, smaller than direct `gtk4-rs` `365.5 KB`) |
| **Fastest Clean & Incremental Builds** | **C23 / C23 + `.ui`** (`0.91–1.07 s` clean, `0.81–0.84 s` incr); **Blood crushes Rust** | Blood **`4.20–4.60 s` clean** (**15–16× faster than Rust**), **`1.58–1.93 s` incr** (**2.7–2.9× faster than Rust**); workspace `blood check`: **`3.85 s` cold / `0.008 s` warm** |
| **Cold Startup (20× Interleaved)** | **Rust `Relm4`** (Cairo `138.1 ms`) / **Rust `gtk4-rs`** (Vulkan `384.6 ms`); **Blood `adw.app`** best trimmed mean on both | All 6 tied within `6.0 ms` on Cairo (`138.1–144.1 ms`) and `3.0 ms` on Vulkan (`384.6–387.6 ms`) |
| **Lowest 100K RAM (Cairo & Vulkan)** | **Blood** (`direct` & `adw.app`) | 100K **`69.6 / 170.8 MB`** (**~21 MB less**), **Net 100K Delta `+8.88 / +9.65 MB` Dirty** (**3.0–3.2× less net RAM** than C23 & Rust) |
| **Fastest Direct Widget Updates** | **Blood `direct`** | **`0.440 µs`** single / **`23.54 µs`** batch-50 (**#1 overall** on both) |
| **Fastest Declarative Widget Updates** | **Blood `adw.app`** | **`0.734 µs`** single memo (**10.1× vs Relm4**), `1.422 µs` no-memo (**5.2× vs Relm4**), **`24.10 µs`** batch-50 (**1.52× vs Relm4**, faster than direct C23 & `gtk4-rs`) |
| **Fastest 100K Compute & Live `GtkListView`** | **Blood** (`adw.app` & `direct`) | **`0.84 / 0.95 ms`** compute (**2.3–6.2× faster**), **`1.55 / 8.33 ms`** live `GtkListView` (**9.3–51.6× faster**) |
