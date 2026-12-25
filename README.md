# blood-gtk

**Native GTK4 + Libadwaita desktop apps in [Blood](https://blood-lang.org)** — declarative Elm/TEA reconciliation, pure-Blood GIR codegen, compile-time leak-checked `linear` GObject ownership, **zero `std.Unsafe`**, **zero `allow_callbacks`**, and headless `blood test` support with no display server.

<p align="center">
  <img src="screenshots/showcase-overview-dark.png" alt="blood-gtk Showcase (Dark)" width="780" />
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

Blood's built-in `pkg/ui` shines for custom GPU-rendered UIs (especially macOS/Metal, terminals, and HUDs), while native Linux/GNOME desktop apps need **AT-SPI accessibility**, **Wayland IME**, **right/middle-click & horizontal scroll**, **system light/dark/accent theming**, **XDG Portals**, and **adaptive Libadwaita widgets** without bundling `wgpu-native`.

| Capability | Blood `pkg/ui` (Linux) | `blood-gtk` (`adw.app` / `gtk`) |
|---|---|---|
| Primary focus | Custom cross-platform GPU UI | Native Linux / GNOME desktop apps |
| AT-SPI screen readers & Wayland IME | Disabled / absent on Linux | Native via GTK4 |
| Adaptive GNOME HIG widgets | Custom `ui.kit` | Native Libadwaita (`NavigationSplitView`, `Breakpoint`, `PreferencesGroup`, `ToastOverlay`, `AlertDialog`) |
| Linux build dependencies | Clang 19+, Vulkan, manual `wgpu-native v29` | System `libgtk-4` + `libadwaita-1` shared libs (**zero GTK C headers needed**) |
| GPU / RAM baseline | `wgpu-native` default reserves 192 MiB | **~54 MiB** pre-driver / **63 MiB** (`GSK_RENDERER=cairo`); shares GTK4's system GSK renderer |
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

## Architecture & Modularity (Plain GTK4 or Libadwaita)

The workspace is split into independent packages so **Libadwaita is strictly opt-in**:

| Package | Path | Links | Purpose |
|---|---|---|---|
| **`gobject`** | `pkg/gobject` | `gobject-2.0`, `gio-2.0`, `glib-2.0` | Compile-time leak-proof `linear struct Owned<T>`, scoped `Ref<T>`, `GError`, pull-mode GLib event ring buffer & cross-thread `idle_wake`. |
| **`gtk`** | `pkg/gtk` | `gtk-4` (+ GLib/GObject/GIO) | **Plain GTK4 bindings (zero Libadwaita dependency)**, headerless C23 shim, GIR-generated enums & class hierarchy upcasts, `GtkBuilder` `.ui` loader, virtualized `GtkListView`, and GSK PNG capture. |
| **`adw`** | `pkg/adw` | `adwaita-1` (+ GTK4) | Libadwaita 1.x bindings, adaptive `AdwBreakpoint`, `AdwStyleManager`, `AdwToastOverlay`, `AdwAlertDialog`, and GIR-generated enums & hierarchy upcasts. |
| **`adw.app`** | `pkg/adw.app` | *(pure Blood over `gobject`/`gtk`/`adw`)* | Flagship declarative Elm/TEA engine with SoA slab diffing, O(1) `v.memo(key, rev)` subtree skipping, `Cmds<Msg>`, `LiveBackend`, and headless `TestBackend`. |
| **`blood_gir`** | `tools/blood-gir` | *(pure Blood, zero C)* | Streaming `.gir` XML scanner & deterministic Blood code generator (`allowlist.txt` -> enums + zero-cost upcasts). |

### Key Engineering Highlights
- **Headerless C23 Shims (zero distro header fragility):** Blood clears `CPATH`/`C_INCLUDE_PATH` and does not run `pkg-config`. Each shim forward-declares the stable GLib/GTK4/Libadwaita C ABI symbols directly, compiling cleanly with `-std=c23 -Wall -Wextra -Wshadow -Werror` on Fedora, Debian/Ubuntu, Arch, and NixOS without needing `-I/usr/lib/.../glibconfig.h`.
- **Zero `std.Unsafe` & Zero `allow_callbacks`:** All foreign pointers cross FFI as `@repr(transparent)` `u64` opaque handles wrapped in `linear struct Owned<T>`. GTK signals push into a C event ring buffer drained by Blood's pull loop—eliminating GTK signal echo loops (`begin_batch`/`end_batch`) and letting consumers depend on `blood-gtk` with only `allow_ffi: true`.
- **SoA Diffing & `v.memo` Inspired by Blood's `pkg/ui`:** `adw.app` diffs declared widget trees in flat SoA arrays entirely in Blood before touching GTK, achieving **0 heap allocations** on warm unchanged memoized frames (`@budget` / `std.perf.heap_allocs()` verified).

---

## Measured Numbers (`blood 0.0.22`, Fedora x86_64, `--release`)

- **Release binary sizes:** `counter` = **617 KB** · `showcase` = **673 KB**
- **100,000-row virtualized log scan:** **~2.9 ms** in pure Blood + recycled `GtkListView` (zero per-row `GObject` allocation)
- **Warm memoized reconcile:** **0 heap allocations** across 100 consecutive frames; changing 1 of 30 labels emits `prop_mutations == 1`
- **Process RSS:** **~54 MiB** (`showcase` pre-GPU-driver) / **63 MiB** peak (`counter` under `GSK_RENDERER=cairo`); default Vulkan GSK shares the system GTK4 Vulkan pipeline with no separate `wgpu-native` allocation
- **Pure-Blood GIR parsing (`Gtk-4.0.gir` + `Adw-1.gir`, 10.7 MB XML):** **88.9 ms**, byte-for-byte deterministic across runs
- **`std.Unsafe` usages across all packages:** **0**

---

## Quickstart

### Prerequisites (Linux)
- [Blood `0.0.22`](https://blood-lang.org) + Clang 16+
- Runtime libraries: `libgtk-4`, `libadwaita-1`, `libgobject-2.0`, `libgio-2.0`, `libglib-2.0` (standard on GNOME/Fedora/Ubuntu/Arch; `-devel` headers are **not** required to build)

### Build, Test & Run Demos

```sh
# Typecheck everything
blood check

# Run all 18 tests headlessly (zero Wayland/X11 display server needed!)
blood test --release

# Build and run the minimal counter app
blood build counter.main --release -o target/counter
./target/counter

# Build and run the multi-pane Libadwaita showcase (with 100K virtualized log viewer)
blood build showcase.main --release -o target/showcase
./target/showcase

# Capture a crisp PNG screenshot of any screen/viewport via GSK
./target/showcase --page logs --dark --width 960 --height 640 --screenshot out.png
```

### Regenerate GIR Bindings

```sh
blood run blood_gir.main -- --out-dir tools/blood-gir/out
```

---

## Using in Your Own Blood Project

Add the packages you need via Git (`allow_ffi: true`; no `allow_callbacks` required):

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
