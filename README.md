# blood-gtk

**Native GTK4 + Libadwaita desktop apps in [Blood](https://blood-lang.org)** — declarative Elm/TEA reconciliation, pure-Blood GIR + GtkBuilder `.ui` codegen (404 direct GIR methods, 48 classes, 20 enums), compile-time leak-checked `linear` GObject ownership, **zero `std.Unsafe`**, **zero `allow_callbacks`**, and headless `blood test` support with no display server.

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
Measured on **AMD Ryzen 7 5700X (AVX2/FMA) · NVIDIA RTX 3060 12G · Fedora 45 · Wayland · GTK 4.24.2 · Libadwaita 1.10.0** with maximum optimizations enabled for every toolchain:
- **C23:** `clang -std=c23 -O3 -march=native -flto=full -ffunction-sections -fdata-sections -Wl,--gc-sections -s`
- **Rust (`gtk4-rs`, `Relm4`):** `rustc 1.99.0`, `opt-level=3`, `lto="fat"`, `codegen-units=1`, `panic="abort"`, `strip=true`, `RUSTFLAGS="-C target-cpu=native"`, `memchr` AVX2, `#[tracker::track]`
- **Blood (`direct`, `adw.app`):** `blood 0.0.22`, `--release --opt 3 --lto full`

| Metric | C23 (direct) | Rust `gtk4-rs` | Rust `Relm4` | Blood `direct` | Blood `adw.app` |
| --- | ---: | ---: | ---: | ---: | ---: |
| **Stripped Binary** | **27.4 KB** | 364.5 KB | 466.9 KB | 591.7 KB | 762.5 KB |
| **Clean Build (offline, full LTO)** | 2.99 s | 147.41 s | 81.21 s | **1.67 s** | 2.52 s |
| **1-Line Code Incremental Rebuild** | **0.88 s** | 4.04 s | 5.57 s | 0.89 s | 0.90 s |
| **Cold Startup — Cairo / Vulkan** | 139 / 371 ms | 149 / 370 ms | 134 / 383 ms | 135 / 385 ms | **133 / 368 ms** |
| **RAM (Cairo RSS, 100K vlist)** | 89.8 MB | 90.1 MB | 90.3 MB | 90.6 MB | **88.8 MB** |
| **RAM (Vulkan RSS, 100K vlist)** | 191.2 MB | 193.3 MB | 204.7 MB | 194.2 MB | **190.8 MB** |
| **`update-single` (1/50 labels)** | 0.637 µs | 0.508 µs | 7.796 µs | **0.466 µs** | **2.705 µs** *(memo)* |
| **`update-batch50` (50/50 labels)** | 27.54 µs | 25.90 µs | 31.78 µs | **24.28 µs** | 34.78 µs |
| **100K Filter Compute (`vulkan`)** | 3.83 ms | **2.17 ms** | 2.25 ms | 5.13 ms | 5.10 ms |
| **100K Filter + `GtkListView`** | 32.90 ms | **25.09 ms** | 27.47 ms | 30.75 ms | 29.54 ms |

*`adw.app` keeps virtual list payloads out of persistent `Decl.text_pool` (and offers zero-retention `v.vlist_slot` + `Cmds.set_vlist_rows`), achieving dead-heat RAM parity with hand-written C23 on both Cairo (**88.8 MB**) and Vulkan (**190.8 MB**); see [`bench/RESULTS.md`](bench/RESULTS.md) for full breakdown.*

---

## Architecture & Modularity (Plain GTK4 or Libadwaita)

The workspace is split into independent packages so **Libadwaita is strictly opt-in**:

| Package | Path | Links | Purpose |
|---|---|---|---|
| **`gobject`** | `pkg/gobject` | `gobject-2.0`, `gio-2.0`, `glib-2.0` | Compile-time leak-proof `linear struct Owned<T>`, scoped `Ref<T>`, `GError`, `GMenu`/`GSimpleAction`, pull-mode GLib event ring buffer & cross-thread `idle_wake`. |
| **`gtk`** | `pkg/gtk` | `gtk-4`, `cairo` (+ GLib/GObject/GIO) | **Plain GTK4 bindings (zero Libadwaita dependency)**, headerless C23 shim, 230 direct GIR methods + 12 enums + 23 class hierarchies, `GtkFileDialog`, `GtkMenuButton`, `GtkBuilder` `.ui` templates, virtualized `GtkListView`, pure-Blood closed-form `gtk.Spring` physics, zero-callback `gtk.Canvas` (`GtkDrawingArea` + flat `@repr(C) CanvasCmd`), and GSK PNG capture. |
| **`adw`** | `pkg/adw` | `adwaita-1` (+ GTK4) | Libadwaita 1.x bindings, 174 direct GIR methods + 8 enums + 25 class hierarchies, adaptive `AdwBreakpoint`, `ComboRow`, `SpinRow`, `ExpanderRow`, `BottomSheet`, `ViewStack`/`ViewSwitcher`, `PreferencesDialog`, `ToastOverlay`, `AlertDialog`. |
| **`adw.app`** | `pkg/adw.app` | *(pure Blood over `gobject`/`gtk`/`adw`)* | Flagship declarative Elm/TEA engine with SoA slab diffing, O(1) `v.memo(key, rev)` skipping, zero-retention `v.vlist_slot` + `Cmds.set_vlist_rows`, `v.canvas` + auto-disarming `GdkFrameClock` `v.on_tick`, async `GtkFileDialog` commands, `MenuButton`/shortcuts, `on_wake` async task bridge, `LiveBackend`, and headless `TestBackend`. |
| **`blood_gir`** | `tools/blood-gir` | *(pure Blood, zero C)* | Streaming `.gir` XML scanner & deterministic Blood codegen (enums, hierarchy upcasts, direct C-symbol methods) **plus** `blood_gir ui` for typed `.ui`/Blueprint templates. |

---

## Quickstart

### Prerequisites (Linux)
- [Blood `0.0.22`](https://blood-lang.org) + Clang 16+
- Runtime libraries: `libgtk-4`, `libadwaita-1`, `libgobject-2.0`, `libgio-2.0`, `libglib-2.0` (`-devel` C headers are **not** required to build)

### Build, Test & Run Demos

```sh
# Typecheck, lint (0 warnings), and run all 30 tests headlessly (zero X11/Wayland!)
blood check
blood lint
blood test --release

# Build demos
blood build counter.main --release -o target/counter
blood build showcase.main --release -o target/showcase
blood build plain_gtk.main --release -o target/plain-gtk   # zero libadwaita-1!

# Verify plain-gtk has zero libadwaita linkage
ldd target/plain-gtk | grep -iE 'gtk|adwaita'

# Run interactive demos
./target/counter
./target/showcase
./target/plain-gtk

# Generate typed Blood bindings from a GtkBuilder / compiled Blueprint .ui file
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
