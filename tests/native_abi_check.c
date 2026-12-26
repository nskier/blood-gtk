/* Compile against official GTK4 + Libadwaita + GLib development headers to assert
 * every LP64 struct size, offset, type ID, and enum value relied upon by the
 * headerless C23 shims in pkg/{gobject,gtk,adw}/shim/. */
#include <stddef.h>
#include <stdio.h>
#include <gtk/gtk.h>
#include <adwaita.h>

_Static_assert(sizeof(GObject) == 24, "GObject size mismatch");
_Static_assert(sizeof(GObjectClass) == 136, "GObjectClass size mismatch");
_Static_assert(offsetof(GObjectClass, dispose) == 40, "GObjectClass.dispose offset mismatch");
_Static_assert(offsetof(GObjectClass, finalize) == 48, "GObjectClass.finalize offset mismatch");
_Static_assert(sizeof(GValue) == 24, "GValue size mismatch");
_Static_assert(sizeof(GListModelInterface) == 40, "GListModelInterface size mismatch");
_Static_assert(sizeof(GInterfaceInfo) == 24, "GInterfaceInfo size mismatch");
_Static_assert(G_TYPE_OBJECT == 80, "G_TYPE_OBJECT mismatch");
_Static_assert(GTK_ORIENTATION_HORIZONTAL == 0, "GTK_ORIENTATION_HORIZONTAL mismatch");
_Static_assert(GTK_ORIENTATION_VERTICAL == 1, "GTK_ORIENTATION_VERTICAL mismatch");
_Static_assert(GTK_DIALOG_ERROR_FAILED == 0, "GTK_DIALOG_ERROR_FAILED mismatch");
_Static_assert(GTK_DIALOG_ERROR_CANCELLED == 1, "GTK_DIALOG_ERROR_CANCELLED mismatch");
_Static_assert(GTK_DIALOG_ERROR_DISMISSED == 2, "GTK_DIALOG_ERROR_DISMISSED mismatch");
_Static_assert(ADW_RESPONSE_DEFAULT == 0, "ADW_RESPONSE_DEFAULT mismatch");
_Static_assert(ADW_RESPONSE_SUGGESTED == 1, "ADW_RESPONSE_SUGGESTED mismatch");
_Static_assert(ADW_RESPONSE_DESTRUCTIVE == 2, "ADW_RESPONSE_DESTRUCTIVE mismatch");
_Static_assert(ADW_COLOR_SCHEME_DEFAULT == 0, "ADW_COLOR_SCHEME_DEFAULT mismatch");
_Static_assert(ADW_COLOR_SCHEME_FORCE_LIGHT == 1, "ADW_COLOR_SCHEME_FORCE_LIGHT mismatch");
_Static_assert(ADW_COLOR_SCHEME_PREFER_LIGHT == 2, "ADW_COLOR_SCHEME_PREFER_LIGHT mismatch");
_Static_assert(ADW_COLOR_SCHEME_PREFER_DARK == 3, "ADW_COLOR_SCHEME_PREFER_DARK mismatch");
_Static_assert(ADW_COLOR_SCHEME_FORCE_DARK == 4, "ADW_COLOR_SCHEME_FORCE_DARK mismatch");

int main(void) {
    printf("native_abi_check: OK (GTK %u.%u.%u, Adw %u.%u.%u)\n",
           gtk_get_major_version(), gtk_get_minor_version(), gtk_get_micro_version(),
           adw_get_major_version(), adw_get_minor_version(), adw_get_micro_version());
    return 0;
}
