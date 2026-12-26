# GTK4 + Libadwaita Cross-Language 6-Way Benchmark Report

> **Historical baseline note:** The dataset in [`results.json`](./results.json) was recorded on **Blood `0.0.22`** (prior to the Blood `0.0.24` upgrade and `BloodVListModel` weak-pointer identity cache). Re-run [`run_benchmarks.py`](./run_benchmarks.py) to refresh numbers on newer toolchains.

A stack-optimized 6-way benchmark comparing **six** GTK4 + Libadwaita implementations running the same end-to-end workloads on live Wayland (both `GSK_RENDERER=cairo` and default Vulkan GSK on an NVIDIA RTX 3060):

1. **C23 (direct GTK4 + Libadwaita)** — raw imperative C baseline (`-std=c23 -O3 -march=native -flto=full`)
2. **C23 + `.ui` (`GtkBuilder` template)** — idiomatic GNOME C23 workflow using C23 `#embed "window.ui"` + `gtk_builder_new_from_string` (`-std=c23 -O3 -march=native -flto=full`)
3. **Rust `gtk4-rs` + `libadwaita` (direct)** — idiomatic safe Rust direct bindings (`opt-level=3`, `lto="fat"`, `target-cpu=native`, `memchr` AVX2)
4. **Rust `Relm4` (declarative)** — idiomatic Elm/TEA over GTK4 + Libadwaita (`#[relm4::component]`, `SimpleComponent`, `view!`, `#[tracker::track]`), the direct architectural peer of `adw.app`
5. **Blood `blood-gtk` (direct)** — zero-`std.Unsafe` Blood direct bindings (`gobject` + `gtk` + `adw`) using `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, direct zero-shim `libgtk-4`/`libadwaita-1` FFI, `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, `@overflow(wrap)`, SWAR `blood_gtk_label_set_text`, and fused-AVX2 / LZ4 block-compressed zero-GObject `BloodVListModel`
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
| **Blood Toolchain** | `blood 0.0.22` (`BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build --release --opt 3 --lto full --strip-blame`, plus `strip` for stripped size) |

