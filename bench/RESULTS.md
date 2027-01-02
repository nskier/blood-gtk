# GTK4 + Libadwaita Cross-Language 6-Way Benchmark Report

A stack-optimized 6-way benchmark comparing **six** GTK4 + Libadwaita implementations running the same end-to-end workloads on live Wayland (both `GSK_RENDERER=cairo` and default Vulkan GSK on an NVIDIA RTX 3060) on **Blood `0.0.30`**:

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
| **Blood Toolchain** | `blood 0.0.30` (`BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build --release --opt 3 --lto full --strip-blame`, plus `strip` for stripped size; `c_flags` with `-ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables`) |

### Scope, Controls & Caveats
- **Maximum optimization on every stack**: C23 and C23 + `.ui` use `-O3 -march=native -flto=full -s` + glibc AVX2 `memmem`; Rust uses `opt-level=3`, `lto="fat"`, `codegen-units=1`, `panic="abort"`, `strip=true`, `target-cpu=native`, `#[tracker::track]`, and AVX2 `memchr::memmem::Finder`; Blood uses `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, `--release --opt 3 --lto full --strip-blame`, section-GC'd C23 shims, single-threaded `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, and `@overflow(wrap)`.
- **Stack-specific list model vs matched algorithm**: every implementation scans all 100,000 synthetic rows single-threaded and formats every matching row (`matched_err == 5000`, `matched_vulkan == 16667`, `bytes_err == 618403`, `bytes_vulkan == 2101728`). For the GTK list-view update and 100K memory rows, C and Rust use standard `GtkStringList` replacement (`gtk_string_list_splice`), whereas Blood uses its custom zero-GObject-per-row `BloodVListModel` (packed arena + LZ4 block compression above 2.5 MB + weak-ref live-item identity table). This measures each stack's idiomatic optimized list path rather than identical `GListModel` implementations.
- **Declarative dispatch path difference**: `blood-adw-app` drives `on` + `View.reset` + `Reconciler.commit_view` directly in the loop (reported both with `v.memo` at `0.746 µs` and without `v.memo` at `1.504 µs`), whereas `Relm4` dispatches via `controller.emit` + `GMainContext::iteration` (`9.626 µs`). Both include native `gtk_label_set_text` mutation; `Relm4` also pays its standard channel + GLib context poll overhead.
- **20-round interleaved startup**: both Cairo and Vulkan cold startup run 20 round-robin rounds across all 6 binaries with rotated execution order (`(round + i) % 6`) after GPU P-state warmup. Because all six implementations cluster within ~4.1 ms on Cairo and ~8.6 ms on Vulkan, cold startup is dominated (>97%) by GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime differences.
- **Transparent RAM separation (`rss-base` vs `rss-hold` vs `rss-delta`)**: every implementation is measured BOTH as an idle 50-label window (`rss-base`, 0 list rows — exposing GTK4/Libadwaita/Vulkan/LLVM's fixed floor) AND with all 100,000 rows loaded (`rss-hold`), reporting the **Net 100K Workload Delta (`100K − base`)**. Note that the synthetic log corpus is highly repetitive, which favors `BloodVListModel`'s LZ4 block compression in `rss-hold` (filtered `ERR`/`vulkan` payloads are below the 2.5 MB threshold and uncompressed).
- **Median-of-3 real incremental rebuilds**: mutates an actual string literal / `.ui` title across 3 distinct edits (`v2`, `v3`, `v4`) so cached hits cannot skew results.
- **Harness assertions**: every binary asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, `rows == 0` (`rss-base`), `rows == 100000` (`rss-hold`), and matched row/byte counts. Native shim ASan+UBSan and ABI verification live separately in `tests/run_native_checks.sh`.

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Incremental Rebuild *(med. of 3)* |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 1.27 s | 1.00 s |
| **C23 + `.ui` (`GtkBuilder`)** | 43.4 KB (44,400 B) | 48.3 KB (49,480 B) | 113 | **0.87 s** | 0.86 s |
| **Rust `gtk4-rs` (direct)** | 365.5 KB (374,288 B) | 2,080.0 KB (2.03 MB) | 113 | 61.74 s | 4.78 s |
| **Rust `Relm4` (declarative)** | 469.7 KB (480,936 B) | 2,256.8 KB (2.20 MB) | 113 | 62.65 s | 5.60 s |
| **Blood `blood-gtk` (direct)** | 190.7 KB (195,296 B) | 191.1 KB (195,696 B) | 113 | 2.53 s | **0.84 s** |
| **Blood `adw.app` (declarative)** | 314.7 KB (322,272 B) | 315.1 KB (322,672 B) | 113 | 2.59 s | 1.08 s |

**Workspace `blood check` (all 14 packages, 2,609 GIR bindings, Blood `0.0.30`):**
- **Cold (fresh `--db`, median of 3):** **`1.67 s`** (`[1.915, 1.669, 1.647]`)
- **Warm (cached `--db`, median of 3):** **`0.007 s`** (`[0.007, 0.007, 0.007]`)

**Key highlights**:
- **Smaller than Rust in both tiers:** With `-ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables` dropping unused C shim code and Blood `0.0.30` stripping unused pool/lockdep runtime code, `blood-direct` (`190.7 KB`) is **174.8 KB (-47.8%) smaller than direct `Rust gtk4-rs` (`365.5 KB`)**, and declarative `blood-adw-app` (`314.7 KB`) is **50.8 KB smaller than direct `Rust gtk4-rs`** and **154.9 KB (-33.0%) smaller than `Rust Relm4` (`469.7 KB`)**. C23 (`27.4 KB`) and C23 + `.ui` (`43.4 KB`) remain smallest overall because C links zero language runtime.
- **Build speed:** Full-LTO clean Blood builds (`2.53–2.59 s`) are **24.2–24.4× faster than Rust** (`61.74–62.65 s`), and uncached median-of-3 full-LTO incremental rebuilds (`0.84–1.08 s`) are **5.2–5.7× faster than Rust** (`4.78–5.60 s`) — with `blood-direct` (`0.84 s`) matching `C23 + .ui` (`0.86 s`) and beating direct `C23` (`1.00 s`).

---

## 2. Cold Startup to First Painted Frame (20 Interleaved Round-Robin Rounds)

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick across **20 interleaved rounds** (order rotated every round):

| Implementation | Cairo Median | Cairo Trimmed Mean | Cairo p10–p90 | Vulkan Median | Vulkan Trimmed Mean | Vulkan p10–p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **137.8 ms** | **139.5 ms** | 135.7–160.9 ms | 382.6 ms | 385.3 ms | 376.2–399.3 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 141.9 ms | 143.9 ms | 137.1–153.0 ms | 381.7 ms | 384.3 ms | 373.1–401.8 ms |
| **Rust `gtk4-rs` (direct)** | 138.9 ms | 140.2 ms | 135.9–151.5 ms | 389.0 ms | 388.6 ms | 380.7–400.7 ms |
| **Rust `Relm4` (declarative)** | 138.2 ms | 140.2 ms | **135.2**–152.6 ms | **380.5 ms** | **379.9 ms** | **367.3**–**389.7 ms** |
| **Blood `blood-gtk` (direct)** | 138.9 ms | 139.7 ms | 136.1–**147.4 ms** | 382.2 ms | 383.2 ms | 376.4–395.7 ms |
| **Blood `adw.app` (declarative)** | 140.3 ms | 142.6 ms | 136.3–153.2 ms | 380.8 ms | 380.8 ms | 371.0–395.5 ms |

**Takeaway**: All six stacks cluster tightly on cold startup — within a **4.1 ms** band on Cairo (`137.8–141.9 ms`, Blood `direct` tightest p90 at `147.4 ms`) and **8.6 ms** on Vulkan (`380.5–389.0 ms`, Blood `adw.app` `0.3 ms` behind #1). Cold startup is >97% GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime overhead.

---

## 3. Live Memory (RAM) — Idle Baseline vs 100K Rows vs Net Workload Delta

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames for BOTH:
- **`rss-base`**: idle `800×600` 50-label window (0 list rows — measures GTK4 + Libadwaita + Vulkan/LLVM fixed floor), and
- **`rss-hold`**: the exact same app with **100,000 synthetic rows** loaded into the recycled `GtkListView`, plus
- **Net 100K Workload Delta (`100K − base`)**: isolates the true memory cost of each stack's 100K list workload.

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 61.73 MB *(13.22)* | 90.36 MB *(41.77)* | +28.63 MB | +28.55 MB | 90.36 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 61.85 MB *(13.33)* | 90.43 MB *(41.80)* | +28.58 MB | +28.47 MB | 90.43 MB |
| **Rust `gtk4-rs` (direct)** | 61.93 MB *(13.39)* | 90.79 MB *(41.98)* | +28.86 MB | +28.59 MB | 93.46 MB |
| **Rust `Relm4` (declarative)** | 62.10 MB *(13.38)* | 91.11 MB *(42.09)* | +29.01 MB | +28.71 MB | 91.11 MB |
| **Blood `blood-gtk` (direct)** | **60.62 MB** *(**11.83**)* | **69.55 MB** *(**20.79**)* | +8.93 MB | **+8.96 MB** | **69.55 MB** |
| **Blood `adw.app` (declarative)** | 60.82 MB *(11.88)* | 69.67 MB *(20.87)* | **+8.85 MB** | +8.99 MB | 69.67 MB |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 162.76 MB *(42.62)* | 191.77 MB *(71.24)* | +29.01 MB | +28.62 MB | 206.60 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 162.64 MB *(41.98)* | 191.66 MB *(71.23)* | +29.02 MB | +29.25 MB | 206.49 MB |
| **Rust `gtk4-rs` (direct)** | 163.06 MB *(41.66)* | 192.32 MB *(70.79)* | +29.26 MB | +29.13 MB | 207.15 MB |
| **Rust `Relm4` (declarative)** | 163.02 MB *(42.23)* | 192.07 MB *(71.05)* | +29.05 MB | +28.82 MB | 206.90 MB |
| **Blood `blood-gtk` (direct)** | **161.43 MB** *(**40.70**)* | **170.90 MB** *(**50.11**)* | **+9.47 MB** | **+9.41 MB** | **185.73 MB** |
| **Blood `adw.app` (declarative)** | 161.60 MB *(40.71)* | 171.35 MB *(50.39)* | +9.75 MB | +9.68 MB | 186.18 MB |

**Why Blood uses 3.0–3.2× less Net 100K Workload RAM (~21 MB less total RSS, ~19–20 MB less Private Dirty) than C23 and Rust**:
1. **Idle baseline (`rss-base`)**: GTK4, Libadwaita, fonts, and the Vulkan/LLVM stack account for the fixed `~61–62 MB` (Cairo) / `~161–163 MB` (Vulkan) floor across all six stacks. Blood's `std.mem.trim_heap()` + lazy event buffers keep private heap lean (`11.83–11.88 MB` Cairo Dirty vs `13.22–13.39 MB`; `40.70–40.71 MB` Vulkan Dirty vs `41.66–42.62 MB`).
2. **100K virtualized list (`rss-hold`)**: `BloodVListModel` eliminates both GTK's 100,000 `GtkStringObject` GObjects (~10 MB) and the uncompressed 11.89 MiB raw text arena + 400 KB offset table via **transparent headerless LZ4 block compression** (256-row blocks, raw fallback for incompressible blocks, 4-slot viewport decode cache, thresholded at `> 2.5 MB` so filtered `vlist-100k` payloads stay uncompressed).
3. **Result**: Net 100K workload `Private_Dirty` is **`+8.96–8.99 MB` (Cairo) / `+9.41–9.68 MB` (Vulkan)** — **3.0–3.2× smaller** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` (`+28.5–29.3 MB`).

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 5 Interleaved Rounds)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 5 interleaved round-robin rounds):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.438 µs/iter** | **22.49 µs/iter** | SWAR `blood_gtk_label_set_text` (0 PLT `memcpy`/`memchr`) |
| **Rust `gtk4-rs` (direct)** | 0.490 µs/iter | 26.84 µs/iter | Reused `String` + `Label::set_text` |
| **C23 (direct)** | 0.543 µs/iter | 28.86 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **C23 + `.ui` (`GtkBuilder`)** | 0.557 µs/iter | 28.24 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **0.746 µs/iter** *(2 lazy O(1) skips, 1 mut)* | — | Flat `try_commit_flat` + true O(1) lazy `v.memo` + inline `<=16B` text |
| **Blood `adw.app` (SoA diff, no memo)** | 1.504 µs/iter *(50 nodes diffed, 1 mut)* | 23.96 µs/iter *(50 muts)* | Zero-recursion flat `HotNode` stream + `View.reset`/`commit_view` |
| **Rust `Relm4` (`#[tracker::track]`)** | 9.626 µs/iter | 37.35 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Takeaway**:
- **Direct tier**: **Blood `direct` wins both `update-single` (`0.438 µs`) and `update-batch50` (`22.49 µs`)**, ahead of Rust `gtk4-rs` (`0.490` / `26.84 µs`), C23 (`0.543` / `28.86 µs`), and C23 + `.ui` (`0.557` / `28.24 µs`).
- **Declarative Elm/TEA tier**:
  - **`adw.app` with `v.memo` (`0.746 µs`) is 12.9× faster than Rust `Relm4` (`9.626 µs`)** — **308 ns** above raw `gtk_label_set_text`.
  - **Without `v.memo` (`1.504 µs`, diffing all 50 nodes every frame)**, `adw.app` is **6.4× faster than `Relm4` with `#[tracker::track]`**.
  - **On `update-batch50` (`23.96 µs`)**, declarative `adw.app` is **1.56× faster than `Rust Relm4` (`37.35 µs`)** and faster than direct `Rust gtk4-rs` (`26.84 µs`), `C23 + .ui` (`28.24 µs`), and `C23` (`28.86 µs`).

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), single-threaded, 1 warmup + 5 timed runs × 5 interleaved rounds (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Blood `blood-gtk` (direct)** | **0.847 ms** | 0.982 ms | **1.447 ms** | **8.394 ms** |
| **Blood `adw.app` (declarative)** | 0.882 ms | **0.977 ms** | 1.865 ms | 9.127 ms |
| **Rust `gtk4-rs` (direct)** | 2.668 ms | 2.218 ms | 75.691 ms | 76.487 ms |
| **Rust `Relm4` (declarative)** | 2.745 ms | 2.345 ms | 77.949 ms | 78.267 ms |
| **C23 (direct)** | 5.128 ms | 3.178 ms | 78.138 ms | 78.630 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 5.116 ms | 3.168 ms | 79.179 ms | 81.040 ms |

**Takeaway**:
- **Sub-millisecond single-threaded 100K compute (`0.847 / 0.977 ms`)**: **2.3–3.2× faster than Rust `memchr` AVX2** and **3.2–6.1× faster than C23**.
- **End-to-end live `GtkListView` refresh** (model update + main-context drain): **9.1–54.7× faster** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` using `GtkStringList`.

---

## Summary: Where Each Stack Wins

| Category | Winner | Result |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB`) / **C23 + `.ui`** (`43.4 KB`); **Blood beats Rust** | Blood **`190.7 KB`** direct (**-47.8% vs `gtk4-rs`**) / **`314.7 KB`** declarative (**-33.0% vs `Relm4`**, **50.8 KB** smaller than direct `gtk4-rs` `365.5 KB`) |
| **Fastest Clean & Incremental Builds** | **C23 + `.ui`** (`0.87 s` clean) / **Blood `direct`** (`0.84 s` incr); **Blood crushes Rust** | Blood **`2.53–2.59 s` clean** (**24.2–24.4× faster than Rust**), **`0.84–1.08 s` incr** (**5.2–5.7× faster than Rust**); workspace `blood check`: **`1.67 s` cold / `0.007 s` warm** |
| **Cold Startup (20× Interleaved)** | **C23** (Cairo `137.8 ms`) / **Rust `Relm4`** (Vulkan `380.5 ms`) | All 6 clustered within `4.1 ms` on Cairo (`137.8–141.9 ms`) and `8.6 ms` on Vulkan (`380.5–389.0 ms`, Blood `adw.app` `380.8 ms`) |
| **Lowest 100K RAM (Cairo & Vulkan)** | **Blood** (`direct` & `adw.app`) | 100K **`69.6 / 170.9 MB`** (**~21 MB less**), **Net 100K Delta `+8.96 / +9.41 MB` Dirty** (**3.0–3.2× less net RAM** than C23 & Rust) |
| **Fastest Direct Widget Updates** | **Blood `direct`** | **`0.438 µs`** single / **`22.49 µs`** batch-50 (**#1 overall** on both) |
| **Fastest Declarative Widget Updates** | **Blood `adw.app`** | **`0.746 µs`** single memo (**12.9× vs Relm4**), `1.504 µs` no-memo (**6.4× vs Relm4**), **`23.96 µs`** batch-50 (**1.56× vs Relm4**, faster than direct C23 & `gtk4-rs`) |
| **Fastest 100K Compute & Live `GtkListView`** | **Blood** (`direct` & `adw.app`) | **`0.85 / 0.98 ms`** compute (**2.3–6.1× faster**), **`1.45 / 8.39 ms`** live `GtkListView` (**9.1–54.7× faster**) |
