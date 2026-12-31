#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP="$(mktemp -d /tmp/blood-gtk-native.XXXXXX)"
trap 'rm -rf "$TMP"' EXIT

echo "[1/4] Strict C23 -Werror compile check on all 6 headerless shims..."
for src in \
    "$ROOT/pkg/gobject/shim/blood_gobj_shim.c" \
    "$ROOT/pkg/gtk/shim/blood_gtk_shim.c" \
    "$ROOT/pkg/gtk/shim/blood_gtk_vlist.c" \
    "$ROOT/pkg/gtk/shim/blood_gtk_scene.c" \
    "$ROOT/pkg/gtk/shim/blood_gtk_vview.c" \
    "$ROOT/pkg/adw/shim/blood_adw_shim.c"; do
    clang -std=c23 -O3 -Wall -Wextra -Wshadow -Werror -c "$src" -o "$TMP/$(basename "$src").o"
done

echo "[2/4] Official GTK4 + Libadwaita header ABI check..."
clang -std=c23 -Wall -Wextra -Werror \
    "$ROOT/tests/native_abi_check.c" \
    $(pkg-config --cflags --libs gtk4 libadwaita-1) \
    -o "$TMP/native_abi_check"
"$TMP/native_abi_check"

echo "[3/4] ASan + UBSan native shim & live GTK4 contract checks (G_DEBUG=fatal-criticals,fatal-warnings)..."
clang -std=c23 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -Wall -Wextra -Wshadow -Werror \
    "$ROOT/tests/native_shim_asan.c" \
    "$ROOT/pkg/gobject/shim/blood_gobj_shim.c" \
    "$ROOT/pkg/gtk/shim/blood_gtk_shim.c" \
    "$ROOT/pkg/gtk/shim/blood_gtk_vlist.c" \
    "$ROOT/pkg/gtk/shim/blood_gtk_scene.c" \
    "$ROOT/pkg/gtk/shim/blood_gtk_vview.c" \
    "$ROOT/pkg/adw/shim/blood_adw_shim.c" \
    -lgobject-2.0 -lgio-2.0 -lglib-2.0 -lgtk-4 -lcairo -ladwaita-1 \
    -o "$TMP/native_shim_asan"

clang -std=c23 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -Wall -Wextra -Wshadow -Werror \
    "$ROOT/tests/native_vlist.c" "$ROOT/pkg/gobject/shim/blood_gobj_shim.c" \
    -lgobject-2.0 -lgio-2.0 -lglib-2.0 -lgtk-4 -o "$TMP/native_vlist"
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
    G_DEBUG=fatal-criticals,fatal-warnings "$TMP/native_vlist"

run_with_display() {
    if [[ -n "${WAYLAND_DISPLAY:-}" || -n "${DISPLAY:-}" ]]; then
        GSK_RENDERER="${GSK_RENDERER:-cairo}" "$@"
    elif command -v xvfb-run >/dev/null 2>&1; then
        if [[ -z "${DBUS_SESSION_BUS_ADDRESS:-}" ]] && command -v dbus-run-session >/dev/null 2>&1; then
            GTK_A11Y=none GSK_RENDERER=cairo dbus-run-session -- xvfb-run -a -s "-screen 0 1280x800x24" "$@"
        else
            GTK_A11Y=none GSK_RENDERER=cairo xvfb-run -a -s "-screen 0 1280x800x24" "$@"
        fi
    else
        echo "ERROR: neither display nor xvfb-run available for live GTK4 tests" >&2
        exit 1
    fi
}

ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
    G_DEBUG=fatal-criticals,fatal-warnings \
    XDG_CONFIG_HOME="$TMP/cfg" \
    run_with_display "$TMP/native_shim_asan"

if [[ "${SKIP_LIVE_EXAMPLES:-0}" != "1" ]]; then
    echo "[4/4] Live Blood examples smoke test under G_DEBUG=fatal-criticals,fatal-warnings..."
    mkdir -p "$ROOT/target"
    if [[ ! -x "$ROOT/target/counter" ]]; then
        (cd "$ROOT" && blood build counter.main --release -o target/counter)
    fi
    if [[ ! -x "$ROOT/target/plain-gtk" ]]; then
        (cd "$ROOT" && blood build plain_gtk.main --release -o target/plain-gtk)
    fi
    if [[ ! -x "$ROOT/target/showcase" ]]; then
        (cd "$ROOT" && blood build showcase.main --release -o target/showcase)
    fi
    if [[ ! -x "$ROOT/target/gir-gallery" ]]; then
        (cd "$ROOT" && blood build gir_gallery.main --release -o target/gir-gallery)
    fi
    G_DEBUG=fatal-criticals,fatal-warnings XDG_CONFIG_HOME="$TMP/cfg" \
        run_with_display "$ROOT/target/counter" --screenshot "$TMP/counter.png"
    G_DEBUG=fatal-criticals,fatal-warnings XDG_CONFIG_HOME="$TMP/cfg" \
        run_with_display "$ROOT/target/showcase" --rows 1000 --screenshot "$TMP/showcase.png"
    G_DEBUG=fatal-criticals,fatal-warnings XDG_CONFIG_HOME="$TMP/cfg" \
        run_with_display "$ROOT/target/plain-gtk" --screenshot "$TMP/plain.png"
    G_DEBUG=fatal-criticals,fatal-warnings XDG_CONFIG_HOME="$TMP/cfg" \
        run_with_display "$ROOT/target/gir-gallery" --screenshot "$TMP/gir.png"
    test -s "$TMP/counter.png" && test -s "$TMP/showcase.png" && test -s "$TMP/plain.png" && test -s "$TMP/gir.png"
fi

echo "All native checks passed."
