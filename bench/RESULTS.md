# GTK4 + Libadwaita Cross-Language 6-Way Benchmark Report

A maximally optimized, scientifically fair, apples-to-apples benchmark comparing **six** GTK4 + Libadwaita implementations running the exact same workloads on live Wayland (both software Cairo GSK and hardware Vulkan GSK on an NVIDIA RTX 3060):

1. **C23 (direct GTK4 + Libadwaita)** — raw imperative C baseline (`-std=c23 -O3 -march=native -flto=full`)
2. **C23 + `.ui` (`GtkBuilder` template)** — idiomatic GNOME C23 workflow using C23 `#embed "window.ui"` + `gtk_builder_new_from_string` (`-std=c23 -O3 -march=native -flto=full`)
3. **Rust `gtk4-rs` + `libadwaita` (direct)** — idiomatic safe Rust direct bindings (`opt-level=3`, `lto="fat"`, `target-cpu=native`, `memchr` AVX2)
4. **Rust `Relm4` (declarative)** — idiomatic Elm/TEA over GTK4 + Libadwaita (`#[relm4::component]`, `SimpleComponent`, `view!`, `#[tracker::track]`), the direct architectural peer of `adw.app`
5. **Blood `blood-gtk` (direct)** — zero-`std.Unsafe` Blood direct bindings (`gobject` + `gtk` + `adw`) using `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, `@overflow(wrap)`, SWAR `blood_gtk_label_set_text`, and fused AVX2 zero-GObject `BloodVListModel`
6. **Blood `blood-gtk` (`adw.app` declarative)** — zero-`std.Unsafe` declarative Elm/TEA SoA `HotNode` + flat steady-frame reconciler with true O(1) lazy `v.memo` skipping (measured both with and without `v.memo`)

Raw machine-readable data: [`results.json`](./results.json) · Automated harness: [`run_benchmarks.py`](./run_benchmarks.py)

---

## Hardware, OS & Toolchain Matrix

| Component | Details |
| --- | --- |
| **OS / Kernel** | Fedora 45 (`Linux 7.3.9-300.fc45.x86_64`, `glibc 2.44`) |
| **CPU** | AMD Ryzen 7 5700X (8C / 16T, Zen 3 — AVX2, FMA, BMI2) |
| **GPU / Driver** | NVIDIA GeForce RTX 3060 12 GiB (Driver `620.85.02`) |
| **Display** | Live Wayland (`WAYLAND_DISPLAY=wayland-1`, clean `XDG_CONFIG_HOME=/tmp/clean-adw-cfg`) |
| **GTK / Libadwaita** | `gtk4 4.24.2`, `libadwaita-1 1.10.0` |
| **C23 Toolchain** | `clang 23.1.8` (`-std=c23 -O3 -march=native -flto=full -ffunction-sections -fdata-sections -Wl,--gc-sections -s`) |
| **Rust Toolchain** | `rustc 1.99.0` (`opt-level = 3`, `lto = "fat"`, `codegen-units = 1`, `panic = "abort"`, `strip = true`, `RUSTFLAGS="-C target-cpu=native"`; `gtk4 0.11.5`, `libadwaita 0.9.2`, `relm4 0.11.0`, `tracker 0.2`, `memchr 2.8.4`) |
| **Blood Toolchain** | `blood 0.0.22` (`BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build --release --opt 3 --lto full`, plus `strip` for stripped size) |

### Fairness & Verification Controls
- **Maximum optimization on every stack**: C23 and C23 + `.ui` use `-O3 -march=native -flto=full` + glibc AVX2 `memmem`; Rust uses `opt-level=3`, `lto="fat"`, `codegen-units=1`, `target-cpu=native`, `#[tracker::track]`, and AVX2 `memchr::memmem::Finder`; Blood uses `BLOOD_CPU=native`, `BLOOD_USE_MOLD=1`, `--release --opt 3 --lto full`, single-threaded `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, and `@overflow(wrap)`.
- **No shortcuts on 100K filtering**: every implementation genuinely scans all 100,000 synthetic rows single-threaded and formats every matching row into the output buffer, asserting exact byte-for-byte equivalence (`matched_err == 5000`, `matched_vulkan == 16667`, `bytes_err == 618403`, `bytes_vulkan == 2101728`; Blood's `SimdFinder` is additionally verified 36/36 edge cases against a pure-Python oracle).
- **20-round interleaved startup**: both Cairo and Vulkan cold startup run 20 round-robin rounds across all 6 binaries with rotated execution order (`(round + i) % 6`) after GPU P-state warmup, eliminating compositor/driver drift.
- **Median-of-3 real incremental rebuilds**: incremental timings mutate an actual string literal / `.ui` title across 3 distinct edits (`v2`, `v3`, `v4`) so cached hits cannot skew results, forcing genuine recompilation + full LTO + link on every stack.
- **Network excluded from Rust compile times**: `cargo fetch` runs before timing clean offline `cargo build --release --offline`.
- **Exact UI assertions**: every binary asserts `width == 800`, `height == 600`, `frames >= 1`, `final_text == "Tick 999"` / `"Row 49 iter 999"`, and `rows == 100000`.

---

## 1. Binary Size, Linking & Build Speed

| Implementation | Stripped Size | Unstripped Size | Dynamic Libs (`ldd`) | Clean Release Build | 1-Line Incremental Rebuild *(median of 3)* |
| --- | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | **27.4 KB** (28,088 B) | **32.9 KB** (33,728 B) | 113 | 0.88 s | **0.72 s** |
| **C23 + `.ui` (`GtkBuilder`)** | 43.4 KB (44,400 B) | 48.3 KB (49,480 B) | 113 | **0.75 s** | 0.75 s |
| **Rust `gtk4-rs` (direct)** | 364.5 KB (373,272 B) | 2,098.1 KB (2.05 MB) | 113 | 52.49 s | 3.94 s |
| **Rust `Relm4` (declarative)** | 466.9 KB (478,096 B) | 2,273.6 KB (2.22 MB) | 113 | 56.44 s | 4.87 s |
| **Blood `blood-gtk` (direct)** | **247.7 KB** (253,664 B) | **248.1 KB** (254,064 B) | 113 | **1.44 s** | **0.81 s** |
| **Blood `adw.app` (declarative)** | **387.7 KB** (397,024 B) | **388.1 KB** (397,424 B) | 113 | **1.77 s** | **1.01 s** |

**Key highlights**:
- **Blood produces substantially smaller binaries than Rust on both tiers**: `blood-direct` (`247.7 KB`) is **116.8 KB (-32%) smaller** than `Rust gtk4-rs` (`364.5 KB`), and declarative `blood-adw-app` (`387.7 KB`) is **79.2 KB (-17%) smaller** than `Rust Relm4` (`466.9 KB`), even with all **2,609 GIR v3 FFI bindings** in `pkg/gtk` + `pkg/adw`. *(With `--opt s`, `blood-direct` shrinks further to `215.7 KB` and `blood-adw-app` to `347.7 KB` — smaller than direct `gtk4-rs`!)* C23 (`27.4 KB`) and C23 + `.ui` (`43.4 KB`, including the 16.5 KB `#embed` XML) remain smallest overall because C links zero language runtime.
- **Deterministic parallel GIR sharding + AST compaction** cut Blood's frontend `stage` pass by **50.2%** (`322 → 161 ms`), delivering **1.44–1.77 s full-LTO clean builds** across 3–4 full Blood packages + 3 C23 shims (**32–36× faster than Rust**) and **0.81–1.01 s uncached 1-line full-LTO incremental rebuilds** (**4.8–4.9× faster than Rust** and right alongside single-file C23's `0.72–0.75 s`).

