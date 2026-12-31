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
_Static_assert(
    _Generic(&g_object_new_with_properties,
             GObject *(*)(GType, guint, const char **, const GValue *): 1,
             default: 0),
    "g_object_new_with_properties ABI signature mismatch");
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
_Static_assert(GDK_MEMORY_B8G8R8A8_PREMULTIPLIED == 0, "GDK_MEMORY_B8G8R8A8_PREMULTIPLIED mismatch");
_Static_assert(GDK_MEMORY_B8G8R8A8 == 3, "GDK_MEMORY_B8G8R8A8 mismatch");
_Static_assert(GDK_MEMORY_A8R8G8B8 == 4, "GDK_MEMORY_A8R8G8B8 mismatch");
_Static_assert(GDK_MEMORY_R8G8B8A8 == 5, "GDK_MEMORY_R8G8B8A8 mismatch");
_Static_assert(GDK_MEMORY_R8G8B8 == 7, "GDK_MEMORY_R8G8B8 mismatch");
_Static_assert(GTK_CONTENT_FIT_FILL == 0, "GTK_CONTENT_FIT_FILL mismatch");
_Static_assert(GTK_CONTENT_FIT_CONTAIN == 1, "GTK_CONTENT_FIT_CONTAIN mismatch");
_Static_assert(GTK_CONTENT_FIT_COVER == 2, "GTK_CONTENT_FIT_COVER mismatch");
_Static_assert(GTK_CONTENT_FIT_SCALE_DOWN == 3, "GTK_CONTENT_FIT_SCALE_DOWN mismatch");
_Static_assert(GTK_OVERFLOW_VISIBLE == 0, "GTK_OVERFLOW_VISIBLE mismatch");
_Static_assert(GTK_OVERFLOW_HIDDEN == 1, "GTK_OVERFLOW_HIDDEN mismatch");
_Static_assert(ADW_LENGTH_UNIT_PX == 0, "ADW_LENGTH_UNIT_PX mismatch");
_Static_assert(ADW_LENGTH_UNIT_PT == 1, "ADW_LENGTH_UNIT_PT mismatch");
_Static_assert(ADW_LENGTH_UNIT_SP == 2, "ADW_LENGTH_UNIT_SP mismatch");
_Static_assert(ADW_BREAKPOINT_CONDITION_MAX_WIDTH == 1, "ADW_BREAKPOINT_CONDITION_MAX_WIDTH mismatch");
_Static_assert(G_TYPE_STRING == 64, "G_TYPE_STRING mismatch");
_Static_assert(sizeof(GdkRGBA) == 16, "GdkRGBA size mismatch");
_Static_assert(sizeof(graphene_point_t) == 8, "graphene_point_t size mismatch");
_Static_assert(sizeof(graphene_size_t) == 8, "graphene_size_t size mismatch");
_Static_assert(sizeof(graphene_rect_t) == 16, "graphene_rect_t size mismatch");
_Static_assert(sizeof(GskColorStop) == 20, "GskColorStop size mismatch");
_Static_assert(offsetof(GskColorStop, color) == 4, "GskColorStop.color offset mismatch");
_Static_assert(sizeof(GskRoundedRect) == 48, "GskRoundedRect size mismatch");
_Static_assert(offsetof(GskRoundedRect, bounds) == 0, "GskRoundedRect.bounds offset mismatch");
_Static_assert(offsetof(GskRoundedRect, corner) == 16, "GskRoundedRect.corner offset mismatch");
_Static_assert(sizeof(GdkPaintableInterface) == 64, "GdkPaintableInterface size mismatch");
_Static_assert(offsetof(GdkPaintableInterface, snapshot) == 16, "GdkPaintableInterface.snapshot offset mismatch");
_Static_assert(offsetof(GdkPaintableInterface, get_current_image) == 24, "GdkPaintableInterface.get_current_image offset mismatch");
_Static_assert(offsetof(GdkPaintableInterface, get_flags) == 32, "GdkPaintableInterface.get_flags offset mismatch");
_Static_assert(offsetof(GdkPaintableInterface, get_intrinsic_width) == 40, "GdkPaintableInterface.get_intrinsic_width offset mismatch");
_Static_assert(offsetof(GdkPaintableInterface, get_intrinsic_height) == 48, "GdkPaintableInterface.get_intrinsic_height offset mismatch");
_Static_assert(offsetof(GdkPaintableInterface, get_intrinsic_aspect_ratio) == 56, "GdkPaintableInterface.get_intrinsic_aspect_ratio offset mismatch");
_Static_assert(GDK_ACTION_COPY == 1, "GDK_ACTION_COPY mismatch");
_Static_assert(GDK_ACTION_MOVE == 2, "GDK_ACTION_MOVE mismatch");
_Static_assert(GDK_ACTION_LINK == 4, "GDK_ACTION_LINK mismatch");
_Static_assert(GTK_STATE_FLAG_ACTIVE == 1, "GTK_STATE_FLAG_ACTIVE mismatch");
_Static_assert(GTK_STATE_FLAG_PRELIGHT == 2, "GTK_STATE_FLAG_PRELIGHT mismatch");
_Static_assert(GTK_STATE_FLAG_FOCUSED == 32, "GTK_STATE_FLAG_FOCUSED mismatch");
_Static_assert(GTK_STYLE_PROVIDER_PRIORITY_APPLICATION == 600, "GTK_STYLE_PROVIDER_PRIORITY_APPLICATION mismatch");
_Static_assert(GTK_STYLE_PROVIDER_PRIORITY_USER == 800, "GTK_STYLE_PROVIDER_PRIORITY_USER mismatch");
_Static_assert(ADW_VIEW_SWITCHER_POLICY_NARROW == 0, "ADW_VIEW_SWITCHER_POLICY_NARROW mismatch");
_Static_assert(ADW_VIEW_SWITCHER_POLICY_WIDE == 1, "ADW_VIEW_SWITCHER_POLICY_WIDE mismatch");
_Static_assert(GTK_PHASE_NONE == 0, "GTK_PHASE_NONE mismatch");
_Static_assert(GTK_PHASE_CAPTURE == 1, "GTK_PHASE_CAPTURE mismatch");
_Static_assert(GTK_PHASE_BUBBLE == 2, "GTK_PHASE_BUBBLE mismatch");
_Static_assert(GTK_PHASE_TARGET == 3, "GTK_PHASE_TARGET mismatch");
_Static_assert(sizeof(GtkSnapshot *) == sizeof(gpointer), "GtkSnapshot pointer size mismatch");
_Static_assert(sizeof(GskRenderNode *) == sizeof(gpointer), "GskRenderNode pointer size mismatch");
_Static_assert(
    _Generic(&gtk_snapshot_new, GtkSnapshot *(*)(void): 1, default: 0),
    "gtk_snapshot_new signature mismatch"
);
_Static_assert(
    _Generic(&gtk_snapshot_free_to_node, GskRenderNode *(*)(GtkSnapshot *): 1, default: 0),
    "gtk_snapshot_free_to_node signature mismatch"
);
_Static_assert(
    _Generic(&gtk_snapshot_append_node, void (*)(GtkSnapshot *, GskRenderNode *): 1, default: 0),
    "gtk_snapshot_append_node signature mismatch"
);
_Static_assert(
    _Generic(&gsk_render_node_unref, void (*)(GskRenderNode *): 1, default: 0),
    "gsk_render_node_unref signature mismatch"
);
_Static_assert(
    _Generic(&gsk_render_node_draw, void (*)(GskRenderNode *, cairo_t *): 1, default: 0),
    "gsk_render_node_draw signature mismatch"
);
_Static_assert(sizeof(gboolean) == sizeof(int32_t), "gboolean size mismatch");
_Static_assert(sizeof(guint) == sizeof(unsigned int), "guint size mismatch");
_Static_assert(_Generic((&g_hash_table_new), GHashTable *(*)(GHashFunc, GEqualFunc): 1, default: 0), "g_hash_table_new ABI mismatch");
_Static_assert(_Generic((&g_hash_table_unref), void (*)(GHashTable *): 1, default: 0), "g_hash_table_unref ABI mismatch");
_Static_assert(_Generic((&g_hash_table_size), guint (*)(GHashTable *): 1, default: 0), "g_hash_table_size ABI mismatch");
_Static_assert(_Generic((&g_hash_table_foreach), void (*)(GHashTable *, GHFunc, gpointer): 1, default: 0), "g_hash_table_foreach ABI mismatch");
_Static_assert(_Generic((&g_hash_table_lookup), gpointer (*)(GHashTable *, gconstpointer): 1, default: 0), "g_hash_table_lookup ABI mismatch");
_Static_assert(_Generic((&g_hash_table_insert), gboolean (*)(GHashTable *, gpointer, gpointer): 1, default: 0), "g_hash_table_insert ABI mismatch");
_Static_assert(_Generic((&g_hash_table_remove), gboolean (*)(GHashTable *, gconstpointer): 1, default: 0), "g_hash_table_remove ABI mismatch");
_Static_assert(_Generic((&g_object_add_weak_pointer), void (*)(GObject *, gpointer *): 1, default: 0), "g_object_add_weak_pointer ABI mismatch");
_Static_assert(_Generic((&gtk_window_new), GtkWidget *(*)(void): 1, default: 0), "gtk_window_new ABI mismatch");
_Static_assert(_Generic((&gtk_window_destroy), void (*)(GtkWindow *): 1, default: 0), "gtk_window_destroy ABI mismatch");
_Static_assert(_Generic((&gtk_window_set_child), void (*)(GtkWindow *, GtkWidget *): 1, default: 0), "gtk_window_set_child ABI mismatch");
_Static_assert(_Generic((&gtk_window_present), void (*)(GtkWindow *): 1, default: 0), "gtk_window_present ABI mismatch");
_Static_assert(_Generic((&gtk_widget_get_first_child), GtkWidget *(*)(GtkWidget *): 1, default: 0), "gtk_widget_get_first_child ABI mismatch");
_Static_assert(_Generic((&gtk_widget_get_next_sibling), GtkWidget *(*)(GtkWidget *): 1, default: 0), "gtk_widget_get_next_sibling ABI mismatch");
_Static_assert(_Generic((&gtk_label_get_text), const char *(*)(GtkLabel *): 1, default: 0), "gtk_label_get_text ABI mismatch");
_Static_assert(_Generic((&gtk_widget_has_css_class), gboolean (*)(GtkWidget *, const char *): 1, default: 0), "gtk_widget_has_css_class ABI mismatch");
_Static_assert(_Generic((&gtk_progress_bar_get_fraction), double (*)(GtkProgressBar *): 1, default: 0), "gtk_progress_bar_get_fraction ABI mismatch");
_Static_assert(_Generic((&g_main_context_iteration), gboolean (*)(GMainContext *, gboolean): 1, default: 0), "g_main_context_iteration ABI mismatch");

int main(void) {
    GtkSnapshot *(*fn_snap_new)(void) = gtk_snapshot_new;
    GskRenderNode *(*fn_snap_free)(GtkSnapshot *) = gtk_snapshot_free_to_node;
    void (*fn_snap_append)(GtkSnapshot *, GskRenderNode *) = gtk_snapshot_append_node;
    void (*fn_node_unref)(GskRenderNode *) = gsk_render_node_unref;
    void (*fn_node_draw)(GskRenderNode *, cairo_t *) = gsk_render_node_draw;
    if (!fn_snap_new || !fn_snap_free || !fn_snap_append || !fn_node_unref || !fn_node_draw) return 1;
    printf("native_abi_check: OK (GTK %u.%u.%u, Adw %u.%u.%u)\n",
           gtk_get_major_version(), gtk_get_minor_version(), gtk_get_micro_version(),
           adw_get_major_version(), adw_get_minor_version(), adw_get_micro_version());
    return 0;
}
