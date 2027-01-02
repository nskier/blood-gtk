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

- [Blood](https://github.com/anomalyco/blood) `0.0.30` and Clang 18+ (`-std=c23`)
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

Measured on **Blood `0.0.30`** against C23, C23 + `.ui` (`GtkBuilder`), Rust `gtk4-rs`, and Rust `Relm4` on Fedora 45 (Ryzen 7 5700X, Wayland, GTK 4.24.2, Libadwaita 1.10.0) with full LTO and native CPU tuning on all stacks. The 100K list and declarative rows compare each stack's idiomatic optimized approach (Blood uses `BloodVListModel` and direct reconciler steps; C/Rust use `GtkStringList` and `Relm4` uses `GMainContext` dispatch). Full methodology, workspace `blood check` timings (`1.67 s` cold / `0.007 s` warm across 14 packages), caveats, and raw data are in [`bench/RESULTS.md`](bench/RESULTS.md).

| Metric | C23 | C23 + `.ui` | Rust `gtk4-rs` | Rust `Relm4` | Blood `direct` | Blood `adw.app` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Stripped binary | **27.4 KB** | 43.4 KB | 365.5 KB | 469.7 KB | 190.7 KB | 314.7 KB |
| Clean build (offline, full LTO) | 1.27 s | **0.87 s** | 61.74 s | 62.65 s | 2.53 s | 2.59 s |
| 1-line incremental (med. of 3) | 1.00 s | 0.86 s | 4.78 s | 5.60 s | **0.84 s** | 1.08 s |
| Startup Cairo (20x interleaved) | **137.8 ms** | 141.9 ms | 138.9 ms | 138.2 ms | 138.9 ms | 140.3 ms |
| Startup Vulkan (20x interleaved) | 382.6 ms | 381.7 ms | 389.0 ms | **380.5 ms** | 382.2 ms | 380.8 ms |
| RAM 100K total (Cairo / Vulkan) | 90.4 / 191.8 MB | 90.4 / 191.7 MB | 90.8 / 192.3 MB | 91.1 / 192.1 MB | **69.6 / 170.9 MB** | 69.7 / 171.4 MB |
| Net 100K dirty delta (Cairo / Vulk) | +28.6 / +28.6 MB | +28.5 / +29.3 MB | +28.6 / +29.1 MB | +28.7 / +28.8 MB | **+9.0 / +9.4 MB** | +9.0 / +9.7 MB |
| `update-single` (1/50 labels) | 0.543 µs | 0.557 µs | 0.490 µs | 9.626 µs | **0.438 µs** | 0.746 µs (memo) / 1.504 µs |
| `update-batch50` (50/50 labels) | 28.86 µs | 28.24 µs | 26.84 µs | 37.35 µs | **22.49 µs** | 23.96 µs |
| 100K filter compute (`ERR` / `vulkan`) | 5.13 / 3.18 ms | 5.12 / 3.17 ms | 2.67 / 2.22 ms | 2.75 / 2.35 ms | **0.85** / 0.98 ms | 0.88 / **0.98 ms** |
| 100K filter + `GtkListView` refresh | 78.14 / 78.63 ms | 79.18 / 81.04 ms | 75.69 / 76.49 ms | 77.95 / 78.27 ms | **1.45 / 8.39 ms** | 1.87 / 9.13 ms |

## License

MIT. See [LICENSE](LICENSE).