### Scope, Controls & Caveats
- **Maximum optimization on every stack**: C23 and C23 + `.ui` use `-O3 -march=native -flto=full -s` + glibc AVX2 `memmem`; Rust uses `opt-level=3`, `lto="fat"`, `codegen-units=1`, `panic="abort"`, `strip=true`, `target-cpu=native`, `#[tracker::track]`, and AVX2 `memchr::memmem::Finder`; Blood uses `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, `--release --opt 3 --lto full --strip-blame`, single-threaded `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, and `@overflow(wrap)`.
- **Stack-specific list model vs matched algorithm**: every implementation scans all 100,000 synthetic rows single-threaded and formats every matching row (`matched_err == 5000`, `matched_vulkan == 16667`, `bytes_err == 618403`, `bytes_vulkan == 2101728`). For the GTK list-view update and 100K memory rows, C and Rust use standard `GtkStringList` replacement (`gtk_string_list_splice`), whereas Blood uses its custom zero-GObject-per-row `BloodVListModel` (packed arena + LZ4 block compression above 2.5 MB). This measures each stack's idiomatic optimized list path rather than identical `GListModel` implementations.
- **Declarative dispatch path difference**: `blood-adw-app` drives `on` + `View.reset` + `Reconciler.commit_view` directly in the loop (reported both with `v.memo` at `0.743 µs` and without `v.memo` at `1.511 µs`), whereas `Relm4` dispatches via `controller.emit` + `GMainContext::iteration` (`7.254 µs`). Both include native `gtk_label_set_text` mutation; `Relm4` also pays its standard channel + GLib context poll overhead.
- **20-round interleaved startup**: both Cairo and Vulkan cold startup run 20 round-robin rounds across all 6 binaries with rotated execution order (`(round + i) % 6`) after GPU P-state warmup. Because all six implementations cluster within ~1.4 ms on Cairo and ~6 ms on Vulkan, cold startup is dominated (>98%) by GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime differences.
- **Transparent RAM separation (`rss-base` vs `rss-hold` vs `rss-delta`)**: every implementation is measured BOTH as an idle 50-label window (`rss-base`, 0 list rows — exposing GTK4/Libadwaita/Vulkan/LLVM's fixed floor) AND with all 100,000 rows loaded (`rss-hold`), reporting the **Net 100K Workload Delta (`100K − base`)**. Note that the synthetic log corpus is highly repetitive, which favors `BloodVListModel`'s LZ4 block compression in `rss-hold` (filtered `ERR`/`vulkan` payloads are below the 2.5 MB threshold and uncompressed).
- **Median-of-3 real incremental rebuilds**: mutates an actual string literal / `.ui` title across 3 distinct edits (`v2`, `v3`, `v4`) so cached hits cannot skew results.
- **Harness assertions**: every binary asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, `rows == 0` (`rss-base`), `rows == 100000` (`rss-hold`), and matched row/byte counts. Native shim ASan+UBSan and ABI verification live separately in `tests/run_native_checks.sh`.

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Incremental Rebuild *(med. of 3)* |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 0.87 s | **0.72 s** |
| **C23 + `.ui` (`GtkBuilder`)** | 43.4 KB (44,400 B) | 48.3 KB (49,480 B) | 113 | **0.75 s** | 0.75 s |
| **Rust `gtk4-rs` (direct)** | 364.6 KB (373,368 B) | 2,098.3 KB (2.05 MB) | 113 | 52.41 s | 3.76 s |
| **Rust `Relm4` (declarative)** | 467.0 KB (478,160 B) | 2,273.7 KB (2.22 MB) | 113 | 55.86 s | 4.88 s |
| **Blood `blood-gtk` (direct)** | **191.6 KB** (196,240 B) | **192.0 KB** (196,640 B) | 113 | **1.27 s** | **0.78 s** |
| **Blood `adw.app` (declarative)** | **295.6 KB** (302,736 B) | **296.0 KB** (303,136 B) | 113 | **1.50 s** | **0.97 s** |

**Key highlights**:
- **Sub-200 KB direct (`191.6 KB`) and sub-300 KB declarative (`295.6 KB`) even at `--opt 3`!** Declarative `blood-adw-app` (`295.6 KB`) is **69 KB smaller than direct imperative `Rust gtk4-rs` (`364.6 KB`)** and **171.4 KB (-36.7%) smaller than `Rust Relm4` (`467.0 KB`)**; `blood-direct` (`191.6 KB`) is **173 KB (-47.4%) smaller than `Rust gtk4-rs`** — powered by direct zero-shim `libgtk-4`/`libadwaita-1` FFI (deleting 142 dead dynamic symbols, cutting `blood_adw_shim.o` by 68.6%), consolidated `adw.app` cold `Backend` ops, and `--strip-blame` (matching C23 `-s` and Rust `strip=true` + `panic="abort"`). *(At `--opt z --strip-blame`, Blood drops further to **`155.6 KB`** direct and **`247.6 KB`** declarative.)* C23 (`27.4 KB`) and C23 + `.ui` (`43.4 KB`) remain smallest overall because C links zero language runtime (an empty 1-line Blood `fn main() -> u8 { 0 }` is `83.7 KB` for `std.rt`).
- **Build speed**: Parallel-sharded GIR v3 codegen (`14,495 LOC`, 2,609 FFI symbols) + `--strip-blame` delivers **1.27–1.50 s full-LTO clean builds** (**37–41× faster than Rust**) and **0.78–0.97 s uncached median-of-3 full-LTO incremental rebuilds** (**4.8–5.0× faster than Rust**, within **55 ms** of single-file C23).

---

## 2. Cold Startup to First Painted Frame (20 Interleaved Round-Robin Rounds)

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick across **20 interleaved rounds** (order rotated every round):

| Implementation | Cairo Median | Cairo Trimmed Mean | Cairo p10–p90 | Vulkan Median | Vulkan Trimmed Mean | Vulkan p10–p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 132.7 ms | 132.9 ms | 131.9–134.4 ms | 361.2 ms | 361.9 ms | 352.4–372.6 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 133.9 ms | 133.9 ms | 133.1–134.6 ms | 362.8 ms | 362.1 ms | 354.4–371.1 ms |
| **Rust `gtk4-rs` (direct)** | 132.8 ms | 132.9 ms | 132.3–133.4 ms | 359.8 ms | 361.3 ms | 353.1–370.6 ms |
| **Rust `Relm4` (declarative)** | **132.5 ms** | **132.7 ms** | 132.2–133.8 ms | 360.5 ms | 360.4 ms | 349.2–380.9 ms |
| **Blood `blood-gtk` (direct)** | 133.3 ms | 134.0 ms | 132.3–139.4 ms | **356.7 ms** | **359.1 ms** | 353.2–**367.6 ms** |
| **Blood `adw.app` (declarative)** | 133.0 ms | 133.1 ms | 132.4–134.5 ms | **358.9 ms** | **359.8 ms** | 350.6–372.6 ms |

**Takeaway**: All six stacks cluster tightly on cold startup — within a **1.4 ms** band on Cairo (`132.5–133.9 ms`) and **6.1 ms** on Vulkan (`356.7–362.8 ms`), with Blood `direct` (`356.7 ms`) and `adw.app` (`358.9 ms`) lowest on the 20-round Vulkan median. Cold startup is >98% GTK4/Libadwaita/Wayland/Vulkan initialization rather than language runtime overhead.

---

## 3. Live Memory (RAM) — Idle Baseline vs 100K Rows vs Net Workload Delta

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames for BOTH:
- **`rss-base`**: idle `800×600` 50-label window (0 list rows — measures GTK4 + Libadwaita + Vulkan/LLVM fixed floor), and
- **`rss-hold`**: the exact same app with **100,000 synthetic rows** loaded into the recycled `GtkListView`, plus
- **Net 100K Workload Delta (`100K − base`)**: isolates the true memory cost of each stack's 100K list workload.

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 62.03 MB *(13.21)* | 90.04 MB *(41.12)* | +28.01 MB | +27.91 MB | 90.04 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 62.26 MB *(13.31)* | 90.00 MB *(41.13)* | +27.74 MB | +27.82 MB | 90.00 MB |
| **Rust `gtk4-rs` (direct)** | 62.25 MB *(13.40)* | 90.16 MB *(41.32)* | +27.91 MB | +27.92 MB | 92.34 MB |
| **Rust `Relm4` (declarative)** | 62.86 MB *(13.39)* | 90.61 MB *(41.44)* | +27.75 MB | +28.05 MB | 90.61 MB |
| **Blood `blood-gtk` (direct)** | 62.71 MB *(**11.70**)* | **71.72 MB** *(**21.02**)* | **+9.01 MB** | **+9.32 MB** | **71.72 MB** |
| **Blood `adw.app` (declarative)** | 62.66 MB *(**11.77**)* | **72.14 MB** *(**21.12**)* | **+9.48 MB** | **+9.35 MB** | **72.14 MB** |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | Idle Base RSS *(Dirty)* | 100K Total RSS *(Dirty)* | **Net 100K Delta RSS** | **Net 100K Delta Private Dirty** | 100K Peak (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 162.30 MB *(39.87)* | 191.42 MB *(68.65)* | +29.12 MB | +28.78 MB | 206.25 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 162.51 MB *(40.25)* | 191.55 MB *(69.08)* | +29.04 MB | +28.83 MB | 206.38 MB |
| **Rust `gtk4-rs` (direct)** | 162.71 MB *(39.56)* | 191.80 MB *(69.32)* | +29.09 MB | +29.76 MB | 206.63 MB |
| **Rust `Relm4` (declarative)** | 162.55 MB *(39.36)* | 191.65 MB *(69.11)* | +29.10 MB | +29.75 MB | 206.48 MB |
| **Blood `blood-gtk` (direct)** | **160.86 MB** *(42.36)* | **170.39 MB** *(**51.88**)* | **+9.53 MB** | **+9.52 MB** | **185.21 MB** |
| **Blood `adw.app` (declarative)** | **161.06 MB** *(42.43)* | **170.61 MB** *(**51.93**)* | **+9.55 MB** | **+9.50 MB** | **185.44 MB** |

**Why Blood uses 3.0–3.1× less Net 100K Workload RAM (~19–21 MB less total RSS, ~20 MB less Private Dirty) than C23 and Rust**:
1. **Idle baseline (`rss-base`)**: GTK4, Libadwaita, fonts, and the Vulkan/LLVM stack account for the fixed `~62 MB` (Cairo) / `~161–162 MB` (Vulkan) floor across all six stacks. Blood's `std.mem.trim_heap()` + lazy event buffers (`80 B` `.bss`) keep private heap lean (`11.7–11.8 MB` Cairo Dirty vs `13.2–13.4 MB`; `160.9–161.1 MB` Vulkan RSS vs `162.3–162.7 MB`).
2. **100K virtualized list (`rss-hold`)**: `BloodVListModel` eliminates both GTK's 100,000 `GtkStringObject` GObjects (~10 MB) and the uncompressed 11.89 MiB raw text arena + 400 KB offset table via **transparent headerless LZ4 block compression** (256-row blocks, 8.58× ratio → `1.39 MiB` + 6 KB headers, raw fallback for incompressible blocks, 4-slot `8.77 µs` viewport decode cache, thresholded at `> 2.5 MB` so `vlist-100k` has **0.00 ms penalty**).
3. **Result**: Net 100K workload `Private_Dirty` is **`+9.32–9.35 MB` (Cairo) / `+9.50–9.52 MB` (Vulkan)** — **3.0–3.1× smaller** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` (`+27.8–29.8 MB`).

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 3 Trials)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 3 trials):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.435 µs/iter** | **22.51 µs/iter** | SWAR `blood_gtk_label_set_text` (0 PLT `memcpy`/`memchr`) |
| **Rust `gtk4-rs` (direct)** | 0.488 µs/iter | 26.28 µs/iter | Reused `String` + `Label::set_text` |
| **C23 (direct)** | 0.529 µs/iter | 27.68 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **C23 + `.ui` (`GtkBuilder`)** | 0.540 µs/iter | 28.69 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **0.743 µs/iter** *(2 lazy O(1) skips, 1 mut)* | — | Flat `try_commit_flat` + true O(1) lazy `v.memo` + inline `<=16B` text |
| **Blood `adw.app` (SoA diff, no memo)** | **1.511 µs/iter** *(50 nodes diffed, 1 mut)* | **24.22 µs/iter** *(50 muts)* | Zero-recursion flat `HotNode` stream + `View.reset`/`commit_view` |
| **Rust `Relm4` (`#[tracker::track]`)** | 7.254 µs/iter | 30.94 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Takeaway**:
- **Direct tier**: **Blood `direct` leads both `update-single` (`0.435 µs`) and `update-batch50` (`22.51 µs`)**, ahead of Rust `gtk4-rs` by **11–14%** and C23 / C23 + `.ui` by **18–22%**.
- **Declarative Elm/TEA tier**:
  - **`adw.app` with `v.memo` (`0.743 µs`) is 9.8× faster than Rust `Relm4` (`7.254 µs`)** — **308 ns** above raw `gtk_label_set_text`.
  - **Without `v.memo` (`1.511 µs`, diffing all 50 nodes every frame)**, `adw.app` is **4.8× faster than `Relm4` with `#[tracker::track]`**.
  - **On `update-batch50` (`24.22 µs`)**, declarative `adw.app` is faster than direct `Rust gtk4-rs` (`26.28 µs`), `C23` (`27.68 µs`), `C23 + .ui` (`28.69 µs`), and `Rust Relm4` (`30.94 µs`) — **34 ns/widget** total declarative framework overhead over `blood-direct` (`22.51 µs`).

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), single-threaded, 1 warmup + 5 timed runs × 3 trials (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Blood `blood-gtk` (direct)** | **0.861 ms** | **0.958 ms** | **1.248 ms** | **1.401 ms** |
| **Blood `adw.app` (declarative)** | **0.873 ms** | **0.971 ms** | **1.363 ms** | **1.661 ms** |
| **Rust `gtk4-rs` (direct)** | 2.592 ms | 2.273 ms | 25.520 ms | 24.533 ms |
| **Rust `Relm4` (declarative)** | 2.633 ms | 2.222 ms | 26.389 ms | 26.320 ms |
| **C23 (direct)** | 5.108 ms | 3.173 ms | 29.166 ms | 27.645 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 5.089 ms | 3.160 ms | 29.058 ms | 27.753 ms |

**Takeaway**:
- **Sub-millisecond single-threaded 100K compute (`0.861 / 0.958 ms`)**: **2.3–3.0× faster than Rust `memchr` AVX2** and **3.3–5.9× faster than C23**.
- **1.25–1.66 ms end-to-end live `GtkListView` refresh** (model update + main-context drain, not including display compositor presentation): **15–23× faster** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` using `GtkStringList`.

---

## Summary: Where Each Stack Wins

| Category | Winner | Result |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB`) / **C23 + `.ui`** (`43.4 KB`); **Blood crushes Rust** | Blood **`191.6 KB`** direct / **`295.6 KB`** declarative (**69 KB smaller than direct Rust `gtk4-rs` `364.6 KB`!**) |
| **Fastest Clean & Incremental Builds** | **C23 / C23 + `.ui`** (`0.75–0.87 s` clean, `0.72–0.75 s` incr); **Blood crushes Rust** | Blood **`1.27–1.50 s` clean** (**37–41× faster than Rust**), **`0.78–0.97 s` uncached incr** (**4.8–5.0× faster than Rust**) |
| **Cold Startup — Vulkan (20× Interleaved)** | **Blood** (`direct` & `adw.app`) | **`356.7 ms`** direct / **`358.9 ms`** declarative (#1 & #2 overall; Cairo tied within 1.3 ms across all 6) |
| **Lowest 100K RAM (Cairo & Vulkan)** | **Blood** (`direct` & `adw.app`) | 100K **`71.7 / 170.4 MB`** (**~19–21 MB less**), **Net 100K Delta `+9.3 / +9.5 MB` Dirty** (**3.0–3.1× less net RAM** than C23 & Rust!) |
| **Fastest Direct Widget Updates** | **Blood `direct`** | **`0.435 µs`** single / **`22.51 µs`** batch-50 |
| **Fastest Declarative Widget Updates** | **Blood `adw.app`** | **`0.743 µs`** single memo (**9.8× vs Relm4**), **`1.511 µs`** no-memo (**4.8× vs Relm4**), **`24.22 µs`** batch-50 (**beats `Relm4`, C23, C23+`.ui`, AND direct `gtk4-rs`!**) |
| **Fastest 100K Compute & Live `GtkListView`** | **Blood** (`direct` & `adw.app`) | **`0.86 / 0.96 ms`** compute (**2.3–5.9× faster**), **`1.25–1.66 ms`** live `GtkListView` (**15–23× faster**) |