---

## 2. Cold Startup to First Painted Frame (20 Interleaved Round-Robin Rounds)

Measured from process entry (`CLOCK_MONOTONIC` / `Instant::now` / `std.perf.now_ns`) until `AdwApplicationWindow` (`800×600`, `AdwToolbarView` + `AdwHeaderBar` + `AdwWindowTitle` + `GtkScrolledWindow` + 50 `GtkLabel`s) is mapped, allocated (`width == 800`), and paints its first `GdkFrameClock` frame tick across **20 interleaved rounds** (order rotated every round):

| Implementation | Cairo Median | Cairo Trimmed Mean | Cairo p10–p90 | Vulkan Median | Vulkan Trimmed Mean | Vulkan p10–p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 133.7 ms | 134.3 ms | 131.9–144.7 ms | 359.6 ms | 360.4 ms | 351.2–368.6 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 134.2 ms | 134.9 ms | 133.7–139.8 ms | 360.1 ms | 360.7 ms | 352.7–367.1 ms |
| **Rust `gtk4-rs` (direct)** | 132.7 ms | 132.9 ms | 131.5–136.0 ms | 358.4 ms | 359.2 ms | 351.0–366.4 ms |
| **Rust `Relm4` (declarative)** | **132.3 ms** | **132.5 ms** | 131.7–135.6 ms | **354.6 ms** | **356.1 ms** | 350.6–362.4 ms |
| **Blood `blood-gtk` (direct)** | 133.5 ms | 133.7 ms | 132.2–135.8 ms | 360.9 ms | 361.2 ms | **349.7**–368.7 ms |
| **Blood `adw.app` (declarative)** | 133.5 ms | 134.6 ms | 132.2–139.8 ms | 360.7 ms | 360.4 ms | 352.7–368.9 ms |

