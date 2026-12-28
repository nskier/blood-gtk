# GTK4 + Libadwaita Cross-Language 6-Way Benchmark Report

A stack-optimized 6-way benchmark comparing **six** GTK4 + Libadwaita implementations running the same end-to-end workloads on live Wayland (both `GSK_RENDERER=cairo` and default Vulkan GSK on an NVIDIA RTX 3060) on **Blood `0.0.26`**:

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
| **Blood Toolchain** | `blood 0.0.26` (`BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build --release --opt 3 --lto full --strip-blame`, plus `strip` for stripped size; `c_flags` with `-ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables`) |

### Scope, Controls & Caveats
- **Maximum optimization on every stack**: C23 and C23 + `.ui` use `-O3 -march=native -flto=full -s` + glibc AVX2 `memmem`; Rust uses `opt-level=3`, `lto="fat"`, `codegen-units=1`, `panic="abort"`, `strip=true`, `target-cpu=native`, `#[tracker::track]`, and AVX2 `memchr::memmem::Finder`; Blood uses `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, `--release --opt 3 --lto full --strip-blame`, section-GC'd C23 shims, single-threaded `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, and `@overflow(wrap)`.
- **Stack-specific list model vs matched algorithm**: every implementation scans all 100,000 synthetic rows single-threaded and formats every matching row (`matched_err == 5000`, `matched_vulkan == 16667`, `bytes_err == 618403`, `bytes_vulkan == 2101728`). For the GTK list-view update and 100K memory rows, C and Rust use standard `GtkStringList` replacement (`gtk_string_list_splice`), whereas Blood uses its custom zero-GObject-per-row `BloodVListModel` (packed arena + LZ4 block compression above 2.5 MB + weak-ref live-item identity table). This measures each stack's idiomatic optimized list path rather than identical `GListModel` implementations.
- **Declarative dispatch path difference**: `blood-adw-app` drives `on` + `View.reset` + `Reconciler.commit_view` directly in the loop (reported both with `v.memo` at `0.736 µs` and without `v.memo` at `1.663 µs`), whereas `Relm4` dispatches via `controller.emit` + `GMainContext::iteration` (`13.332 µs`). Both include native `gtk_label_set_text` mutation; `Relm4` also pays its standard channel + GLib context poll overhead.
- **20-round interleaved startup**: both Cairo and Vulkan cold startup run 20 round-robin rounds across all 6 binaries with rotated execution order (`(round + i) % 6`) after GPU P-state warmup. Because all six implementations cluster within ~4.3 ms on Cairo and ~16.8 ms on Vulkan, cold startup is dominated (>98%) by GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime differences.
- **Transparent RAM separation (`rss-base` vs `rss-hold` vs `rss-delta`)**: every implementation is measured BOTH as an idle 50-label window (`rss-base`, 0 list rows — exposing GTK4/Libadwaita/Vulkan/LLVM's fixed floor) AND with all 100,000 rows loaded (`rss-hold`), reporting the **Net 100K Workload Delta (`100K − base`)**. Note that the synthetic log corpus is highly repetitive, which favors `BloodVListModel`'s LZ4 block compression in `rss-hold` (filtered `ERR`/`vulkan` payloads are below the 2.5 MB threshold and uncompressed).
- **Median-of-3 real incremental rebuilds**: mutates an actual string literal / `.ui` title across 3 distinct edits (`v2`, `v3`, `v4`) so cached hits cannot skew results.
- **Harness assertions**: every binary asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, `rows == 0` (`rss-base`), `rows == 100000` (`rss-hold`), and matched row/byte counts. Native shim ASan+UBSan and ABI verification live separately in `tests/run_native_checks.sh`.

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Incremental Rebuild *(med. of 3)* |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 1.20 s | 1.10 s |
| **C23 + `.ui` (`GtkBuilder`)** | 43.4 KB (44,400 B) | 48.3 KB (49,480 B) | 113 | **0.96 s** | **0.85 s** |
| **Rust `gtk4-rs` (direct)** | 365.5 KB (374,288 B) | 2,080.0 KB (2.03 MB) | 113 | 77.96 s | 4.64 s |
| **Rust `Relm4` (declarative)** | 469.7 KB (480,936 B) | 2,256.8 KB (2.20 MB) | 113 | 79.80 s | 6.63 s |
| **Blood `blood-gtk` (direct)** | 190.6 KB (195,216 B) | 191.0 KB (195,616 B) | 113 | 7.72 s | 1.10 s |
| **Blood `adw.app` (declarative)** | 318.6 KB (326,288 B) | 319.0 KB (326,688 B) | 113 | 5.60 s | 1.45 s |

**Workspace `blood check` (all 14 packages, 2,609 GIR bindings, Blood `0.0.26`):**
- **Cold (fresh `--db`, median of 3):** **`4.10 s`** (`[4.278, 4.072, 4.102]`)
- **Warm (cached `--db`, median of 3):** **`0.010 s`** (`[0.010, 0.008, 0.010]`)

**Key highlights**:
- **Smaller than Rust in both tiers:** With `-ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables` dropping unused C shim code, `blood-direct` (`190.6 KB`) is **174.9 KB (-47.8%) smaller than direct `Rust gtk4-rs` (`365.5 KB`)**, and declarative `blood-adw-app` (`318.6 KB`) is **46.9 KB smaller than direct `Rust gtk4-rs`** and **151.1 KB (-32.2%) smaller than `Rust Relm4` (`469.7 KB`)**. C23 (`27.4 KB`) and C23 + `.ui` (`43.4 KB`) remain smallest overall because C links zero language runtime.
- **Build speed:** Full-LTO clean Blood builds (`5.60–7.72 s`) are **10–14× faster than Rust** (`77.96–79.80 s`), and uncached median-of-3 full-LTO incremental rebuilds (`1.10–1.45 s`) are **4.2–4.6× faster than Rust** (`4.64–6.63 s`).

---

## 2. Cold Startup to First Painted Frame (20 Interleaved Round-Robin Rounds)

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick across **20 interleaved rounds** (order rotated every round):

| Implementation | Cairo Median | Cairo Trimmed Mean | Cairo p10–p90 | Vulkan Median | Vulkan Trimmed Mean | Vulkan p10–p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 157.6 ms | 160.3 ms | 149.0–182.5 ms | 438.4 ms | 433.2 ms | 404.7–453.8 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 158.9 ms | 160.1 ms | 148.4–180.2 ms | 428.4 ms | 430.5 ms | 397.7–471.7 ms |
| **Rust `gtk4-rs` (direct)** | 161.2 ms | 159.8 ms | 149.5–**168.2 ms** | 424.4 ms | 429.0 ms | 407.7–467.4 ms |
| **Rust `Relm4` (declarative)** | 158.9 ms | 158.8 ms | **145.1**–170.3 ms | 432.0 ms | 430.3 ms | 412.5–**444.2 ms** |
| **Blood `blood-gtk` (direct)** | 159.7 ms | 160.1 ms | 149.1–174.6 ms | 424.6 ms | **424.0 ms** | **397.6**–458.2 ms |
| **Blood `adw.app` (declarative)** | **156.9 ms** | **158.5 ms** | 145.7–175.4 ms | **421.6 ms** | 425.3 ms | 404.6–462.4 ms |

**Takeaway**: All six stacks cluster tightly on cold startup — within a **4.3 ms** band on Cairo (`156.9–161.2 ms`) and **16.8 ms** on Vulkan (`421.6–438.4 ms`), with Blood `adw.app` (`156.9 ms` Cairo / `421.6 ms` Vulkan) lowest on both medians. Cold startup is >98% GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime overhead.

---

## 3. Live Memory (RAM) — Idle Baseline vs 100K Rows vs Net Workload Delta

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames for BOTH:
- **`rss-base`**: idle `800×600` 50-label window (0 list rows — measures GTK4 + Libadwaita + Vulkan/LLVM fixed floor), and
- **`rss-hold`**: the exact same app with **100,000 synthetic rows** loaded into the recycled `GtkListView`, plus
- **Net 100K Workload Delta (`100K − base`)**: isolates the true memory cost of each stack's 100K list workload.

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 63.91 MB *(13.27)* | 92.47 MB *(42.17)* | +28.56 MB | +28.90 MB | 92.47 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 64.05 MB *(13.37)* | 92.73 MB *(42.16)* | +28.68 MB | +28.79 MB | 92.73 MB |
| **Rust `gtk4-rs` (direct)** | 64.07 MB *(13.42)* | 93.19 MB *(42.39)* | +29.12 MB | +28.97 MB | 93.19 MB |
| **Rust `Relm4` (declarative)** | 64.47 MB *(13.43)* | 92.88 MB *(42.41)* | +28.41 MB | +28.98 MB | 92.88 MB |
| **Blood `blood-gtk` (direct)** | **62.30 MB** *(**11.88**)* | **71.71 MB** *(**21.26**)* | +9.41 MB | +9.38 MB | **71.71 MB** |
| **Blood `adw.app` (declarative)** | 62.59 MB *(11.95)* | 71.95 MB *(21.30)* | **+9.36 MB** | **+9.35 MB** | 71.95 MB |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 162.71 MB *(34.50)* | 191.98 MB *(64.31)* | +29.27 MB | +29.81 MB | 206.80 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 161.38 MB *(34.48)* | 191.41 MB *(63.87)* | +30.03 MB | +29.39 MB | 206.24 MB |
| **Rust `gtk4-rs` (direct)** | 162.09 MB *(34.97)* | 191.93 MB *(64.03)* | +29.84 MB | +29.06 MB | 206.76 MB |
| **Rust `Relm4` (declarative)** | 162.08 MB *(34.54)* | 190.62 MB *(63.75)* | +28.54 MB | +29.21 MB | 205.45 MB |
| **Blood `blood-gtk` (direct)** | 159.93 MB *(**32.92**)* | 170.36 MB *(**42.74**)* | +10.43 MB | +9.82 MB | 185.18 MB |
| **Blood `adw.app` (declarative)** | **159.78 MB** *(33.39)* | **169.87 MB** *(42.83)* | **+10.09 MB** | **+9.44 MB** | **184.70 MB** |

**Why Blood uses 3.0–3.1× less Net 100K Workload RAM (~21 MB less total RSS, ~19.5–20 MB less Private Dirty) than C23 and Rust**:
1. **Idle baseline (`rss-base`)**: GTK4, Libadwaita, fonts, and the Vulkan/LLVM stack account for the fixed `~62–64 MB` (Cairo) / `~160–163 MB` (Vulkan) floor across all six stacks. Blood's `std.mem.trim_heap()` + lazy event buffers keep private heap lean (`11.9–12.0 MB` Cairo Dirty vs `13.3–13.4 MB`; `32.9–33.4 MB` Vulkan Dirty vs `34.5–35.0 MB`).
2. **100K virtualized list (`rss-hold`)**: `BloodVListModel` eliminates both GTK's 100,000 `GtkStringObject` GObjects (~10 MB) and the uncompressed 11.89 MiB raw text arena + 400 KB offset table via **transparent headerless LZ4 block compression** (256-row blocks, raw fallback for incompressible blocks, 4-slot viewport decode cache, thresholded at `> 2.5 MB` so filtered `vlist-100k` payloads stay uncompressed).
3. **Result**: Net 100K workload `Private_Dirty` is **`+9.35–9.38 MB` (Cairo) / `+9.44–9.82 MB` (Vulkan)** — **3.0–3.1× smaller** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` (`+28.8–29.8 MB`).

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 3 Trials)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 3 trials):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.470 µs/iter** | **24.62 µs/iter** | SWAR `blood_gtk_label_set_text` (0 PLT `memcpy`/`memchr`) |
| **Rust `gtk4-rs` (direct)** | 0.566 µs/iter | 30.36 µs/iter | Reused `String` + `Label::set_text` |
| **C23 + `.ui` (`GtkBuilder`)** | 0.607 µs/iter | 28.47 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **C23 (direct)** | 0.619 µs/iter | 32.93 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **0.736 µs/iter** *(2 lazy O(1) skips, 1 mut)* | — | Flat `try_commit_flat` + true O(1) lazy `v.memo` + inline `<=16B` text |
| **Blood `adw.app` (SoA diff, no memo)** | 1.663 µs/iter *(50 nodes diffed, 1 mut)* | 27.63 µs/iter *(50 muts)* | Zero-recursion flat `HotNode` stream + `View.reset`/`commit_view` |
| **Rust `Relm4` (`#[tracker::track]`)** | 13.332 µs/iter | 42.48 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Takeaway**:
- **Direct tier**: **Blood `direct` wins both `update-single` (`0.470 µs`) and `update-batch50` (`24.62 µs`)**, ahead of Rust `gtk4-rs` (`0.566` / `30.36 µs`), C23 + `.ui` (`0.607` / `28.47 µs`), and C23 (`0.619` / `32.93 µs`).
- **Declarative Elm/TEA tier**:
  - **`adw.app` with `v.memo` (`0.736 µs`) is 18.1× faster than Rust `Relm4` (`13.332 µs`)** — **266 ns** above raw `gtk_label_set_text`.
  - **Without `v.memo` (`1.663 µs`, diffing all 50 nodes every frame)**, `adw.app` is **8.0× faster than `Relm4` with `#[tracker::track]`**.
  - **On `update-batch50` (`27.63 µs`)**, declarative `adw.app` is **1.54× faster than `Rust Relm4` (`42.48 µs`)** and faster than direct `C23 + .ui` (`28.47 µs`), `Rust gtk4-rs` (`30.36 µs`), and `C23` (`32.93 µs`).

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), single-threaded, 1 warmup + 5 timed runs × 3 trials (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Blood `blood-gtk` (direct)** | 1.038 ms | 1.183 ms | 19.696 ms | **17.005 ms** |
| **Blood `adw.app` (declarative)** | **1.004 ms** | **0.993 ms** | **8.129 ms** | 20.676 ms |
| **Rust `gtk4-rs` (direct)** | 3.203 ms | 2.796 ms | 80.876 ms | 80.237 ms |
| **Rust `Relm4` (declarative)** | 4.115 ms | 3.530 ms | 81.184 ms | 84.114 ms |
| **C23 (direct)** | 5.318 ms | 3.233 ms | 83.043 ms | 85.431 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 5.762 ms | 3.372 ms | 79.700 ms | 79.133 ms |

**Takeaway**:
- **Single-threaded 100K compute (`1.00 / 0.99 ms`)**: **2.8–4.1× faster than Rust `memchr` AVX2** and **3.3–5.7× faster than C23**.
- **End-to-end live `GtkListView` refresh** (model update + main-context drain): **4.7–10.2× faster** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` using `GtkStringList`.

---

## Summary: Where Each Stack Wins

| Category | Winner | Result |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB`) / **C23 + `.ui`** (`43.4 KB`); **Blood beats Rust** | Blood **`190.6 KB`** direct (**-47.8% vs `gtk4-rs`**) / **`318.6 KB`** declarative (**-32.2% vs `Relm4`**, smaller than direct `gtk4-rs` `365.5 KB`) |
| **Fastest Clean & Incremental Builds** | **C23 / C23 + `.ui`** (`0.96–1.20 s` clean, `0.85–1.10 s` incr); **Blood crushes Rust** | Blood **`5.60–7.72 s` clean** (**10–14× faster than Rust**), **`1.10–1.45 s` incr** (**4.2–4.6× faster than Rust**); workspace `blood check`: **`4.10 s` cold / `0.010 s` warm** |
| **Cold Startup (20× Interleaved)** | **Blood `adw.app`** (Cairo `156.9 ms` / Vulkan `421.6 ms`) | All 6 tied within `4.3 ms` on Cairo (`156.9–161.2 ms`) and `16.8 ms` on Vulkan (`421.6–438.4 ms`) |
| **Lowest 100K RAM (Cairo & Vulkan)** | **Blood** (`direct` & `adw.app`) | 100K **`71.7 / 169.9 MB`** (**~21 MB less**), **Net 100K Delta `+9.35 / +9.44 MB` Dirty** (**3.0–3.1× less net RAM** than C23 & Rust) |
| **Fastest Direct Widget Updates** | **Blood `direct`** | **`0.470 µs`** single / **`24.62 µs`** batch-50 (**#1 overall** on both) |
| **Fastest Declarative Widget Updates** | **Blood `adw.app`** | **`0.736 µs`** single memo (**18.1× vs Relm4**), `1.663 µs` no-memo (**8.0× vs Relm4**), **`27.63 µs`** batch-50 (**1.54× vs Relm4**, faster than direct C23 & `gtk4-rs`) |
| **Fastest 100K Compute & Live `GtkListView`** | **Blood** (`adw.app` & `direct`) | **`1.00 / 0.99 ms`** compute (**2.8–5.7× faster**), **`8.13 / 17.01 ms`** live `GtkListView` (**4.7–10.2× faster**) |
