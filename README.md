# blood-gtk

GTK4 and Libadwaita bindings for [Blood](https://github.com/anomalyco/blood), along with a pure-Blood GIR/`.ui` code generator and an Elm-style declarative UI library (`adw.app`).

Libadwaita is optional: plain GTK4 applications only depend on `gobject` and `gtk` and do not link `libadwaita-1`. GTK C development headers are not required to compile the C23 shims, though distros that split unversioned `.so` linker symlinks into `-devel` / `-dev` packages still need those linker symlinks installed.

## Packages

- [`pkg/gobject`](pkg/gobject): `linear` `Owned<T>` GObject handles, scoped `Ref<T>`, `GError`, `GMenu`/`GSimpleAction`, pull-mode GLib event loop, and `idle_wake`.
- [`pkg/gtk`](pkg/gtk): Plain GTK4 bindings (no Libadwaita dependency), GIR-generated types, methods, signals, and properties, `GdkTexture`, `GtkPicture`, `GtkOverlay`, `GtkPopover`, `GtkDropDown`, gestures/DnD, `GtkBuilder`, `GtkFileDialog`, `BloodVListModel`, `gtk.VirtualView` (template-and-slot `GridView`/`ListView`), `gtk.Scene` (GPU GSK paintable), `gtk.Spring`, and `gtk.Canvas`.
- [`pkg/adw`](pkg/adw): Libadwaita 1.x bindings (`NavigationView`, `NavigationSplitView`, `BreakpointBin`, `Dialog`, `PreferencesDialog`, `ComboRow`, `SpinRow`, `ExpanderRow`, `PasswordEntryRow`, `WrapBox`, `Avatar`, `BottomSheet`, `ViewStack`, `ViewSwitcherBar`, `ToastOverlay`, `AlertDialog`).
- [`pkg/adw.app`](pkg/adw.app): Declarative Elm/TEA layer over GTK4 and Libadwaita with a headless `TestBackend` for running unit tests without X11 or Wayland.
- [`tools/blood-gir`](tools/blood-gir): Pure-Blood generator for GTK4/Libadwaita `.gir` bindings and typed GtkBuilder / Blueprint `.ui` templates.

## Example

A counter app using `adw.app`:

```blood
namespace counter

@derive(Copy, Eq)
pub enum Msg { Inc, Dec, Reset }

@derive(Copy)
pub struct State {
    pub count: i64 = 0i64
}

fn draw(s: State, mut v: adw.app.View<Msg>) {
    v.page("Counter", "GTK4 + Libadwaita") { mut v =>
        v.title1("${s.count}")
        v.center_row(10i32) { mut v =>
            v.pill("-1", .Dec)
            v.primary_pill("+1", .Inc)
            v.pill("Reset", .Reset)
        }
    }
}

fn on(mut s: State, move msg: Msg, mut cmds: adw.app.Cmds<Msg>) {
    match msg {
        .Inc => s.count += 1i64
        .Dec => s.count -= 1i64
        .Reset => {
            s.count = 0i64
            cmds.toast("Counter reset", 2u32)
        }
    }
}

pub fn main() -> u8 fails { gobject.GError } {
    provide { gobject.Sys, gtk.Sys, adw.Sys } {
        adw.app.launch("Counter", State {}, draw, on)?
    }
}
```

<p align="center">
  <img src="screenshots/counter-light.png" alt="Counter (Light)" width="360" />
  <img src="screenshots/counter-dark.png" alt="Counter (Dark)" width="360" />
</p>

More screenshots (`showcase`, adaptive mobile layout, 100K virtualized list, plain GTK4) are in [`screenshots/`](screenshots/).

## Requirements

- [Blood](https://github.com/anomalyco/blood) `0.0.28` and Clang 18+ (`-std=c23`)
- Linkable shared libraries: `libgtk-4`, `libcairo`, `libgobject-2.0`, `libgio-2.0`, `libglib-2.0`, and `libadwaita-1` (when using `adw` or `adw.app`; on Fedora/Debian install `gtk4-devel`/`libgtk-4-dev` and `libadwaita-devel`/`libadwaita-1-dev` for link-time `.so` symlinks)
- Tested against GTK 4.24+ and Libadwaita 1.10+ (older 4.x/1.x builds work when using APIs available in your installed library version)

For coding agents authoring `blood-gtk` apps, see [`skills/blood-gtk/SKILL.md`](skills/blood-gtk/SKILL.md).

## Usage

Add the packages you need to `package.blood`:

```blood
Package {
    name: "my_app"
    entry: "my_app.main"
    deps: [
        Dep { name: "gobject", source: .Git { url: "https://github.com/nskier/blood-gtk.git", tag: "v0.5.0", path: "pkg/gobject" }, allow_ffi: true },
        Dep { name: "gtk",     source: .Git { url: "https://github.com/nskier/blood-gtk.git", tag: "v0.5.0", path: "pkg/gtk" },     allow_ffi: true },
        Dep { name: "adw",     source: .Git { url: "https://github.com/nskier/blood-gtk.git", tag: "v0.5.0", path: "pkg/adw" },     allow_ffi: true },
        Dep { name: "adw.app", source: .Git { url: "https://github.com/nskier/blood-gtk.git", tag: "v0.5.0", path: "pkg/adw.app" }, allow_ffi: true },
    ]
}
```

For plain GTK4 without Libadwaita, depend only on `gobject` and `gtk`. Run `blood pkg lock` once after adding dependencies.

## Examples

Runnable apps live in [`examples/`](examples/) (`counter`, `showcase`, `plain-gtk`, and `gir-gallery`):

```sh
blood run --release counter.main
blood run --release showcase.main
blood run --release plain_gtk.main
blood run --release gir_gallery.main
blood test --release
```

## Benchmarks

Measured on **Blood `0.0.28`** against C23, C23 + `.ui` (`GtkBuilder`), Rust `gtk4-rs`, and Rust `Relm4` on Fedora 45 (Ryzen 7 5700X, Wayland, GTK 4.24.2, Libadwaita 1.10.0) with full LTO and native CPU tuning on all stacks. The 100K list and declarative rows compare each stack's idiomatic optimized approach (Blood uses `BloodVListModel` and direct reconciler steps; C/Rust use `GtkStringList` and `Relm4` uses `GMainContext` dispatch). Full methodology, workspace `blood check` timings (`3.93 s` cold / `0.011 s` warm across 14 packages), caveats, and raw data are in [`bench/RESULTS.md`](bench/RESULTS.md).

| Metric | C23 | C23 + `.ui` | Rust `gtk4-rs` | Rust `Relm4` | Blood `direct` | Blood `adw.app` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Stripped binary | **27.4 KB** | 43.4 KB | 365.5 KB | 469.7 KB | 194.6 KB | 318.6 KB |
| Clean build (offline, full LTO) | 1.00 s | **0.79 s** | 62.64 s | 72.98 s | 2.65 s | 2.97 s |
| 1-line incremental (med. of 3) | **0.75 s** | 0.79 s | 4.29 s | 5.74 s | 1.60 s | 1.70 s |
| Startup Cairo (20x interleaved) | 152.5 ms | 152.3 ms | 150.2 ms | 153.3 ms | 151.7 ms | **147.9 ms** |
| Startup Vulkan (20x interleaved) | 434.2 ms | 430.3 ms | 419.2 ms | 431.2 ms | **417.6 ms** | 437.0 ms |
| RAM 100K total (Cairo / Vulkan) | 90.5 / 192.1 MB | 90.6 / 192.4 MB | 91.2 / 192.8 MB | 91.2 / 192.7 MB | 69.7 / **171.6 MB** | **69.5** / 171.7 MB |
| Net 100K dirty delta (Cairo / Vulk) | +28.6 / +29.0 MB | +28.5 / +29.0 MB | +28.6 / +29.8 MB | +28.5 / +28.6 MB | **+8.9** / +9.9 MB | +9.0 / **+9.9 MB** |
| `update-single` (1/50 labels) | 0.538 µs | 0.548 µs | 0.498 µs | 9.566 µs | **0.466 µs** | 0.729 µs (memo) / 1.488 µs |
| `update-batch50` (50/50 labels) | 28.38 µs | 28.45 µs | 26.39 µs | 35.68 µs | **22.42 µs** | 24.10 µs |
| 100K filter compute (`ERR` / `vulkan`) | 5.17 / 3.18 ms | 5.10 / 3.15 ms | 2.65 / 2.21 ms | 2.73 / 2.31 ms | 0.90 / 1.00 ms | **0.84 / 0.96 ms** |
| 100K filter + `GtkListView` refresh | 76.77 / 76.91 ms | 76.67 / 76.61 ms | 74.06 / 74.64 ms | 74.03 / 75.10 ms | **1.47** / 8.64 ms | 1.76 / **8.62 ms** |

## License

MIT. See [LICENSE](LICENSE).
