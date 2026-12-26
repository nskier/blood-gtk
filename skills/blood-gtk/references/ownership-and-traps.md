# Blood `0.0.24` Ownership, Reconciler & GTK Traps

## 1. Borrowing, Moving, and Cloning in `draw` and `on`

Blood `0.0.24` rejects moving out of a read-borrowed parameter (`[access] moved_read_param`):

- **Closures receiving `str` or `FileResult`**: parameters are read borrows by default. Clone when moving into a `Msg` variant:
  ```blood
  v.entry_row("name", "Name", s.name, { t => .SetName { text: t.clone() } })
  v.on_file_result("open", { r => .FileDone { res: r.clone() } })
  ```
- **Struct literals inside `draw(s: State, ...)`**: struct literals take ownership of field values. Either `.clone()` a `str` field from `s`, interpolate `"${s.field}"`, or use a borrowing helper like `v.kv_row`:
  ```blood
  v.info_row("file", adw.app.InfoOptions { title: "File", value: s.last_file.clone() })
  // or zero-clone sugar:
  v.kv_row("File", "", s.last_file)
  ```
- **Non-`Copy` `Msg` enums**: derive `@derive(Eq, Show)` (omit `Copy`) and pattern-match with `match move msg`:
  ```blood
  pub fn on(mut s: State, move msg: Msg, mut cmds: adw.app.Cmds<Msg>) {
      match move msg {
          .SetName { text } => s.name = move text
          .Clear => s.name = ""
      }
  }
  ```

## 2. Services and `provide`

- `adw.app.launch` / `adw.app.launch_with` wire `LiveBackend` internally — only provide `{ gobject.Sys, gtk.Sys, adw.Sys }`.
- `adw.app.run` expects `Backend` in scope — provide `{ gobject.Sys, gtk.Sys, adw.Sys, adw.app.LiveBackend }` (for live runs) or `{ adw.app.TestBackend }` (for headless tests).
- Never depend on `adw` or `adw.app` in a plain GTK4 app; depend only on `gobject` and `gtk`, and provide `{ gobject.Sys, gtk.Sys }`.

## 3. Controlled Inputs & Event Probing

- All interactive widgets (`Switch`, `CheckButton`, `Entry`, `EntryRow`, `Scale`, `SpinRow`, `ComboRow`, `ListBox`, `ExpanderRow`, `BottomSheet`, `ViewStack`) are **controlled**: if `on` rejects, clamps, or normalizes a user edit, `adw.app` records the native value before dispatch and writes Blood's authoritative state back on the next render.
- **Keep `draw` pure and lightweight**: payload events (`EV_TOGGLED`, `EV_TEXT_CHANGED`, `EV_VALUE_CHANGED`, `EV_SELECTED`, `EV_FILE_CHOSEN`, `EV_MENU_ACTION`, `EV_WAKE`, `EV_TICK`) re-enter `draw` in probe mode to invoke the matching inline callback without storing heap closures. Do filtering, sorting, and formatting in `on` (cached on `State`), not inside `draw`.

## 4. Keys and `v.memo`

- **Dynamic lists:** always use explicit keyed methods with stable entity IDs (`"item_${item.id}"`), never loop indices and never unkeyed sugar inside conditional/dynamic blocks.
- **Duplicate keys:** check `stats.duplicate_keys == 0u64` in headless tests. Two siblings with the same key under one container alias in the reconciler and increment `stats.duplicate_keys`.
- **`v.memo(key, rev)`:** increment `rev` whenever *any* state read inside the memo body changes — including text, flags, or values captured by click messages inside the memo. `on_tick` inside `v.memo` stays armed across cache hits and updates whenever `rev` changes.

## 5. Direct GTK4 / GIR & Linear `Owned<T>` Ownership

When using `pkg/gobject`, `pkg/gtk`, or `pkg/adw` directly (without `adw.app`):

- `gobject.Owned<T>` is a `linear struct` — the compiler rejects code that forgets to consume it. Release every owned widget/object with `defer gobject.unref(move obj)`.
- Extract a borrowed handle without consuming ownership via `gobject.as_handle(obj)`. Never store a borrowed `Handle` past the owner's lifetime.
- Generated GIR methods live on `gtk.<ClassName>` and `adw.<ClassName>` (`gtk.Calendar.new()`, `adw.Carousel.append(...)`) and require `gtk.GirSys` / `adw.GirSys` in `provide { ... }`.
- `.ui` files with `<signal .../>` tags are stripped automatically by `gtk.Template.from_xml` so `GtkBuilder` loads cleanly; connect signals via the generated typed `connect_*` methods or `gobject.Sys.connect_void`.
- `gtk.Template.get_checked<T>(id, "GtkButton")` verifies the runtime GType via `g_type_check_instance_is_a` and fails with `gobject.GError.InvalidArgument` on mismatch.
