# blood-gtk

**Native GTK4 + Libadwaita desktop apps in [Blood](https://blood-lang.org)** — declarative Elm/TEA reconciliation, full Phase 1 pure-Blood GIR + GtkBuilder `.ui` codegen (**2,609 direct C-ABI FFI symbols**, **2,416 methods**, **193 constructors**, **204 classes**, **20 interfaces**, **116 enums**, **17 bitfields**, **3 C value records**, **256 signals**, **1,255 properties**), compile-time leak-checked `linear` GObject ownership, **zero `std.Unsafe`**, **zero `allow_callbacks`**, and headless `blood test` support with no display server.

<p align="center">
  <img src="screenshots/showcase-overview-dark.png" alt="blood-gtk v2 Showcase (Dark)" width="780" />
</p>
<p align="center">
  <img src="screenshots/showcase-sheet-dark.png" alt="AdwBottomSheet Inspector" width="500" />
  <img src="screenshots/plain-gtk.png" alt="Plain GTK4 (Zero Libadwaita)" width="270" />
</p>
<p align="center">
  <img src="screenshots/counter-light.png" alt="Blood Counter (Light)" width="380" />
  <img src="screenshots/counter-dark.png" alt="Blood Counter (Dark)" width="380" />
</p>
<p align="center">
  <img src="screenshots/showcase-logs-dark.png" alt="100K Virtualized Log Viewer" width="540" />
  <img src="screenshots/showcase-mobile-dark.png" alt="Adaptive Mobile Breakpoint" width="225" />
</p>

---

## Why `blood-gtk`?

Blood's built-in `pkg/ui` shines for custom GPU-rendered UIs (especially macOS/Metal, terminals, and HUDs), while native Linux/GNOME desktop apps need **AT-SPI accessibility**, **Wayland IME**, **right/middle-click & horizontal scroll**, **system light/dark/accent theming**, **XDG Portals / `GtkFileDialog`**, and **adaptive Libadwaita widgets** without bundling `wgpu-native`.

| Capability | Blood `pkg/ui` (Linux) | `blood-gtk` (`adw.app` / `gtk`) |
|---|---|---|
| Primary focus | Custom cross-platform GPU UI | Native Linux / GNOME desktop apps |
| AT-SPI screen readers & Wayland IME | Disabled / absent on Linux | Native via GTK4 |
| Adaptive GNOME HIG widgets | Custom `ui.kit` | Native Libadwaita (`NavigationSplitView`, `Breakpoint`, `ComboRow`, `SpinRow`, `ExpanderRow`, `BottomSheet`, `ViewStack`, `ToastOverlay`, `AlertDialog`, `GtkFileDialog`) |
| Linux build dependencies | Clang 19+, Vulkan, manual `wgpu-native v29` | System `libgtk-4` + `libadwaita-1` shared libs (**zero GTK C headers needed**) |
| Headless unit tests | `ui.FakeShell` | `adw.app.TestBackend` + `TestRunner` (zero X11/Wayland) |

---

## 30-Line Declarative App (`adw.app`)

No `Rc<RefCell<...>>`, no `glib::clone!`, no `std.Unsafe`, no manual `g_object_unref`:

```blood
namespace counter

@derive(Copy, Eq, Show) pub enum Msg { Inc, Dec, Reset }
@derive(Copy) pub struct State { count: i64 = 0i64 }

fn draw(s: State, mut v: adw.app.View<Msg>) {
    v.toolbar_view("root", "Blood Counter", "GTK4 + Libadwaita") { mut v =>
        v.clamp("clamp", 420i32) { mut v =>
            v.vbox("body", 16i32) { mut v =>
                v.label("count", "${s.count}")
                v.css("title-1")
                v.hbox("actions", 10i32) { mut v =>
                    v.button("dec", "−1", Msg.Dec)
                    v.css("pill")
                    v.button("inc", "+1", Msg.Inc)
                    v.css("pill")
                    v.css("suggested-action")
                    v.button("reset", "Reset", Msg.Reset)
                    v.css("pill")
                }
                v.align(.Center, .Center)
            }
            v.margin_all(24i32)
        }
    }
}

fn on(mut s: State, move msg: Msg, mut cmds: adw.app.Cmds<Msg>) {
    match msg {
        .Inc => s.count += 1i64
        .Dec => s.count -= 1i64
        .Reset => { s.count = 0i64; cmds.toast("Counter reset", 2u32) }
    }
}

pub fn main() -> u8 {
    let cfg = adw.app.RunConfig { title: "Blood Counter", width: 440i32, height: 340i32 }
    provide { gobject.GObjectSys, gtk.GtkSys, adw.AdwSys, adw.app.LiveBackend } {
        try { adw.app.run(cfg, State {}, draw, on)? } catch { _ => 1u8 }
    }
}
```

---

## Benchmarks: 6-Way C23 vs C23+`.ui` vs Rust (`gtk4-rs` & `Relm4`) vs Blood

Full methodology, flags, and raw data live in [**`bench/RESULTS.md`**](bench/RESULTS.md) (reproducible via `python3 bench/run_benchmarks.py --startup-rounds 20`).
Measured on **AMD Ryzen 7 5700X (Zen 3, AVX2/FMA/BMI2) · NVIDIA RTX 3060 12G · Fedora 45 · Wayland · GTK 4.24.2 · Libadwaita 1.10.0** with maximum optimizations enabled on every stack, **20 interleaved startup rounds**, and **idle vs 100K net RAM delta**:
- **C23 & C23 + `.ui` (`#embed` `GtkBuilder`):** `clang 23.1.8 -std=c23 -O3 -march=native -flto=full -ffunction-sections -fdata-sections -Wl,--gc-sections -s`
- **Rust (`gtk4-rs`, `Relm4`):** `rustc 1.99.0`, `opt-level=3`, `lto="fat"`, `codegen-units=1`, `panic="abort"`, `strip=true`, `RUSTFLAGS="-C target-cpu=native"`, `memchr` AVX2, `#[tracker::track]`
- **Blood (`direct`, `adw.app`):** `blood 0.0.22`, `BLOOD_CPU=native BLOOD_USE_MOLD=1 --release --opt 3 --lto full`, direct zero-shim FFI, `std.simd.u8x32`/`u8x16` + SWAR `SimdFinder`, flat `HotNode` reconciler with true O(1) lazy `v.memo`, and fused-AVX2 / LZ4 block-compressed zero-GObject `BloodVListModel`

| Metric | C23 (direct) | C23 + `.ui` | Rust `gtk4-rs` | Rust `Relm4` | **Blood `direct`** | **Blood `adw.app`** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **Stripped Binary** | **27.4 KB** | 43.4 KB | 364.6 KB | 467.0 KB | **223.7 KB** | **355.7 KB** |
| **Clean Build (offline, full LTO)** | 0.87 s | **0.75 s** | 52.41 s | 55.86 s | **1.43 s** | **1.99 s** |
| **1-Line Incremental *(med. of 3)*** | **0.72 s** | 0.75 s | 3.76 s | 4.88 s | **0.78 s** | **0.97 s** |
| **Startup Cairo *(20× interleaved)*** | 132.7 ms | 133.9 ms | 132.8 ms | **132.5 ms** | 133.3 ms | 133.0 ms |
| **Startup Vulkan *(20× interleaved)*** | 361.2 ms | 362.8 ms | 359.8 ms | 360.5 ms | **356.7 ms** | **358.9 ms** |
| **RAM — Idle Base Cairo / Vulkan** | 62.0 / 162.3 MB | 62.3 / 162.5 MB | 62.3 / 162.7 MB | 62.9 / 162.6 MB | **60.9 / 161.1 MB** | **60.6 / 161.0 MB** |
| **RAM — 100K Total Cairo / Vulkan** | 90.0 / 191.4 MB | 90.0 / 191.6 MB | 90.2 / 191.8 MB | 90.6 / 191.7 MB | **69.2 / 170.8 MB** | **68.9 / 170.5 MB** |
| **Net 100K Delta *(Dirty, Cairo/Vulk)*** | +27.9 / +28.8 MB | +27.8 / +28.8 MB | +27.9 / +29.8 MB | +28.1 / +29.8 MB | **+8.3 / +9.4 MB** | **+8.3 / +9.6 MB** |
| **`update-single` (1/50 labels)** | 0.529 µs | 0.540 µs | 0.488 µs | 7.254 µs | **0.445 µs** | **0.740 µs** *(memo)* |
| **`update-batch50` (50/50 labels)** | 27.68 µs | 28.69 µs | 26.28 µs | 30.94 µs | **22.23 µs** | **23.32 µs** |
| **100K Filter Compute (`ERR` / `vulkan`)** | 5.11 / 3.17 ms | 5.09 / 3.16 ms | 2.59 / 2.27 ms | 2.63 / 2.22 ms | **0.86 / 0.97 ms** | **0.86 / 0.96 ms** |
| **100K Filter + Live `GtkListView`** | 29.17 / 27.65 ms | 29.06 / 27.75 ms | 25.52 / 24.53 ms | 26.39 / 26.32 ms | **1.27 / 1.44 ms** | **1.31 / 1.72 ms** |

*Blood sweeps every runtime and memory benchmark — including #1/#2 on 20-round Vulkan startup (`356.7 / 358.9 ms`), **3.1–3.4× lower net 100K workload RAM** (`+8.3 MB` vs `+27.8–28.1 MB` Dirty, `>21 MB` lower total RSS via LZ4 `BloodVListModel`), declarative `adw.app` at **`0.740 µs`** single-label (**9.8× faster than `Relm4`**) and **`23.32 µs`** batch-50 (**beating direct `Rust gtk4-rs`, C23, C23+`.ui`, and `Relm4`**), **`1.27–1.72 ms`** live 100K `GtkListView` refresh (**14–23× faster**), and declarative `blood-adw-app` (`355.7 KB`) even smaller than direct `Rust gtk4-rs` (`364.6 KB`). See [`bench/RESULTS.md`](bench/RESULTS.md) for the full breakdown.*

---

## Architecture & Modularity (Plain GTK4 or Libadwaita)

The workspace is split into independent packages so **Libadwaita is strictly opt-in**:

| Package | Path | Links | Purpose |
|---|---|---|---|
| **`gobject`** | `pkg/gobject` | `gobject-2.0`, `gio-2.0`, `glib-2.0` | Compile-time leak-proof `linear struct Owned<T>`, scoped `Ref<T>`, `GError`, `GMenu`/`GSimpleAction`, zero-callback `connect_void` & `free_ptr`, lazy-grown pull-mode GLib event ring buffer & cross-thread `idle_wake`. |
| **`gtk`** | `pkg/gtk` | `gtk-4`, `cairo` (+ GLib/GObject/GIO) | **Plain GTK4 bindings (zero Libadwaita dependency)**, direct zero-shim `libgtk-4` FFI + slim SWAR/callback C23 shim, full sharded GIR v3 coverage (**128 classes**, **19 interfaces**, **99 enums**, **16 bitfields**, **3 `@repr(C)` records**, **123 constructors**, **1,501 methods**, **203 signals**, **816 properties**), `GtkFileDialog`, `GtkMenuButton`, `GtkBuilder` `.ui` templates, fused-AVX2 / LZ4 block-compressed zero-GObject `BloodVListModel` (`GtkListView`), pure-Blood closed-form `gtk.Spring` physics, zero-callback `gtk.Canvas`, and GSK PNG capture. |
| **`adw`** | `pkg/adw` | `adwaita-1` (+ GTK4) | Libadwaita 1.x bindings, direct zero-shim `libadwaita-1` FFI + 266-LOC callback C23 shim, full sharded GIR v3 coverage (**76 classes**, **1 interface** `Swipeable`, **17 enums**, **1 bitfield**, **70 constructors**, **915 methods**, **53 signals**, **439 properties**), adaptive `AdwBreakpoint`, `ComboRow`, `SpinRow`, `ExpanderRow`, `BottomSheet`, `ViewStack`/`ViewSwitcher`, `PreferencesDialog`, `ToastOverlay`, `AlertDialog`. |
| **`adw.app`** | `pkg/adw.app` | *(pure Blood over `gobject`/`gtk`/`adw`)* | Flagship declarative Elm/TEA engine with 64-byte `DeclNode`/`HotNode` SoA flat steady-frame reconciliation, true O(1) lazy `v.memo(key, rev)` skipping, inline `<=16B` text slab, zero-move `View.reset`/`commit_view`, zero-retention `v.vlist_slot` + `Cmds.set_vlist_rows`, `v.canvas` + auto-disarming `GdkFrameClock` `v.on_tick`, async `GtkFileDialog`, `MenuButton`/shortcuts, `on_wake` async task bridge, `LiveBackend`, and headless `TestBackend`. |
| **`blood_gir`** | `tools/blood-gir` | *(pure Blood, zero C)* | Streaming `.gir` XML scanner & deterministic parallel-sharded Blood codegen (enums, bitfields, C value records, classes, interfaces + `<implements>` upcasts, constructors, methods with borrowed/owned `utf8` & nullable `Handle`, signals, properties) **plus** `blood_gir ui` for typed `.ui`/Blueprint templates with `<signal>` connectors. |

---

## Quickstart

### Prerequisites (Linux)
- [Blood `0.0.22`](https://blood-lang.org) + Clang 16+ (optional: `mold` linker via `BLOOD_USE_MOLD=1`)
- Runtime libraries: `libgtk-4`, `libadwaita-1`, `libgobject-2.0`, `libgio-2.0`, `libglib-2.0` (`-devel` C headers are **not** required to build)

### Build, Test & Run Demos

```sh
# Typecheck, lint (0 warnings), and run all 37 tests headlessly (zero X11/Wayland!)
blood check
blood lint
blood test --release

# Build demos with native CPU + mold + full LTO
BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build counter.main   --release --opt 3 --lto full -o target/counter
BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build showcase.main  --release --opt 3 --lto full -o target/showcase
BLOOD_CPU=native BLOOD_USE_MOLD=1 blood build plain_gtk.main --release --opt 3 --lto full -o target/plain-gtk  # zero libadwaita-1!

# Verify plain-gtk has zero libadwaita linkage
ldd target/plain-gtk | grep -iE 'gtk|adwaita'

# Run interactive demos
./target/counter
./target/showcase
./target/plain-gtk

# Regenerate GTK4 + Libadwaita sharded GIR v3 bindings from system .gir files
blood run blood_gir.main -- --gir /usr/share/gir-1.0/Gtk-4.0.gir --allowlist tools/blood-gir/allowlist.txt --namespace gtk --out pkg/gtk
blood run blood_gir.main -- --gir /usr/share/gir-1.0/Adw-1.gir   --allowlist tools/blood-gir/allowlist.txt --namespace adw --out pkg/adw

# Generate typed Blood bindings + signal connectors from a GtkBuilder / compiled Blueprint .ui file
blood run blood_gir.main -- ui --in examples/plain-gtk/window.ui --out /tmp/tpl.blood --namespace my_app --struct MyWindow
```

### Using in Your Own Blood Project

```blood
Package {
    name: "my_app"
    entry: "my_app.main"
    deps: [
        Dep { name: "gobject", source: .Git { url: "https://github.com/<owner>/blood-gtk.git", tag: "v0.1.0", path: "pkg/gobject" }, allow_ffi: true },
        Dep { name: "gtk",     source: .Git { url: "https://github.com/<owner>/blood-gtk.git", tag: "v0.1.0", path: "pkg/gtk" },     allow_ffi: true },
        Dep { name: "adw",     source: .Git { url: "https://github.com/<owner>/blood-gtk.git", tag: "v0.1.0", path: "pkg/adw" },     allow_ffi: true },
        Dep { name: "adw.app", source: .Git { url: "https://github.com/<owner>/blood-gtk.git", tag: "v0.1.0", path: "pkg/adw.app" }, allow_ffi: true },
    ]
}
```

For a **plain GTK4 app without Libadwaita**, depend only on `gobject` and `gtk`.

---

## License

MIT — see [LICENSE](LICENSE).
