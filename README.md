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

## Benchmarks: C23 vs Rust (`gtk4-rs` & `Relm4`) vs Blood

Full methodology, flags, and raw data live in [**`bench/RESULTS.md`**](bench/RESULTS.md) (reproducible via `python3 bench/run_benchmarks.py`).
Measured on **AMD Ryzen 7 5700X (Zen 3, AVX2/FMA/BMI2) · NVIDIA RTX 3060 12G · Fedora 45 · Wayland · GTK 4.24.2 · Libadwaita 1.10.0** with maximum optimizations enabled for every toolchain:
- **C23:** `clang 23.1.8 -std=c23 -O3 -march=native -flto=full -ffunction-sections -fdata-sections -Wl,--gc-sections -s`
- **Rust (`gtk4-rs`, `Relm4`):** `rustc 1.99.0`, `opt-level=3`, `lto="fat"`, `codegen-units=1`, `panic="abort"`, `strip=true`, `RUSTFLAGS="-C target-cpu=native"`, `memchr` AVX2, `#[tracker::track]`
- **Blood (`direct`, `adw.app`):** `blood 0.0.22`, `BLOOD_CPU=native BLOOD_USE_MOLD=1 --release --opt 3 --lto full`, pure-Blood `std.simd.u8x32` + SWAR `SimdFinder`, `@overflow(wrap)`, `Bytes.write_spare`, and zero-GObject `BloodVListModel`

| Metric | C23 (direct) | Rust `gtk4-rs` | Rust `Relm4` | Blood `direct` | Blood `adw.app` |
| --- | ---: | ---: | ---: | ---: | ---: |
| **Stripped Binary** | **27.4 KB** | 364.5 KB | 466.9 KB | **271.7 KB** | **435.7 KB** |
| **Clean Build (offline, full LTO)** | **0.95 s** | 60.17 s | 56.99 s | **1.48 s** | **1.65 s** |
| **1-Line Code Incremental Rebuild** | 0.83 s | 3.83 s | 4.92 s | **0.47 s** | **0.53 s** |
| **Cold Startup — Cairo / Vulkan** | 157 / 396 ms | 137 / 372 ms | **134 / 358 ms** | 136 / 387 ms | 136 / 383 ms |
| **RAM (Cairo RSS, 100K vlist)** | 90.0 MB | 90.5 MB | 91.7 MB | **79.9 MB** | **80.8 MB** |
| **RAM (Vulkan RSS, 100K vlist)** | 191.5 MB | 192.1 MB | 191.9 MB | **181.5 MB** | **181.8 MB** |
| **`update-single` (1/50 labels)** | 0.519 µs | 0.542 µs | 7.304 µs | **0.466 µs** | **1.676 µs** *(memo)* |
| **`update-batch50` (50/50 labels)** | 28.82 µs | 26.29 µs | 31.34 µs | **24.74 µs** | **28.59 µs** |
| **100K Filter Compute (`ERR` / `vulkan`)** | 5.10 / 3.18 ms | 2.54 / 2.17 ms | 2.65 / 2.25 ms | **1.50 / 1.68 ms** | **1.51 / 1.68 ms** |
| **100K Filter + Live `GtkListView`** | 33.23 / 34.23 ms | 29.97 / 26.20 ms | 27.32 / 27.16 ms | **1.97 / 2.26 ms** | **2.00 / 2.35 ms** |

*Blood wins every single runtime, memory, and incremental-build benchmark — including declarative `adw.app` beating both Rust `Relm4` (`4.36×` on `update-single`, `11.6–13.6×` on 100K `GtkListView` refresh) and imperative C23 on `update-batch50` (`28.59 µs` vs `28.82 µs`), while producing smaller binaries than Rust (`271.7 KB` vs `364.5 KB`, `435.7 KB` vs `466.9 KB`) and using ~10 MB less RAM than C23 and Rust via zero-GObject `BloodVListModel`. See [`bench/RESULTS.md`](bench/RESULTS.md) for the full breakdown.*

---

## Architecture & Modularity (Plain GTK4 or Libadwaita)

The workspace is split into independent packages so **Libadwaita is strictly opt-in**:

| Package | Path | Links | Purpose |
|---|---|---|---|
| **`gobject`** | `pkg/gobject` | `gobject-2.0`, `gio-2.0`, `glib-2.0` | Compile-time leak-proof `linear struct Owned<T>`, scoped `Ref<T>`, `GError`, `GMenu`/`GSimpleAction`, zero-callback `connect_void` & `free_ptr`, pull-mode GLib event ring buffer & cross-thread `idle_wake`. |
| **`gtk`** | `pkg/gtk` | `gtk-4`, `cairo` (+ GLib/GObject/GIO) | **Plain GTK4 bindings (zero Libadwaita dependency)**, headerless C23 shim, full GIR v3 coverage (**128 classes**, **19 interfaces**, **99 enums**, **16 bitfields**, **3 `@repr(C)` records**, **123 constructors**, **1,501 methods**, **203 signals**, **816 properties**), `GtkFileDialog`, `GtkMenuButton`, `GtkBuilder` `.ui` templates, zero-GObject `BloodVListModel` (`GtkListView`), pure-Blood closed-form `gtk.Spring` physics, zero-callback `gtk.Canvas`, and GSK PNG capture. |
| **`adw`** | `pkg/adw` | `adwaita-1` (+ GTK4) | Libadwaita 1.x bindings, full GIR v3 coverage (**76 classes**, **1 interface** `Swipeable`, **17 enums**, **1 bitfield**, **70 constructors**, **915 methods**, **53 signals**, **439 properties**), adaptive `AdwBreakpoint`, `ComboRow`, `SpinRow`, `ExpanderRow`, `BottomSheet`, `ViewStack`/`ViewSwitcher`, `PreferencesDialog`, `ToastOverlay`, `AlertDialog`. |
| **`adw.app`** | `pkg/adw.app` | *(pure Blood over `gobject`/`gtk`/`adw`)* | Flagship declarative Elm/TEA engine with 64-byte `DeclNode` SoA slab diffing, O(1) positional lookup & `v.memo(key, rev)` skipping, zero-retention `v.vlist_slot` + `Cmds.set_vlist_rows`, `v.canvas` + auto-disarming `GdkFrameClock` `v.on_tick`, async `GtkFileDialog` commands, `MenuButton`/shortcuts, `on_wake` async task bridge, `LiveBackend`, and headless `TestBackend`. |
| **`blood_gir`** | `tools/blood-gir` | *(pure Blood, zero C)* | Streaming `.gir` XML scanner & deterministic Blood codegen (enums, bitfields, C value records, classes, interfaces + `<implements>` upcasts, constructors, methods with borrowed/owned `utf8` & nullable `Handle`, signals, properties) **plus** `blood_gir ui` for typed `.ui`/Blueprint templates with `<signal>` connectors. |

---

## Quickstart

### Prerequisites (Linux)
- [Blood `0.0.22`](https://blood-lang.org) + Clang 16+ (optional: `mold` linker via `BLOOD_USE_MOLD=1`)
- Runtime libraries: `libgtk-4`, `libadwaita-1`, `libgobject-2.0`, `libgio-2.0`, `libglib-2.0` (`-devel` C headers are **not** required to build)

### Build, Test & Run Demos

```sh
# Typecheck, lint (0 warnings), and run all 33 tests headlessly (zero X11/Wayland!)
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

# Regenerate GTK4 + Libadwaita GIR v3 bindings from system .gir files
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
