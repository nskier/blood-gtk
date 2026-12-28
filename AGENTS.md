# AGENTS.md — `blood-gtk`

For authoring desktop applications with `blood-gtk`, read [`skills/blood-gtk/SKILL.md`](skills/blood-gtk/SKILL.md).

## Workspace Layout

- `pkg/gobject`: linear `Owned<T>` GObject handles, pull-mode GLib event ring (`shim/blood_gobj_shim.c`), `GError`, `GMenu`/`GSimpleAction`.
- `pkg/gtk`: plain GTK4 bindings (must NEVER link `libadwaita-1`), generated GIR bindings (`generated_*.blood`), `GtkBuilder`, `BloodVListModel` (`shim/blood_gtk_vlist.c`), `gtk.VirtualView` (`shim/blood_gtk_vview.c`), `gtk.Scene` (`shim/blood_gtk_scene.c`), `gtk.Spring`, `gtk.Canvas`.
- `pkg/adw`: Libadwaita 1.x bindings (`shim/blood_adw_shim.c` + generated GIR bindings).
- `pkg/adw.app`: declarative Elm/TEA framework (`host.blood`, `cmds.blood`, `view.blood`, `sugar.blood`, `reconciler.blood`, `live_host.blood`, `test_host.blood`, `app.blood`).
- `tools/blood-gir`: pure-Blood GIR + `.ui` code generator (`blood_gir.main`).
- `examples/`: `counter`, `showcase`, `plain-gtk`, `gir-gallery`.
- `tests/`: native C23 `-Werror`, official-header ABI check, ASan+UBSan live GTK4 tests, and skill anti-drift checks.
- `skills/blood-gtk/`: agent authoring skill, references, and CI-compiled recipes.

## Hard Invariants

- **Blood toolchain:** `0.0.26` (keep `workspace.blood`, `skills/blood-gtk/SKILL.md`, `README.md`, `bench/run_benchmarks.py`, and `.github/workflows/ci.yml` synchronized).
- **Zero `std.Unsafe`** in all Blood packages, tools, and examples.
- **Zero `allow_callbacks`**: all GTK/GLib signals flow through the headerless C23 pull-mode event queue.
- **Headerless C23 shims:** all six `pkg/*/shim/*.c` files must compile cleanly with `clang -std=c23 -O3 -Wall -Wextra -Wshadow -Werror` without GTK/GLib headers, and match official headers in `tests/native_abi_check.c`.
- **Plain GTK isolation:** `pkg/gtk` and `examples/plain-gtk` must have zero `libadwaita-1` linkage.
- **No `Stdio` capability in `pkg/adw.app`:** keep `caps: []` in `pkg/adw.app/package.blood` so external consumers wire `adw.app` without extra capabilities.
- **Zero lint advices in `pkg/adw.app`** (`blood lint`).
- **Never edit `pkg/gtk/generated_*.blood` or `pkg/adw/generated_*.blood` by hand:** modify `tools/blood-gir/` and regenerate deterministically with `blood run --release blood_gir.main`.

## Verification Commands

```sh
blood check
blood test --release
blood lint
./tests/run_native_checks.sh
./tests/check_skill_drift.sh
```