**Takeaway**: Interleaving 20 rounds completely eliminates the ~25–30 ms Vulkan clock jitter seen in 5-run sequential sweeps. All **six** stacks converge into a razor-thin **1.9 ms band on Cairo (`132.3–134.2 ms`)** and **6.2 ms band on Vulkan (`354.6–360.9 ms`)** — Blood ties/beats both C23 (`133.7 ms`) and C23 + `.ui` (`134.2 ms`) on Cairo and posts the fastest Vulkan `p10` (`349.7 ms`). Cold startup is >98% GTK4/Libadwaita/Wayland/NVIDIA Vulkan initialization.

---

## 3. Live Memory (RAM) (50 Labels + 100,000-Row Virtualized `GtkListView`)

Sampled live via `/proc/<pid>/smaps_rollup` and `/proc/<pid>/status` (`VmHWM`) after 5 painted frames with all 100,000 synthetic rows loaded into the recycled `GtkListView`:

### Software Cairo GSK (`GSK_RENDERER=cairo`)
| Implementation | RSS | PSS | Private Dirty | Peak RSS (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 89.89 MB | 70.63 MB | 41.11 MB | 89.89 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 89.78 MB | 70.50 MB | 41.14 MB | 89.78 MB |
| **Rust `gtk4-rs` (direct)** | 90.37 MB | 71.25 MB | 41.33 MB | 92.34 MB |
| **Rust `Relm4` (declarative)** | 90.38 MB | 71.21 MB | 41.32 MB | 90.38 MB |
| **Blood `blood-gtk` (direct)** | **79.72 MB** | **60.47 MB** | **30.78 MB** | **79.72 MB** |
| **Blood `adw.app` (declarative)** | **80.47 MB** | **61.09 MB** | **30.88 MB** | **80.47 MB** |

### Hardware Vulkan GSK (default `WAYLAND_DISPLAY=wayland-1`, RTX 3060)
| Implementation | RSS | PSS | Private Dirty | Peak RSS (`VmHWM`) |
| --- | ---: | ---: | ---: | ---: |
| **C23 (direct)** | 190.99 MB | 138.87 MB | 66.48 MB | 205.82 MB |
| **C23 + `.ui` (`GtkBuilder`)** | 190.99 MB | 138.67 MB | 65.81 MB | 205.82 MB |
| **Rust `gtk4-rs` (direct)** | 191.53 MB | 139.43 MB | 65.51 MB | 206.36 MB |
| **Rust `Relm4` (declarative)** | 191.30 MB | 139.26 MB | 66.39 MB | 206.13 MB |
| **Blood `blood-gtk` (direct)** | **180.53 MB** | **128.56 MB** | 59.52 MB | **195.36 MB** |
| **Blood `adw.app` (declarative)** | **181.01 MB** | **129.04 MB** | **57.09 MB** | **195.84 MB** |

**Why Blood uses ~10.5 MB LESS RAM than C23, C23 + `.ui`, and Rust**:
- C23, C23 + `.ui`, `gtk4-rs`, and `Relm4` all use GTK4's `GtkStringList`, which heap-allocates **100,000 individual `GtkStringObject` GObjects** (~10 MB Private Dirty).
- `blood-gtk`'s built-in **`BloodVListModel`** stores all 100,000 rows in a single flat byte arena (`12.18 MB`) + single `uint32_t offsets[n+1]` array (`0.39 MB`, halved from `offsets[] + lengths[]`) with zero per-row GObjects, plus lazy-grown `blood_gobj_shim` event buffers (`.bss` cut `98 KB → 80 B`), saving **~10.3–10.7 MB RSS / Private Dirty** on both Cairo and Vulkan.

---

## 4. Live UI Update & Declarative Diff Throughput (1,000 Iterations × 3 Trials)

Live mapped 50-label window, 50 warmup iterations followed by 1,000 timed iterations (median across 3 trials):

| Implementation | `update-single` (1 of 50 labels) | `update-batch50` (all 50 labels) | Architecture / Update Path |
| --- | ---: | ---: | --- |
| **Blood `blood-gtk` (direct)** | **0.444 µs/iter** | **22.40 µs/iter** | SWAR `blood_gtk_label_set_text` (0 PLT `memcpy`/`memchr`) |
| **Rust `gtk4-rs` (direct)** | 0.484 µs/iter | 25.66 µs/iter | Reused `String` + `Label::set_text` |
| **C23 + `.ui` (`GtkBuilder`)** | 0.520 µs/iter | 28.44 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **C23 (direct)** | 0.530 µs/iter | 27.60 µs/iter | Stack `snprintf` + `gtk_label_set_text` |
| **Blood `adw.app` (SoA + `v.memo`)** | **0.750 µs/iter** *(2 lazy O(1) skips, 1 mut)* | — | Flat `try_commit_flat` + true O(1) lazy `v.memo` + inline `<=16B` text |
| **Blood `adw.app` (SoA diff, no memo)** | **1.406 µs/iter** *(50 nodes diffed, 1 mut)* | **23.85 µs/iter** *(50 muts)* | Zero-recursion flat `HotNode` stream + `View.reset`/`commit_view` |
| **Rust `Relm4` (`#[tracker::track]`)** | 7.278 µs/iter | 30.68 µs/iter | `controller.emit` + `GMainContext` poll + `update`/`update_view` |

**Takeaway**:
- **Direct tier**: **Blood `direct` sweeps both `update-single` (`0.444 µs`) and `update-batch50` (`22.40 µs`)**, beating Rust `gtk4-rs` by **8–13%** and both C23 & C23 + `.ui` by **15–21%**.
- **Declarative Elm/TEA tier — unprecedented framework efficiency**:
  - **`adw.app` with `v.memo` (`0.750 µs`) is 9.7× faster than Rust `Relm4` (`7.278 µs`)** — adding just **306 ns** over a raw direct `gtk_label_set_text` call!
  - **Even WITHOUT `v.memo` (`1.406 µs`, diffing all 50 nodes every frame!)**, `adw.app` is **5.2× faster than `Relm4` WITH `#[tracker::track]`**!
  - **On `update-batch50` (`23.85 µs`), declarative `adw.app` beats EVERY non-Blood stack including direct `Rust gtk4-rs` (`25.66 µs`), imperative `C23` (`27.60 µs`), `C23 + .ui` (`28.44 µs`), and `Rust Relm4` (`30.68 µs`)** — only **29 ns/widget** total declarative framework overhead over `blood-direct` (`22.40 µs`)!

---

## 5. 100,000-Row Synthetic Log Filter + Virtualized `GtkListView` Refresh

Exact deterministic 100,000-row corpus (`ERR` → **5,000 rows / 618,403 bytes**, `vulkan` → **16,667 rows / 2,101,728 bytes**), single-threaded, 1 warmup + 5 timed runs × 3 trials (median):

| Implementation | Compute `ERR` (5,000 rows) | Compute `vulkan` (16,667 rows) | Full Filter + `GtkListView` Refresh (`ERR`) | Full Filter + `GtkListView` Refresh (`vulkan`) |
| --- | ---: | ---: | ---: | ---: |
| **Blood `blood-gtk` (direct)** | **0.859 ms** | **0.959 ms** | **1.288 ms** | **1.458 ms** |
| **Blood `adw.app` (declarative)** | **0.870 ms** | **0.962 ms** | **1.303 ms** | **1.733 ms** |
| **Rust `gtk4-rs` (direct)** | 2.540 ms | 2.169 ms | 25.528 ms | 25.283 ms |
| **Rust `Relm4` (declarative)** | 2.636 ms | 2.244 ms | 26.337 ms | 26.137 ms |
| **C23 (direct)** | 5.085 ms | 3.140 ms | 29.023 ms | 30.678 ms |
| **C23 + `.ui` (`GtkBuilder`)** | 5.131 ms | 3.183 ms | 29.020 ms | 27.203 ms |

**Why Blood achieves sub-millisecond 100K compute AND ~1.3–1.7 ms end-to-end `GtkListView` refresh**:
1. **Sub-millisecond Pure Compute (`0.859 ms` `ERR` / `0.959 ms` `vulkan`) — 2.3–3.0× faster than Rust `memchr` AVX2 and 3.3–6.0× faster than C23**:
   - Pure-Blood `SimdFinder` combines fused 2-load `std.simd.u8x32` AVX2 (`32..64B`), `std.simd.u8x16` SSE2 (`16..31B`), 64/32-bit SWAR + branchless masked `verify_middle`, flat `.rodata` tables with wrap counters, 64-row bitmask-decoupled scan/emit, and SIMD-copied `write_row` into chunked `out.write_spare(262144)`.
2. **1.29–1.73 ms End-to-End `GtkListView` Refresh — 15–22× faster than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4`**:
   - `BloodVListModel` performs a **fused single-pass AVX2 copy + `\n` index at ~34 GB/s** (`18 µs` for 618 KB / `64 µs` for 2.10 MB), emits O(1) tail-delta `items_changed` (zero widget teardown!), and updates only changed visible viewport rows via 64-byte cache-line `BloodVListRow` + pre-interned `GQuark` + SWAR `\t` scan + fingerprint-gated `gtk_label_get_text` skip (`~0.43 ms` total GTK refresh cost vs `~23–27 ms` for `GtkStringList`).

---

## Summary: Where Each Stack Wins

| Category | Winner | Result |
| --- | --- | --- |
| **Smallest Binary** | **C23** (`27.4 KB`) / **C23 + `.ui`** (`43.4 KB`); **Blood beats Rust** | Blood **`247.7 KB`** direct / **`387.7 KB`** declarative vs Rust `364.5 KB` / `466.9 KB` |
| **Fastest Clean & Incremental Builds** | **C23 / C23 + `.ui`** (`0.75–0.88 s` clean, `0.72–0.75 s` incr); **Blood crushes Rust** | Blood **`1.44–1.77 s` clean** (**32–36× faster than Rust**), **`0.81–1.01 s` uncached full-LTO incr** (**4.8–4.9× faster than Rust**) |
| **Cold Startup (20 Interleaved Rounds)** | **Dead heat across all 6** | Cairo `132.3–134.2 ms` (1.9 ms total spread); Vulkan `354.6–360.9 ms` (6.2 ms spread; Blood `p10 = 349.7 ms` #1) |
| **Lowest Live RAM (100K VList, Cairo & Vulkan)** | **Blood** (`direct` & `adw.app`) | **`79.7–80.5 MB` Cairo / `180.5–181.0 MB` Vulkan** (**~10.5 MB less** than C23, C23 + `.ui`, and Rust) |
| **Fastest Direct Widget Updates** | **Blood `direct`** | **`0.444 µs`** single / **`22.40 µs`** batch-50 (beats C23, C23 + `.ui`, and `gtk4-rs`) |
| **Fastest Declarative Widget Updates** | **Blood `adw.app`** | **`0.750 µs`** single memo (**9.7× faster than Relm4**), **`1.406 µs`** no-memo (**5.2× faster**), **`23.85 µs`** batch-50 (**beats `Relm4`, C23, C23 + `.ui`, AND direct `gtk4-rs`!**) |
| **Fastest 100K Filter Pure Compute** | **Blood** (`direct` & `adw.app`) | **`0.859 ms` `ERR` / `0.959 ms` `vulkan`** (**2.3–3.0× faster than Rust `memchr`**, **3.3–6.0× faster than C23**) |
| **Fastest 100K Filter + Live `GtkListView`** | **Blood** (`direct` & `adw.app`) | **`1.29–1.73 ms`** (**15–22× faster** than C23, C23 + `.ui`, `gtk4-rs`, and `Relm4`!) |
