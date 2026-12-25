// Headerless C23 shim for GTK4 widgets, signals, CSS, GtkBuilder, virtualized GtkListView,
// GdkFrameClock ticks, and GSK PNG screenshot capture.
// Zero GTK/GLib headers needed: works identically across Fedora, Debian/Ubuntu, Arch, and NixOS.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// ---- Cross-shim exports from pkg/gobject/shim/blood_gobj_shim.c ----
extern int32_t blood_gobj_is_suppressed(void);
extern void blood_gobj_push_event(
    uint32_t kind,
    uint32_t slot,
    int64_t a,
    int64_t b,
    const char *text_ptr,
    size_t text_len
);
extern void blood_gobj_push_event_cstr(
    uint32_t kind,
    uint32_t slot,
    int64_t a,
    int64_t b,
    const char *cstr
);

// ---- Compact stack-allocated NUL-terminated string helper (zero heap alloc <= 511 bytes) ----
__attribute__((noinline))
static const char *blood_cstr_make_slow(
    const uint8_t *ptr, size_t len, char *stack_buf, size_t stack_cap, char **heap_out
) {
    char *dst = stack_buf;
    size_t n = len;
    if (len >= stack_cap) {
        *heap_out = (char *)malloc(len + 1);
        if (*heap_out != NULL) {
            dst = *heap_out;
        } else {
            n = stack_cap - 1;
        }
    }
    memcpy(dst, ptr, n);
    char *p = (char *)memchr(dst, '\0', n);
    while (p != NULL) {
        *p = ' ';
        size_t rem = (size_t)((dst + n) - (p + 1));
        p = rem > 0 ? (char *)memchr(p + 1, '\0', rem) : NULL;
    }
    dst[n] = '\0';
    return dst;
}

static inline const char *blood_cstr_make(
    const uint8_t *ptr, size_t len, char *stack_buf, size_t stack_cap, char **heap_out
) {
    *heap_out = NULL;
    if (ptr == NULL || len == 0) return "";
    if (__builtin_expect(len < stack_cap, 1)) {
        memcpy(stack_buf, ptr, len);
        stack_buf[len] = '\0';
        if (__builtin_expect(memchr(stack_buf, '\0', len) == NULL, 1)) {
            return stack_buf;
        }
    }
    return blood_cstr_make_slow(ptr, len, stack_buf, stack_cap, heap_out);
}

#define BLOOD_CSTR_ENTER(ptr, len, name)                                     \
    char name##_stack[512];                                                  \
    char *name##_heap = NULL;                                                \
    const char *name = blood_cstr_make((ptr), (len), name##_stack, sizeof(name##_stack), &name##_heap)

#define BLOOD_CSTR_EXIT(name) \
    do {                      \
        if (__builtin_expect(name##_heap != NULL, 0)) free(name##_heap); \
    } while (0)

// ---- Forward declarations of stable GLib / GObject / GTK4 / GDK4 / GSK4 C ABI ----
typedef int gboolean;
typedef int gint;
typedef unsigned int guint;
typedef long gssize;
typedef void *gpointer;
typedef void (*GCallback)(void);
typedef void (*GClosureNotify)(gpointer data, void *closure);
typedef void (*GDestroyNotify)(gpointer data);
typedef gboolean (*GtkTickCallback)(gpointer widget, gpointer frame_clock, gpointer user_data);

extern gpointer g_object_ref(gpointer obj);
extern gpointer g_object_ref_sink(gpointer obj);
extern void g_object_unref(gpointer obj);
extern void g_object_set_data_full(gpointer obj, const char *key, gpointer data, GDestroyNotify destroy);
extern gpointer g_object_get_data(gpointer obj, const char *key);
extern unsigned long g_signal_connect_data(
    gpointer instance,
    const char *detailed_signal,
    GCallback c_handler,
    gpointer data,
    GClosureNotify destroy_data,
    int connect_flags
);
extern gboolean g_main_context_iteration(gpointer context, gboolean may_block);
extern gboolean g_main_context_pending(gpointer context);
extern void g_usleep(unsigned long microseconds);
extern void g_free(gpointer mem);
extern gboolean g_application_register(gpointer app, gpointer cancellable, void **error);
extern void g_application_hold(gpointer app);
extern void g_application_release(gpointer app);
extern char *g_file_get_path(gpointer file);

typedef void (*GAsyncReadyCallback)(gpointer source_object, gpointer res, gpointer user_data);

// Plain GTK4 Application, HeaderBar, MenuButton, FileDialog
extern gpointer gtk_application_new(const char *app_id, gint flags);
extern gpointer gtk_application_window_new(gpointer app);
extern void gtk_application_set_accels_for_action(gpointer app, const char *detailed_action, const char *const *accels);
extern void gtk_window_set_titlebar(gpointer win, gpointer titlebar);
extern gpointer gtk_header_bar_new(void);
extern void gtk_header_bar_pack_start(gpointer hb, gpointer child);
extern void gtk_header_bar_pack_end(gpointer hb, gpointer child);
extern void gtk_header_bar_set_title_widget(gpointer hb, gpointer widget);
extern gpointer gtk_menu_button_new(void);
extern void gtk_menu_button_set_icon_name(gpointer mb, const char *icon_name);
extern void gtk_menu_button_set_menu_model(gpointer mb, gpointer model);
extern gpointer gtk_file_dialog_new(void);
extern void gtk_file_dialog_set_title(gpointer dlg, const char *title);
extern void gtk_file_dialog_set_initial_name(gpointer dlg, const char *name);
extern void gtk_file_dialog_open(gpointer dlg, gpointer parent, gpointer cancellable, GAsyncReadyCallback cb, gpointer data);
extern gpointer gtk_file_dialog_open_finish(gpointer dlg, gpointer res, void **err);
extern void gtk_file_dialog_save(gpointer dlg, gpointer parent, gpointer cancellable, GAsyncReadyCallback cb, gpointer data);
extern gpointer gtk_file_dialog_save_finish(gpointer dlg, gpointer res, void **err);
extern void gtk_file_dialog_select_folder(gpointer dlg, gpointer parent, gpointer cancellable, GAsyncReadyCallback cb, gpointer data);
extern gpointer gtk_file_dialog_select_folder_finish(gpointer dlg, gpointer res, void **err);

// GtkDrawingArea + Cairo vector canvas (zero headers required; libcairo is already required by GTK4)
typedef void (*GtkDrawingAreaDrawFunc)(gpointer drawing_area, gpointer cr, int width, int height, gpointer user_data);
extern gpointer gtk_drawing_area_new(void);
extern void gtk_drawing_area_set_content_width(gpointer area, gint width);
extern void gtk_drawing_area_set_content_height(gpointer area, gint height);
extern void gtk_drawing_area_set_draw_func(gpointer area, GtkDrawingAreaDrawFunc func, gpointer user_data, GDestroyNotify destroy);
extern void cairo_set_source_rgba(gpointer cr, double red, double green, double blue, double alpha);
extern void cairo_set_line_width(gpointer cr, double width);
extern void cairo_set_line_cap(gpointer cr, int line_cap);
extern void cairo_new_sub_path(gpointer cr);
extern void cairo_close_path(gpointer cr);
extern void cairo_move_to(gpointer cr, double x, double y);
extern void cairo_line_to(gpointer cr, double x, double y);
extern void cairo_arc(gpointer cr, double xc, double yc, double radius, double angle1, double angle2);
extern void cairo_rectangle(gpointer cr, double x, double y, double width, double height);
extern void cairo_fill(gpointer cr);
extern void cairo_stroke(gpointer cr);
extern void cairo_paint(gpointer cr);

// GTK4 init & display
extern void gtk_init(void);
extern gpointer gdk_display_get_default(void);
extern int64_t gdk_frame_clock_get_frame_time(gpointer clock);

// GtkWidget
extern void gtk_widget_set_visible(gpointer w, gboolean visible);
extern gboolean gtk_widget_get_visible(gpointer w);
extern void gtk_widget_set_sensitive(gpointer w, gboolean sensitive);
extern void gtk_widget_add_css_class(gpointer w, const char *cls);
extern void gtk_widget_remove_css_class(gpointer w, const char *cls);
extern void gtk_widget_set_margin_top(gpointer w, gint margin);
extern void gtk_widget_set_margin_bottom(gpointer w, gint margin);
extern void gtk_widget_set_margin_start(gpointer w, gint margin);
extern void gtk_widget_set_margin_end(gpointer w, gint margin);
extern void gtk_widget_set_hexpand(gpointer w, gboolean expand);
extern void gtk_widget_set_vexpand(gpointer w, gboolean expand);
extern void gtk_widget_set_halign(gpointer w, gint align);
extern void gtk_widget_set_valign(gpointer w, gint align);
extern void gtk_widget_set_size_request(gpointer w, gint width, gint height);
extern void gtk_widget_set_tooltip_text(gpointer w, const char *text);
extern gint gtk_widget_get_width(gpointer w);
extern gint gtk_widget_get_height(gpointer w);
extern gboolean gtk_widget_get_mapped(gpointer w);
extern gpointer gtk_widget_get_first_child(gpointer w);
extern gpointer gtk_widget_get_next_sibling(gpointer w);
extern void gtk_widget_unparent(gpointer w);
extern void gtk_widget_queue_draw(gpointer w);
extern gpointer gtk_widget_get_native(gpointer w);
extern guint gtk_widget_add_tick_callback(gpointer w, GtkTickCallback cb, gpointer user_data, GDestroyNotify notify);
extern void gtk_widget_remove_tick_callback(gpointer w, guint id);

// GtkWindow
extern gpointer gtk_window_new(void);
extern void gtk_window_set_title(gpointer win, const char *title);
extern void gtk_window_set_default_size(gpointer win, gint width, gint height);
extern void gtk_window_set_resizable(gpointer win, gboolean resizable);
extern void gtk_window_set_child(gpointer win, gpointer child);
extern void gtk_window_present(gpointer win);
extern void gtk_window_close(gpointer win);

// GtkBox
extern gpointer gtk_box_new(gint orientation, gint spacing);
extern void gtk_box_append(gpointer box, gpointer child);
extern void gtk_box_remove(gpointer box, gpointer child);
extern void gtk_box_set_spacing(gpointer box, gint spacing);
extern void gtk_box_set_homogeneous(gpointer box, gboolean homogeneous);

// GtkLabel
extern gpointer gtk_label_new(const char *str);
extern void gtk_label_set_text(gpointer label, const char *str);
extern void gtk_label_set_xalign(gpointer label, float xalign);
extern void gtk_label_set_wrap(gpointer label, gboolean wrap);
extern void gtk_label_set_selectable(gpointer label, gboolean setting);
extern void gtk_label_set_ellipsize(gpointer label, gint mode);

// GtkButton / GtkToggleButton / GtkSwitch / GtkCheckButton
extern gpointer gtk_button_new(void);
extern gpointer gtk_button_new_with_label(const char *label);
extern void gtk_button_set_label(gpointer btn, const char *label);
extern void gtk_button_set_icon_name(gpointer btn, const char *icon_name);
extern void gtk_button_set_child(gpointer btn, gpointer child);
extern gpointer gtk_toggle_button_new_with_label(const char *label);
extern void gtk_toggle_button_set_active(gpointer btn, gboolean is_active);
extern gboolean gtk_toggle_button_get_active(gpointer btn);
extern gpointer gtk_switch_new(void);
extern void gtk_switch_set_active(gpointer sw, gboolean is_active);
extern gboolean gtk_switch_get_active(gpointer sw);
extern gpointer gtk_check_button_new_with_label(const char *label);
extern void gtk_check_button_set_active(gpointer btn, gboolean setting);
extern gboolean gtk_check_button_get_active(gpointer btn);

// GtkEntry / GtkSearchEntry / GtkEditable
extern gpointer gtk_entry_new(void);
extern void gtk_entry_set_placeholder_text(gpointer entry, const char *text);
extern gpointer gtk_search_entry_new(void);
extern void gtk_search_entry_set_placeholder_text(gpointer entry, const char *text);
extern const char *gtk_editable_get_text(gpointer editable);
extern void gtk_editable_set_text(gpointer editable, const char *text);

// GtkScale / GtkRange / GtkProgressBar / GtkImage / GtkSeparator / GtkScrolledWindow / GtkStack / GtkListBox
extern gpointer gtk_scale_new_with_range(gint orientation, double min, double max, double step);
extern void gtk_scale_set_draw_value(gpointer scale, gboolean draw_value);
extern void gtk_range_set_value(gpointer range, double value);
extern double gtk_range_get_value(gpointer range);
extern gpointer gtk_progress_bar_new(void);
extern void gtk_progress_bar_set_fraction(gpointer pbar, double fraction);
extern void gtk_progress_bar_set_show_text(gpointer pbar, gboolean show_text);
extern void gtk_progress_bar_set_text(gpointer pbar, const char *text);
extern gpointer gtk_image_new_from_icon_name(const char *icon_name);
extern void gtk_image_set_from_icon_name(gpointer img, const char *icon_name);
extern void gtk_image_set_pixel_size(gpointer img, gint size);
extern gpointer gtk_separator_new(gint orientation);
extern gpointer gtk_scrolled_window_new(void);
extern void gtk_scrolled_window_set_child(gpointer sw, gpointer child);
extern void gtk_scrolled_window_set_policy(gpointer sw, gint hpolicy, gint vpolicy);
extern void gtk_scrolled_window_set_min_content_height(gpointer sw, gint height);
extern gpointer gtk_stack_new(void);
extern void gtk_stack_add_named(gpointer stack, gpointer child, const char *name);
extern void gtk_stack_set_visible_child_name(gpointer stack, const char *name);
extern void gtk_stack_set_transition_type(gpointer stack, gint transition);
extern gpointer gtk_list_box_new(void);
extern void gtk_list_box_append(gpointer lb, gpointer child);
extern void gtk_list_box_remove(gpointer lb, gpointer child);
extern void gtk_list_box_set_selection_mode(gpointer lb, gint mode);
extern void gtk_list_box_select_row(gpointer lb, gpointer row);
extern gpointer gtk_list_box_get_row_at_index(gpointer lb, gint index);
extern gint gtk_list_box_row_get_index(gpointer row);

// CSS & Builder
extern gpointer gtk_css_provider_new(void);
extern void gtk_css_provider_load_from_string(gpointer provider, const char *css);
extern void gtk_style_context_add_provider_for_display(gpointer display, gpointer provider, guint priority);
extern gpointer gtk_builder_new_from_string(const char *str, gssize length);
extern gpointer gtk_builder_get_object(gpointer builder, const char *name);

// Virtualized GtkListView + GtkStringList + GtkSignalListItemFactory
extern gpointer gtk_string_list_new(const char *const *strings);
extern void gtk_string_list_splice(gpointer self, guint position, guint n_removals, const char *const *additions);
extern gpointer gtk_single_selection_new(gpointer model);
extern guint gtk_single_selection_get_selected(gpointer self);
extern void gtk_single_selection_set_selected(gpointer self, guint position);
extern gpointer gtk_signal_list_item_factory_new(void);
extern void gtk_list_item_set_child(gpointer item, gpointer child);
extern gpointer gtk_list_item_get_child(gpointer item);
extern guint gtk_list_item_get_position(gpointer item);
extern gpointer gtk_list_view_new(gpointer model, gpointer factory);
extern void gtk_list_view_set_single_click_activate(gpointer lv, gboolean single_click);

// Offscreen / live GSK screenshot capture
extern gpointer gtk_native_get_renderer(gpointer native);
extern gpointer gtk_widget_paintable_new(gpointer widget);
extern gpointer gtk_snapshot_new(void);
extern void gdk_paintable_snapshot(gpointer paintable, gpointer snapshot, double width, double height);
extern gpointer gtk_snapshot_free_to_node(gpointer snapshot);
extern gpointer gsk_renderer_render_texture(gpointer renderer, gpointer root, const void *viewport);
extern gpointer gsk_cairo_renderer_new(void);
extern gboolean gsk_renderer_realize_for_display(gpointer renderer, gpointer display, void **error);
extern void gsk_renderer_unrealize(gpointer renderer);
extern void gsk_render_node_unref(gpointer node);
extern gboolean gdk_texture_save_to_png(gpointer texture, const char *filename);

// ---- Signal trampolines (push into blood_gobj event queue) ----
static void on_clicked(gpointer widget, gpointer user_data) {
    (void)widget;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    blood_gobj_push_event(1u, slot, 0, 0, NULL, 0);
}

static void on_switch_active(gpointer sw, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t active = gtk_switch_get_active(sw) ? 1 : 0;
    blood_gobj_push_event(2u, slot, active, 0, NULL, 0);
}

static void on_toggle_toggled(gpointer btn, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t active = gtk_toggle_button_get_active(btn) ? 1 : 0;
    blood_gobj_push_event(2u, slot, active, 0, NULL, 0);
}

static void on_check_toggled(gpointer btn, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t active = gtk_check_button_get_active(btn) ? 1 : 0;
    blood_gobj_push_event(2u, slot, active, 0, NULL, 0);
}

static void on_editable_changed(gpointer editable, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    const char *txt = gtk_editable_get_text(editable);
    blood_gobj_push_event_cstr(3u, slot, 0, 0, txt != NULL ? txt : "");
}

static void on_range_value_changed(gpointer range, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    double val = gtk_range_get_value(range);
    int64_t bits = 0;
    memcpy(&bits, &val, sizeof(double));
    blood_gobj_push_event(4u, slot, bits, 0, NULL, 0);
}

static void on_listbox_row_selected(gpointer lb, gpointer row, gpointer user_data) {
    (void)lb;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t idx = row != NULL ? (int64_t)gtk_list_box_row_get_index(row) : -1;
    blood_gobj_push_event(5u, slot, idx, 0, NULL, 0);
}

static gboolean on_close_request(gpointer win, gpointer user_data) {
    (void)win;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    blood_gobj_push_event(7u, slot, 0, 0, NULL, 0);
    return 0; // allow window close
}

static gboolean on_frame_tick(gpointer widget, gpointer clock, gpointer user_data) {
    (void)widget;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t us = gdk_frame_clock_get_frame_time(clock);
    blood_gobj_push_event(10u, slot, us, 0, NULL, 0);
    return 1; // G_SOURCE_CONTINUE
}

// ---- Public Blood FFI functions ----
void blood_gtk_init(void) {
    gtk_init();
}

// Widget common ops
void blood_gtk_widget_set_visible(uint64_t w, int32_t vis) {
    if (w) gtk_widget_set_visible((gpointer)(uintptr_t)w, vis ? 1 : 0);
}

int32_t blood_gtk_widget_get_visible(uint64_t w) {
    return w ? (gtk_widget_get_visible((gpointer)(uintptr_t)w) ? 1 : 0) : 0;
}

void blood_gtk_widget_set_sensitive(uint64_t w, int32_t sens) {
    if (w) gtk_widget_set_sensitive((gpointer)(uintptr_t)w, sens ? 1 : 0);
}

void blood_gtk_widget_add_css_class(uint64_t w, const uint8_t *ptr, size_t len) {
    if (!w || len == 0) return;
    BLOOD_CSTR_ENTER(ptr, len, cls);
    gtk_widget_add_css_class((gpointer)(uintptr_t)w, cls);
    BLOOD_CSTR_EXIT(cls);
}

void blood_gtk_widget_remove_css_class(uint64_t w, const uint8_t *ptr, size_t len) {
    if (!w || len == 0) return;
    BLOOD_CSTR_ENTER(ptr, len, cls);
    gtk_widget_remove_css_class((gpointer)(uintptr_t)w, cls);
    BLOOD_CSTR_EXIT(cls);
}

void blood_gtk_widget_set_margins(uint64_t w, int32_t top, int32_t bottom, int32_t start, int32_t end) {
    if (!w) return;
    gpointer p = (gpointer)(uintptr_t)w;
    gtk_widget_set_margin_top(p, top);
    gtk_widget_set_margin_bottom(p, bottom);
    gtk_widget_set_margin_start(p, start);
    gtk_widget_set_margin_end(p, end);
}

void blood_gtk_widget_set_expand(uint64_t w, int32_t hexpand, int32_t vexpand) {
    if (!w) return;
    gpointer p = (gpointer)(uintptr_t)w;
    gtk_widget_set_hexpand(p, hexpand ? 1 : 0);
    gtk_widget_set_vexpand(p, vexpand ? 1 : 0);
}

void blood_gtk_widget_set_align(uint64_t w, int32_t halign, int32_t valign) {
    if (!w) return;
    gpointer p = (gpointer)(uintptr_t)w;
    gtk_widget_set_halign(p, halign);
    gtk_widget_set_valign(p, valign);
}

void blood_gtk_widget_set_size_request(uint64_t w, int32_t width, int32_t height) {
    if (w) gtk_widget_set_size_request((gpointer)(uintptr_t)w, width, height);
}

void blood_gtk_widget_set_tooltip(uint64_t w, const uint8_t *ptr, size_t len) {
    if (!w) return;
    if (len == 0) {
        gtk_widget_set_tooltip_text((gpointer)(uintptr_t)w, NULL);
        return;
    }
    BLOOD_CSTR_ENTER(ptr, len, tip);
    gtk_widget_set_tooltip_text((gpointer)(uintptr_t)w, tip);
    BLOOD_CSTR_EXIT(tip);
}

int32_t blood_gtk_widget_get_width(uint64_t w) {
    return w ? gtk_widget_get_width((gpointer)(uintptr_t)w) : 0;
}

int32_t blood_gtk_widget_get_height(uint64_t w) {
    return w ? gtk_widget_get_height((gpointer)(uintptr_t)w) : 0;
}

void blood_gtk_widget_unparent(uint64_t w) {
    if (w) gtk_widget_unparent((gpointer)(uintptr_t)w);
}

uint32_t blood_gtk_widget_add_tick(uint64_t w, uint32_t slot) {
    if (!w) return 0;
    return (uint32_t)gtk_widget_add_tick_callback(
        (gpointer)(uintptr_t)w, on_frame_tick, (gpointer)(uintptr_t)slot, NULL
    );
}

void blood_gtk_widget_remove_tick(uint64_t w, uint32_t tick_id) {
    if (w && tick_id) gtk_widget_remove_tick_callback((gpointer)(uintptr_t)w, tick_id);
}

// Window
uint64_t blood_gtk_window_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_window_new());
}

void blood_gtk_window_set_title(uint64_t win, const uint8_t *ptr, size_t len) {
    if (!win) return;
    BLOOD_CSTR_ENTER(ptr, len, title);
    gtk_window_set_title((gpointer)(uintptr_t)win, title);
    BLOOD_CSTR_EXIT(title);
}

void blood_gtk_window_set_default_size(uint64_t win, int32_t w, int32_t h) {
    if (win) gtk_window_set_default_size((gpointer)(uintptr_t)win, w, h);
}

void blood_gtk_window_set_resizable(uint64_t win, int32_t resizable) {
    if (win) gtk_window_set_resizable((gpointer)(uintptr_t)win, resizable ? 1 : 0);
}

void blood_gtk_window_set_child(uint64_t win, uint64_t child) {
    if (win) gtk_window_set_child((gpointer)(uintptr_t)win, (gpointer)(uintptr_t)child);
}

void blood_gtk_window_present(uint64_t win) {
    if (win) gtk_window_present((gpointer)(uintptr_t)win);
}

void blood_gtk_window_close(uint64_t win) {
    if (win) gtk_window_close((gpointer)(uintptr_t)win);
}

uint64_t blood_gtk_window_connect_close(uint64_t win, uint32_t slot) {
    if (!win) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)win, "close-request",
        (GCallback)on_close_request, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// Box
uint64_t blood_gtk_box_new(int32_t orientation, int32_t spacing) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_box_new(orientation, spacing));
}

void blood_gtk_box_append(uint64_t box, uint64_t child) {
    if (box && child) gtk_box_append((gpointer)(uintptr_t)box, (gpointer)(uintptr_t)child);
}

void blood_gtk_box_remove(uint64_t box, uint64_t child) {
    if (box && child) gtk_box_remove((gpointer)(uintptr_t)box, (gpointer)(uintptr_t)child);
}

void blood_gtk_box_set_spacing(uint64_t box, int32_t spacing) {
    if (box) gtk_box_set_spacing((gpointer)(uintptr_t)box, spacing);
}

void blood_gtk_box_set_homogeneous(uint64_t box, int32_t homo) {
    if (box) gtk_box_set_homogeneous((gpointer)(uintptr_t)box, homo ? 1 : 0);
}

void blood_gtk_box_clear(uint64_t box) {
    if (!box) return;
    gpointer b = (gpointer)(uintptr_t)box;
    gpointer child = gtk_widget_get_first_child(b);
    while (child != NULL) {
        gpointer next = gtk_widget_get_next_sibling(child);
        gtk_box_remove(b, child);
        child = next;
    }
}

// Label
uint64_t blood_gtk_label_new(const uint8_t *ptr, size_t len) {
    BLOOD_CSTR_ENTER(ptr, len, text);
    gpointer w = gtk_label_new(text);
    BLOOD_CSTR_EXIT(text);
    return (uint64_t)(uintptr_t)g_object_ref_sink(w);
}

void blood_gtk_label_set_text(uint64_t lbl, const uint8_t *ptr, size_t len) {
    if (!lbl) return;
    BLOOD_CSTR_ENTER(ptr, len, text);
    gtk_label_set_text((gpointer)(uintptr_t)lbl, text);
    BLOOD_CSTR_EXIT(text);
}

void blood_gtk_label_set_xalign(uint64_t lbl, float xalign) {
    if (lbl) gtk_label_set_xalign((gpointer)(uintptr_t)lbl, xalign);
}

void blood_gtk_label_set_wrap(uint64_t lbl, int32_t wrap) {
    if (lbl) gtk_label_set_wrap((gpointer)(uintptr_t)lbl, wrap ? 1 : 0);
}

void blood_gtk_label_set_selectable(uint64_t lbl, int32_t sel) {
    if (lbl) gtk_label_set_selectable((gpointer)(uintptr_t)lbl, sel ? 1 : 0);
}

void blood_gtk_label_set_ellipsize(uint64_t lbl, int32_t mode) {
    if (lbl) gtk_label_set_ellipsize((gpointer)(uintptr_t)lbl, mode);
}

// Button
uint64_t blood_gtk_button_new(const uint8_t *ptr, size_t len) {
    gpointer w = NULL;
    if (len == 0) {
        w = gtk_button_new();
    } else {
        BLOOD_CSTR_ENTER(ptr, len, text);
        w = gtk_button_new_with_label(text);
        BLOOD_CSTR_EXIT(text);
    }
    return (uint64_t)(uintptr_t)g_object_ref_sink(w);
}

void blood_gtk_button_set_label(uint64_t btn, const uint8_t *ptr, size_t len) {
    if (!btn) return;
    BLOOD_CSTR_ENTER(ptr, len, text);
    gtk_button_set_label((gpointer)(uintptr_t)btn, text);
    BLOOD_CSTR_EXIT(text);
}

void blood_gtk_button_set_icon_name(uint64_t btn, const uint8_t *ptr, size_t len) {
    if (!btn) return;
    BLOOD_CSTR_ENTER(ptr, len, icon);
    gtk_button_set_icon_name((gpointer)(uintptr_t)btn, icon);
    BLOOD_CSTR_EXIT(icon);
}

void blood_gtk_button_set_child(uint64_t btn, uint64_t child) {
    if (btn) gtk_button_set_child((gpointer)(uintptr_t)btn, (gpointer)(uintptr_t)child);
}

uint64_t blood_gtk_button_connect_clicked(uint64_t btn, uint32_t slot) {
    if (!btn) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)btn, "clicked",
        (GCallback)on_clicked, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// ToggleButton
uint64_t blood_gtk_toggle_button_new(const uint8_t *ptr, size_t len) {
    BLOOD_CSTR_ENTER(ptr, len, text);
    gpointer w = gtk_toggle_button_new_with_label(text);
    BLOOD_CSTR_EXIT(text);
    return (uint64_t)(uintptr_t)g_object_ref_sink(w);
}

void blood_gtk_toggle_button_set_active(uint64_t btn, int32_t active) {
    if (btn) gtk_toggle_button_set_active((gpointer)(uintptr_t)btn, active ? 1 : 0);
}

uint64_t blood_gtk_toggle_button_connect_toggled(uint64_t btn, uint32_t slot) {
    if (!btn) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)btn, "toggled",
        (GCallback)on_toggle_toggled, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// Switch
uint64_t blood_gtk_switch_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_switch_new());
}

void blood_gtk_switch_set_active(uint64_t sw, int32_t active) {
    if (sw) gtk_switch_set_active((gpointer)(uintptr_t)sw, active ? 1 : 0);
}

uint64_t blood_gtk_switch_connect_active(uint64_t sw, uint32_t slot) {
    if (!sw) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)sw, "notify::active",
        (GCallback)on_switch_active, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// CheckButton
uint64_t blood_gtk_check_button_new(const uint8_t *ptr, size_t len) {
    BLOOD_CSTR_ENTER(ptr, len, text);
    gpointer w = gtk_check_button_new_with_label(text);
    BLOOD_CSTR_EXIT(text);
    return (uint64_t)(uintptr_t)g_object_ref_sink(w);
}

void blood_gtk_check_button_set_active(uint64_t btn, int32_t active) {
    if (btn) gtk_check_button_set_active((gpointer)(uintptr_t)btn, active ? 1 : 0);
}

uint64_t blood_gtk_check_button_connect_toggled(uint64_t btn, uint32_t slot) {
    if (!btn) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)btn, "toggled",
        (GCallback)on_check_toggled, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// Entry & SearchEntry
uint64_t blood_gtk_entry_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_entry_new());
}

void blood_gtk_entry_set_placeholder(uint64_t entry, const uint8_t *ptr, size_t len) {
    if (!entry) return;
    BLOOD_CSTR_ENTER(ptr, len, text);
    gtk_entry_set_placeholder_text((gpointer)(uintptr_t)entry, text);
    BLOOD_CSTR_EXIT(text);
}

uint64_t blood_gtk_search_entry_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_search_entry_new());
}

void blood_gtk_search_entry_set_placeholder(uint64_t entry, const uint8_t *ptr, size_t len) {
    if (!entry) return;
    BLOOD_CSTR_ENTER(ptr, len, text);
    gtk_search_entry_set_placeholder_text((gpointer)(uintptr_t)entry, text);
    BLOOD_CSTR_EXIT(text);
}

void blood_gtk_editable_set_text(uint64_t ed, const uint8_t *ptr, size_t len) {
    if (!ed) return;
    BLOOD_CSTR_ENTER(ptr, len, text);
    const char *cur = gtk_editable_get_text((gpointer)(uintptr_t)ed);
    if (cur == NULL || strcmp(cur, text) != 0) {
        gtk_editable_set_text((gpointer)(uintptr_t)ed, text);
    }
    BLOOD_CSTR_EXIT(text);
}

uint64_t blood_gtk_editable_connect_changed(uint64_t ed, uint32_t slot) {
    if (!ed) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)ed, "changed",
        (GCallback)on_editable_changed, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_gtk_search_entry_connect_changed(uint64_t ed, uint32_t slot) {
    if (!ed) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)ed, "search-changed",
        (GCallback)on_editable_changed, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// Scale, ProgressBar, Image, Separator, ScrolledWindow, Stack, ListBox
uint64_t blood_gtk_scale_new(int32_t orientation, double min, double max, double step) {
    gpointer w = gtk_scale_new_with_range(orientation, min, max, step);
    return (uint64_t)(uintptr_t)g_object_ref_sink(w);
}

void blood_gtk_scale_set_value(uint64_t scale, double val) {
    if (scale) gtk_range_set_value((gpointer)(uintptr_t)scale, val);
}

void blood_gtk_scale_set_draw_value(uint64_t scale, int32_t draw) {
    if (scale) gtk_scale_set_draw_value((gpointer)(uintptr_t)scale, draw ? 1 : 0);
}

uint64_t blood_gtk_scale_connect_changed(uint64_t scale, uint32_t slot) {
    if (!scale) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)scale, "value-changed",
        (GCallback)on_range_value_changed, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_gtk_progress_bar_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_progress_bar_new());
}

void blood_gtk_progress_bar_set_fraction(uint64_t pbar, double frac) {
    if (pbar) gtk_progress_bar_set_fraction((gpointer)(uintptr_t)pbar, frac);
}

void blood_gtk_progress_bar_set_text(uint64_t pbar, const uint8_t *ptr, size_t len) {
    if (!pbar) return;
    if (len == 0) {
        gtk_progress_bar_set_show_text((gpointer)(uintptr_t)pbar, 0);
        return;
    }
    BLOOD_CSTR_ENTER(ptr, len, text);
    gtk_progress_bar_set_show_text((gpointer)(uintptr_t)pbar, 1);
    gtk_progress_bar_set_text((gpointer)(uintptr_t)pbar, text);
    BLOOD_CSTR_EXIT(text);
}

uint64_t blood_gtk_image_new_icon(const uint8_t *ptr, size_t len, int32_t pixel_size) {
    BLOOD_CSTR_ENTER(ptr, len, icon);
    gpointer w = gtk_image_new_from_icon_name(icon);
    BLOOD_CSTR_EXIT(icon);
    if (pixel_size > 0) gtk_image_set_pixel_size(w, pixel_size);
    return (uint64_t)(uintptr_t)g_object_ref_sink(w);
}

void blood_gtk_image_set_icon(uint64_t img, const uint8_t *ptr, size_t len, int32_t pixel_size) {
    if (!img) return;
    BLOOD_CSTR_ENTER(ptr, len, icon);
    gtk_image_set_from_icon_name((gpointer)(uintptr_t)img, icon);
    BLOOD_CSTR_EXIT(icon);
    if (pixel_size > 0) gtk_image_set_pixel_size((gpointer)(uintptr_t)img, pixel_size);
}

uint64_t blood_gtk_separator_new(int32_t orientation) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_separator_new(orientation));
}

uint64_t blood_gtk_scrolled_window_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_scrolled_window_new());
}

void blood_gtk_scrolled_window_set_child(uint64_t sw, uint64_t child) {
    if (sw) gtk_scrolled_window_set_child((gpointer)(uintptr_t)sw, (gpointer)(uintptr_t)child);
}

void blood_gtk_scrolled_window_set_policy(uint64_t sw, int32_t hp, int32_t vp) {
    if (sw) gtk_scrolled_window_set_policy((gpointer)(uintptr_t)sw, hp, vp);
}

void blood_gtk_scrolled_window_set_min_height(uint64_t sw, int32_t h) {
    if (sw) gtk_scrolled_window_set_min_content_height((gpointer)(uintptr_t)sw, h);
}

uint64_t blood_gtk_stack_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_stack_new());
}

void blood_gtk_stack_add_named(uint64_t stack, uint64_t child, const uint8_t *ptr, size_t len) {
    if (!stack || !child) return;
    BLOOD_CSTR_ENTER(ptr, len, name);
    gtk_stack_add_named((gpointer)(uintptr_t)stack, (gpointer)(uintptr_t)child, name);
    BLOOD_CSTR_EXIT(name);
}

void blood_gtk_stack_set_visible(uint64_t stack, const uint8_t *ptr, size_t len) {
    if (!stack) return;
    BLOOD_CSTR_ENTER(ptr, len, name);
    gtk_stack_set_visible_child_name((gpointer)(uintptr_t)stack, name);
    BLOOD_CSTR_EXIT(name);
}

void blood_gtk_stack_set_transition(uint64_t stack, int32_t transition_type) {
    if (stack) gtk_stack_set_transition_type((gpointer)(uintptr_t)stack, transition_type);
}

uint64_t blood_gtk_listbox_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_list_box_new());
}

void blood_gtk_listbox_append(uint64_t lb, uint64_t child) {
    if (lb && child) gtk_list_box_append((gpointer)(uintptr_t)lb, (gpointer)(uintptr_t)child);
}

void blood_gtk_listbox_clear(uint64_t lb) {
    if (!lb) return;
    gpointer p = (gpointer)(uintptr_t)lb;
    gpointer child = gtk_widget_get_first_child(p);
    while (child != NULL) {
        gpointer next = gtk_widget_get_next_sibling(child);
        gtk_list_box_remove(p, child);
        child = next;
    }
}

void blood_gtk_listbox_set_selection_mode(uint64_t lb, int32_t mode) {
    if (lb) gtk_list_box_set_selection_mode((gpointer)(uintptr_t)lb, mode);
}

void blood_gtk_listbox_select_index(uint64_t lb, int32_t idx) {
    if (!lb) return;
    gpointer row = gtk_list_box_get_row_at_index((gpointer)(uintptr_t)lb, idx);
    if (row) gtk_list_box_select_row((gpointer)(uintptr_t)lb, row);
}

uint64_t blood_gtk_listbox_connect_selected(uint64_t lb, uint32_t slot) {
    if (!lb) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)lb, "row-selected",
        (GCallback)on_listbox_row_selected, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// CSS & Builder
void blood_gtk_apply_css(const uint8_t *ptr, size_t len) {
    if (len == 0) return;
    gpointer display = gdk_display_get_default();
    if (!display) return;
    BLOOD_CSTR_ENTER(ptr, len, css);
    gpointer prov = gtk_css_provider_new();
    gtk_css_provider_load_from_string(prov, css);
    gtk_style_context_add_provider_for_display(display, prov, 600u);
    g_object_unref(prov);
    BLOOD_CSTR_EXIT(css);
}

uint64_t blood_gtk_builder_from_string(const uint8_t *ptr, size_t len) {
    if (len == 0) return 0;
    gpointer b = gtk_builder_new_from_string((const char *)ptr, (gssize)len);
    return b ? (uint64_t)(uintptr_t)b : 0;
}

uint64_t blood_gtk_builder_get_object(uint64_t builder, const uint8_t *ptr, size_t len) {
    if (!builder || len == 0) return 0;
    BLOOD_CSTR_ENTER(ptr, len, name);
    gpointer obj = gtk_builder_get_object((gpointer)(uintptr_t)builder, name);
    BLOOD_CSTR_EXIT(name);
    if (!obj) return 0;
    return (uint64_t)(uintptr_t)g_object_ref(obj);
}

// ---- High-Speed Zero-GObject Virtualized GtkListView (custom GListModel + flat C arena) ----
// Implements GListModel directly (GType registered once) with O(1) g_list_model_items_changed.
// Zero GtkStringObject GObjects are allocated for offscreen rows; only the ~15-30 visible
// viewport rows obtain a lightweight 24-byte GObject token from get_item().
typedef unsigned long BloodGType;
typedef void (*BloodGClassInitFunc)(gpointer g_class, gpointer class_data);
typedef void (*BloodGInstanceInitFunc)(gpointer instance, gpointer g_class);
typedef void (*BloodGInterfaceInitFunc)(gpointer g_iface, gpointer iface_data);

typedef struct {
    BloodGType g_type;
    BloodGType g_instance_type;
} BloodGTypeInterface;

typedef struct {
    BloodGTypeInterface g_iface;
    BloodGType (*get_item_type)(gpointer list);
    guint (*get_n_items)(gpointer list);
    gpointer (*get_item)(gpointer list, guint position);
} BloodGListModelInterface;

_Static_assert(sizeof(BloodGListModelInterface) == 40, "GListModelInterface ABI size mismatch");

typedef struct {
    BloodGInterfaceInitFunc interface_init;
    void *interface_finalize;
    gpointer interface_data;
} BloodGInterfaceInfo;

_Static_assert(sizeof(BloodGInterfaceInfo) == 24, "GInterfaceInfo ABI size mismatch");

typedef struct {
    uint8_t parent_instance[24]; // sizeof(GObject) == 24 on LP64
    uint32_t row_count;
} BloodVListModel;

extern BloodGType g_list_model_get_type(void);
extern void g_list_model_items_changed(gpointer list, guint position, guint removed, guint added);
extern BloodGType g_type_register_static_simple(
    BloodGType parent_type,
    const char *type_name,
    guint class_size,
    BloodGClassInitFunc class_init,
    guint instance_size,
    BloodGInstanceInitFunc instance_init,
    int flags
);
extern void g_type_add_interface_static(
    BloodGType instance_type,
    BloodGType interface_type,
    const BloodGInterfaceInfo *info
);
extern gpointer g_object_new(BloodGType object_type, const char *first_property_name, ...);

static BloodGType blood_vlist_model_get_item_type(gpointer list) {
    (void)list;
    return (BloodGType)80UL; // G_TYPE_OBJECT
}

static guint blood_vlist_model_get_n_items(gpointer list) {
    BloodVListModel *self = (BloodVListModel *)list;
    return self ? (guint)self->row_count : 0u;
}

static gpointer blood_vlist_model_get_item(gpointer list, guint position) {
    BloodVListModel *self = (BloodVListModel *)list;
    if (!self || position >= self->row_count) return NULL;
    return g_object_new((BloodGType)80UL, NULL);
}

static void blood_vlist_model_iface_init(gpointer g_iface, gpointer iface_data) {
    (void)iface_data;
    BloodGListModelInterface *iface = (BloodGListModelInterface *)g_iface;
    iface->get_item_type = blood_vlist_model_get_item_type;
    iface->get_n_items = blood_vlist_model_get_n_items;
    iface->get_item = blood_vlist_model_get_item;
}

static BloodGType blood_vlist_model_get_type(void) {
    static BloodGType s_type = 0UL;
    if (__builtin_expect(s_type == 0UL, 0)) {
        BloodGType t = g_type_register_static_simple(
            (BloodGType)80UL, // G_TYPE_OBJECT
            "BloodVListModel",
            136u, // sizeof(GObjectClass)
            NULL,
            (guint)sizeof(BloodVListModel),
            NULL,
            0
        );
        BloodGInterfaceInfo info = {
            .interface_init = blood_vlist_model_iface_init,
            .interface_finalize = NULL,
            .interface_data = NULL,
        };
        g_type_add_interface_static(t, g_list_model_get_type(), &info);
        s_type = t;
    }
    return s_type;
}

typedef struct {
    BloodVListModel *model;
    gpointer selection;
    uint32_t row_count;
    uint32_t row_cap;
    uint32_t *offsets;
    uint32_t *lengths;
    char *arena;
    size_t arena_len;
    size_t arena_cap;
    gpointer *bound_items;
    uint32_t bound_count;
    uint32_t bound_cap;
    uint32_t slot;
} BloodVListState;

static void vlist_state_free(gpointer data) {
    BloodVListState *st = (BloodVListState *)data;
    if (!st) return;
    free(st->bound_items);
    free(st->offsets);
    free(st->lengths);
    free(st->arena);
    free(st);
}

static void on_vlist_setup(gpointer factory, gpointer item, gpointer user_data) {
    (void)factory;
    (void)user_data;
    gpointer row = gtk_box_new(0, 12); // HORIZONTAL
    gtk_widget_set_margin_top(row, 6);
    gtk_widget_set_margin_bottom(row, 6);
    gtk_widget_set_margin_start(row, 12);
    gtk_widget_set_margin_end(row, 12);

    gpointer badge = gtk_label_new("");
    gtk_widget_add_css_class(badge, "blood-badge");
    gtk_widget_set_valign(badge, 3); // CENTER
    gtk_box_append(row, badge);

    gpointer text_col = gtk_box_new(1, 2); // VERTICAL
    gtk_widget_set_hexpand(text_col, 1);
    gpointer title = gtk_label_new("");
    gtk_label_set_xalign(title, 0.0f);
    gtk_label_set_ellipsize(title, 3); // PANGO_ELLIPSIZE_END
    gtk_widget_add_css_class(title, "heading");
    gpointer sub = gtk_label_new("");
    gtk_label_set_xalign(sub, 0.0f);
    gtk_label_set_ellipsize(sub, 3);
    gtk_widget_add_css_class(sub, "dim-label");
    gtk_widget_add_css_class(sub, "caption");
    gtk_box_append(text_col, title);
    gtk_box_append(text_col, sub);
    gtk_box_append(row, text_col);

    g_object_set_data_full(row, "b_badge", badge, NULL);
    g_object_set_data_full(row, "b_title", title, NULL);
    g_object_set_data_full(row, "b_sub", sub, NULL);

    gtk_list_item_set_child(item, row);
}

static void blood_vlist_update_item(BloodVListState *st, gpointer item) {
    gpointer row = gtk_list_item_get_child(item);
    if (!st || !row) return;
    guint pos = gtk_list_item_get_position(item);
    if (pos >= st->row_count) return;

    const char *base = st->arena + st->offsets[pos];
    uint32_t total = st->lengths[pos];
    char tmp[512];
    size_t n = total < sizeof(tmp) - 1 ? (size_t)total : sizeof(tmp) - 1;
    memcpy(tmp, base, n);
    tmp[n] = '\0';

    char *p1 = (char *)memchr(tmp, '\t', n);
    const char *s_badge = "";
    const char *s_title = tmp;
    const char *s_sub = "";
    if (p1 != NULL) {
        *p1 = '\0';
        s_badge = tmp;
        s_title = p1 + 1;
        size_t rem = (size_t)((tmp + n) - (p1 + 1));
        char *p2 = (char *)memchr(s_title, '\t', rem);
        if (p2 != NULL) {
            *p2 = '\0';
            s_sub = p2 + 1;
        }
    }

    gpointer badge = g_object_get_data(row, "b_badge");
    gpointer title = g_object_get_data(row, "b_title");
    gpointer sub = g_object_get_data(row, "b_sub");
    if (badge) {
        gtk_label_set_text(badge, s_badge);
        gtk_widget_set_visible(badge, s_badge[0] != '\0');
    }
    if (title) gtk_label_set_text(title, s_title);
    if (sub) {
        gtk_label_set_text(sub, s_sub);
        gtk_widget_set_visible(sub, s_sub[0] != '\0');
    }
}

static void on_vlist_bind(gpointer factory, gpointer item, gpointer user_data) {
    (void)factory;
    BloodVListState *st = (BloodVListState *)user_data;
    if (!st || !item) return;
    bool found = false;
    for (uint32_t i = 0; i < st->bound_count; ++i) {
        if (st->bound_items[i] == item) {
            found = true;
            break;
        }
    }
    if (!found) {
        if (st->bound_count >= st->bound_cap) {
            uint32_t ncap = st->bound_cap ? st->bound_cap * 2u : 64u;
            gpointer *grown = (gpointer *)realloc(st->bound_items, (size_t)ncap * sizeof(gpointer));
            if (grown) {
                st->bound_items = grown;
                st->bound_cap = ncap;
            }
        }
        if (st->bound_count < st->bound_cap) {
            st->bound_items[st->bound_count++] = item;
        }
    }
    blood_vlist_update_item(st, item);
}

static void on_vlist_unbind(gpointer factory, gpointer item, gpointer user_data) {
    (void)factory;
    BloodVListState *st = (BloodVListState *)user_data;
    if (!st || !item) return;
    for (uint32_t i = 0; i < st->bound_count; ++i) {
        if (st->bound_items[i] == item) {
            st->bound_items[i] = st->bound_items[--st->bound_count];
            return;
        }
    }
}

static void on_vlist_activate(gpointer lv, guint pos, gpointer user_data) {
    (void)lv;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    blood_gobj_push_event(11u, slot, (int64_t)pos, 0, NULL, 0);
}

uint64_t blood_gtk_vlist_new(uint32_t slot) {
    BloodVListModel *model = (BloodVListModel *)g_object_new(blood_vlist_model_get_type(), NULL);
    model->row_count = 0;
    gpointer sel = gtk_single_selection_new((gpointer)model);
    gpointer fac = gtk_signal_list_item_factory_new();
    BloodVListState *st = (BloodVListState *)calloc(1, sizeof(BloodVListState));
    st->model = model;
    st->selection = sel;
    st->slot = slot;

    g_signal_connect_data(fac, "setup", (GCallback)on_vlist_setup, st, NULL, 0);
    g_signal_connect_data(fac, "bind", (GCallback)on_vlist_bind, st, NULL, 0);
    g_signal_connect_data(fac, "unbind", (GCallback)on_vlist_unbind, st, NULL, 0);

    gpointer lv = gtk_list_view_new(sel, fac);
    gtk_list_view_set_single_click_activate(lv, 1);
    g_object_set_data_full(lv, "blood_vlist_state", st, vlist_state_free);
    g_signal_connect_data(lv, "activate", (GCallback)on_vlist_activate, (gpointer)(uintptr_t)slot, NULL, 0);
    return (uint64_t)(uintptr_t)g_object_ref_sink(lv);
}

// Replace all virtualized rows from a single newline-delimited UTF-8 buffer in Blood.
// Uses glibc AVX2 memchr line indexing + tail-delta g_list_model_items_changed + in-place
// visible-item rebind (zero widget teardown and zero O(N) GtkSingleSelection scans!).
void blood_gtk_vlist_set_rows(uint64_t lv_u64, const uint8_t *bytes, size_t bytes_len) {
    if (!lv_u64) return;
    gpointer lv = (gpointer)(uintptr_t)lv_u64;
    BloodVListState *st = (BloodVListState *)g_object_get_data(lv, "blood_vlist_state");
    if (!st) return;

    uint32_t old_count = st->row_count;
    if (bytes == NULL || bytes_len == 0) {
        st->row_count = 0;
        st->arena_len = 0;
        st->model->row_count = 0;
        if (old_count > 0) {
            g_list_model_items_changed(st->model, 0, old_count, 0);
        }
        return;
    }

    if (bytes_len + 1 > st->arena_cap) {
        size_t new_cap = bytes_len + 1;
        char *grown = (char *)realloc(st->arena, new_cap);
        if (!grown) return;
        st->arena = grown;
        st->arena_cap = new_cap;
    }
    memcpy(st->arena, bytes, bytes_len);
    st->arena[bytes_len] = '\0';
    st->arena_len = bytes_len;

    // Single-pass AVX2 memchr line indexing with capacity reuse
    uint32_t est = (uint32_t)(bytes_len / 64 + 64);
    if (est > st->row_cap) {
        uint32_t *new_off = (uint32_t *)realloc(st->offsets, (size_t)est * sizeof(uint32_t));
        uint32_t *new_len = (uint32_t *)realloc(st->lengths, (size_t)est * sizeof(uint32_t));
        if (!new_off || !new_len) {
            if (new_off) st->offsets = new_off;
            if (new_len) st->lengths = new_len;
            return;
        }
        st->offsets = new_off;
        st->lengths = new_len;
        st->row_cap = est;
    }

    uint32_t count = 0;
    const char *base = st->arena;
    const char *p = base;
    const char *end = base + bytes_len;
    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        size_t line_len = nl != NULL ? (size_t)(nl - p) : (size_t)(end - p);
        if (__builtin_expect(count >= st->row_cap, 0)) {
            uint32_t next_cap = st->row_cap ? st->row_cap * 2u : 1024u;
            uint32_t *new_off = (uint32_t *)realloc(st->offsets, (size_t)next_cap * sizeof(uint32_t));
            uint32_t *new_len = (uint32_t *)realloc(st->lengths, (size_t)next_cap * sizeof(uint32_t));
            if (!new_off || !new_len) {
                if (new_off) st->offsets = new_off;
                if (new_len) st->lengths = new_len;
                break;
            }
            st->offsets = new_off;
            st->lengths = new_len;
            st->row_cap = next_cap;
        }
        st->offsets[count] = (uint32_t)(p - base);
        st->lengths[count] = (uint32_t)line_len;
        count++;
        p = nl != NULL ? (nl + 1) : end;
    }

    st->row_count = count;
    st->model->row_count = count;

    // Update virtual list length via O(1) tail delta so GTK preserves bound GtkListItem widgets,
    // then refresh every currently bound viewport item in-place with zero widget teardown!
    if (old_count == 0) {
        g_list_model_items_changed(st->model, 0, 0, count);
    } else if (count > old_count) {
        g_list_model_items_changed(st->model, old_count, 0, count - old_count);
    } else if (old_count > count) {
        g_list_model_items_changed(st->model, count, old_count - count, 0);
    }
    for (uint32_t i = 0; i < st->bound_count; ++i) {
        blood_vlist_update_item(st, st->bound_items[i]);
    }
}

// ---- Real GSK Widget Screenshot Capture ----
// Renders a live realized GTK4/Adwaita window or widget into a crisp PNG file.
int32_t blood_gtk_screenshot_widget(uint64_t widget_u64, const uint8_t *path_ptr, size_t path_len) {
    if (!widget_u64 || path_len == 0) return -1;
    gpointer widget = (gpointer)(uintptr_t)widget_u64;

    // Pump GLib/GTK main context until mapped and allocated (up to ~1.5s).
    for (int i = 0; i < 150; ++i) {
        while (g_main_context_pending(NULL)) {
            g_main_context_iteration(NULL, 0);
        }
        if (gtk_widget_get_mapped(widget) && gtk_widget_get_width(widget) > 0 && gtk_widget_get_height(widget) > 0) {
            if (i >= 15) break; // let animations/CSS/fonts settle for a few frames
        }
        g_usleep(10000UL); // 10ms
    }

    int w = gtk_widget_get_width(widget);
    int h = gtk_widget_get_height(widget);
    if (w <= 0 || h <= 0) return -2;

    gpointer paintable = gtk_widget_paintable_new(widget);
    if (!paintable) return -3;

    gpointer snapshot = gtk_snapshot_new();
    gdk_paintable_snapshot(paintable, snapshot, (double)w, (double)h);
    gpointer node = gtk_snapshot_free_to_node(snapshot);
    g_object_unref(paintable);
    if (!node) return -4;

    gpointer native = gtk_widget_get_native(widget);
    gpointer renderer = native ? gtk_native_get_renderer(native) : NULL;
    gpointer temp_renderer = NULL;
    if (!renderer) {
        temp_renderer = gsk_cairo_renderer_new();
        gpointer disp = gdk_display_get_default();
        if (!temp_renderer || !gsk_renderer_realize_for_display(temp_renderer, disp, NULL)) {
            if (temp_renderer) g_object_unref(temp_renderer);
            gsk_render_node_unref(node);
            return -5;
        }
        renderer = temp_renderer;
    }

    gpointer tex = gsk_renderer_render_texture(renderer, node, NULL);
    gsk_render_node_unref(node);
    if (temp_renderer) {
        gsk_renderer_unrealize(temp_renderer);
        g_object_unref(temp_renderer);
    }
    if (!tex) return -6;

    BLOOD_CSTR_ENTER(path_ptr, path_len, path_cstr);
    gboolean ok = gdk_texture_save_to_png(tex, path_cstr);
    BLOOD_CSTR_EXIT(path_cstr);
    g_object_unref(tex);
    return ok ? 0 : -7;
}

// ---- Plain GTK4 Application, HeaderBar, MenuButton, Shortcuts ----
uint64_t blood_gtk_app_new(const uint8_t *id_ptr, size_t id_len, int32_t flags) {
    gtk_init();
    BLOOD_CSTR_ENTER(id_ptr, id_len, app_id);
    gpointer app = gtk_application_new(id_len > 0 ? app_id : NULL, flags);
    BLOOD_CSTR_EXIT(app_id);
    if (!app) return 0;
    void *err = NULL;
    if (!g_application_register(app, NULL, &err)) {
        g_object_unref(app);
        return 0;
    }
    g_application_hold(app);
    return (uint64_t)(uintptr_t)app;
}

void blood_gtk_app_release(uint64_t app) {
    if (app) g_application_release((gpointer)(uintptr_t)app);
}

uint64_t blood_gtk_app_window_new(uint64_t app) {
    if (!app) return 0;
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_application_window_new((gpointer)(uintptr_t)app));
}

void blood_gtk_app_set_accel(
    uint64_t app,
    const uint8_t *act_ptr, size_t act_len,
    const uint8_t *accel_ptr, size_t accel_len
) {
    if (!app || act_len == 0) return;
    BLOOD_CSTR_ENTER(act_ptr, act_len, act);
    BLOOD_CSTR_ENTER(accel_ptr, accel_len, accel);
    const char *accels[2] = { accel_len > 0 ? accel : NULL, NULL };
    gtk_application_set_accels_for_action((gpointer)(uintptr_t)app, act, accels);
    BLOOD_CSTR_EXIT(accel);
    BLOOD_CSTR_EXIT(act);
}

void blood_gtk_window_set_titlebar(uint64_t win, uint64_t bar) {
    if (win) gtk_window_set_titlebar((gpointer)(uintptr_t)win, (gpointer)(uintptr_t)bar);
}

uint64_t blood_gtk_header_bar_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_header_bar_new());
}

void blood_gtk_header_bar_pack_start(uint64_t hb, uint64_t child) {
    if (hb && child) gtk_header_bar_pack_start((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)child);
}

void blood_gtk_header_bar_pack_end(uint64_t hb, uint64_t child) {
    if (hb && child) gtk_header_bar_pack_end((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)child);
}

void blood_gtk_header_bar_set_title_widget(uint64_t hb, uint64_t w) {
    if (hb) gtk_header_bar_set_title_widget((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)w);
}

uint64_t blood_gtk_menu_button_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_menu_button_new());
}

void blood_gtk_menu_button_set_icon(uint64_t mb, const uint8_t *ptr, size_t len) {
    if (!mb) return;
    BLOOD_CSTR_ENTER(ptr, len, icon);
    gtk_menu_button_set_icon_name((gpointer)(uintptr_t)mb, icon);
    BLOOD_CSTR_EXIT(icon);
}

void blood_gtk_menu_button_set_menu(uint64_t mb, uint64_t menu_model) {
    if (mb) gtk_menu_button_set_menu_model((gpointer)(uintptr_t)mb, (gpointer)(uintptr_t)menu_model);
}

// ---- Async GtkFileDialog (Open / Save / Select Folder -> EV_FILE_CHOSEN = 13) ----
typedef struct {
    uint32_t slot;
    uint32_t mode; // 0 = open, 1 = save, 2 = select_folder
} BloodFileDlgCtx;

static void on_file_dialog_done(gpointer source, gpointer res, gpointer user_data) {
    BloodFileDlgCtx *ctx = (BloodFileDlgCtx *)user_data;
    if (!ctx) return;
    uint32_t slot = ctx->slot;
    uint32_t mode = ctx->mode;
    free(ctx);

    void *err = NULL;
    gpointer file = NULL;
    if (mode == 0u) {
        file = gtk_file_dialog_open_finish(source, res, &err);
    } else if (mode == 1u) {
        file = gtk_file_dialog_save_finish(source, res, &err);
    } else {
        file = gtk_file_dialog_select_folder_finish(source, res, &err);
    }
    if (file != NULL) {
        char *path = g_file_get_path(file);
        blood_gobj_push_event_cstr(13u, slot, 1, (int64_t)mode, path ? path : "");
        g_free(path);
        g_object_unref(file);
    } else {
        blood_gobj_push_event(13u, slot, 0, (int64_t)mode, NULL, 0);
    }
    g_object_unref(source);
}

static void launch_file_dialog(
    uint64_t parent_win,
    const uint8_t *title_ptr, size_t title_len,
    const uint8_t *init_ptr, size_t init_len,
    uint32_t slot,
    uint32_t mode
) {
    gpointer dlg = gtk_file_dialog_new();
    if (!dlg) return;
    if (title_len > 0) {
        BLOOD_CSTR_ENTER(title_ptr, title_len, title);
        gtk_file_dialog_set_title(dlg, title);
        BLOOD_CSTR_EXIT(title);
    }
    if (init_len > 0) {
        BLOOD_CSTR_ENTER(init_ptr, init_len, init_name);
        gtk_file_dialog_set_initial_name(dlg, init_name);
        BLOOD_CSTR_EXIT(init_name);
    }
    BloodFileDlgCtx *ctx = (BloodFileDlgCtx *)malloc(sizeof(BloodFileDlgCtx));
    if (!ctx) {
        g_object_unref(dlg);
        return;
    }
    ctx->slot = slot;
    ctx->mode = mode;
    gpointer parent = (gpointer)(uintptr_t)parent_win;
    if (mode == 0u) {
        gtk_file_dialog_open(dlg, parent, NULL, on_file_dialog_done, ctx);
    } else if (mode == 1u) {
        gtk_file_dialog_save(dlg, parent, NULL, on_file_dialog_done, ctx);
    } else {
        gtk_file_dialog_select_folder(dlg, parent, NULL, on_file_dialog_done, ctx);
    }
}

void blood_gtk_file_dialog_open(uint64_t parent_win, const uint8_t *t_ptr, size_t t_len, uint32_t slot) {
    launch_file_dialog(parent_win, t_ptr, t_len, NULL, 0, slot, 0u);
}

void blood_gtk_file_dialog_save(
    uint64_t parent_win,
    const uint8_t *t_ptr, size_t t_len,
    const uint8_t *init_ptr, size_t init_len,
    uint32_t slot
) {
    launch_file_dialog(parent_win, t_ptr, t_len, init_ptr, init_len, slot, 1u);
}

void blood_gtk_file_dialog_select_folder(uint64_t parent_win, const uint8_t *t_ptr, size_t t_len, uint32_t slot) {
    launch_file_dialog(parent_win, t_ptr, t_len, NULL, 0, slot, 2u);
}

// ---- Phase 4 Vector Canvas (GtkDrawingArea + flat @repr(C) BloodCanvasCmd buffer) ----
typedef struct {
    uint32_t kind;  // 0=clear, 1=round_rect, 2=circle, 3=line, 4=arc
    uint32_t flags; // bit 0 = fill, bit 1 = stroke
    float x;
    float y;
    float w;
    float h;
    float p0;
    float p1;
    float p2;
    float r;
    float g;
    float b;
    float a;
} BloodCanvasCmd;

_Static_assert(sizeof(BloodCanvasCmd) == 52, "BloodCanvasCmd ABI size mismatch");

typedef struct {
    BloodCanvasCmd *cmds;
    size_t len;
    size_t cap;
} BloodCanvasBuf;

static void blood_canvas_buf_free(gpointer data) {
    BloodCanvasBuf *buf = (BloodCanvasBuf *)data;
    if (!buf) return;
    free(buf->cmds);
    free(buf);
}

static void blood_cairo_round_rect(gpointer cr, double x, double y, double w, double h, double rad) {
    if (w <= 0.0 || h <= 0.0) return;
    double max_r = (w < h ? w : h) * 0.5;
    if (rad > max_r) rad = max_r;
    if (rad <= 0.0) {
        cairo_rectangle(cr, x, y, w, h);
        return;
    }
    const double half_pi = 1.5707963267948966;
    const double pi = 3.1415926535897932;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - rad, y + rad, rad, -half_pi, 0.0);
    cairo_arc(cr, x + w - rad, y + h - rad, rad, 0.0, half_pi);
    cairo_arc(cr, x + rad, y + h - rad, rad, half_pi, pi);
    cairo_arc(cr, x + rad, y + rad, rad, pi, pi + half_pi);
    cairo_close_path(cr);
}

static void on_blood_canvas_draw(gpointer area, gpointer cr, int width, int height, gpointer user_data) {
    (void)area;
    (void)width;
    (void)height;
    BloodCanvasBuf *buf = (BloodCanvasBuf *)user_data;
    if (!buf || !buf->cmds || buf->len == 0) return;

    const double two_pi = 6.2831853071795865;
    for (size_t i = 0; i < buf->len; ++i) {
        const BloodCanvasCmd *c = &buf->cmds[i];
        cairo_set_source_rgba(cr, (double)c->r, (double)c->g, (double)c->b, (double)c->a);
        if (c->kind == 0u) {
            cairo_paint(cr);
        } else if (c->kind == 1u) {
            blood_cairo_round_rect(cr, (double)c->x, (double)c->y, (double)c->w, (double)c->h, (double)c->p0);
            if ((c->flags & 1u) != 0u) {
                cairo_fill(cr);
            } else {
                cairo_set_line_width(cr, (double)(c->p1 > 0.0f ? c->p1 : 1.5f));
                cairo_stroke(cr);
            }
        } else if (c->kind == 2u) {
            cairo_new_sub_path(cr);
            cairo_arc(cr, (double)c->x, (double)c->y, (double)c->w, 0.0, two_pi);
            if ((c->flags & 1u) != 0u) {
                cairo_fill(cr);
            } else {
                cairo_set_line_width(cr, (double)(c->p0 > 0.0f ? c->p0 : 1.5f));
                cairo_stroke(cr);
            }
        } else if (c->kind == 3u) {
            cairo_set_line_cap(cr, 1); // CAIRO_LINE_CAP_ROUND
            cairo_set_line_width(cr, (double)(c->p0 > 0.0f ? c->p0 : 2.0f));
            cairo_move_to(cr, (double)c->x, (double)c->y);
            cairo_line_to(cr, (double)c->w, (double)c->h);
            cairo_stroke(cr);
        } else if (c->kind == 4u) {
            cairo_set_line_cap(cr, 1); // CAIRO_LINE_CAP_ROUND
            cairo_set_line_width(cr, (double)(c->p2 > 0.0f ? c->p2 : 6.0f));
            cairo_new_sub_path(cr);
            cairo_arc(cr, (double)c->x, (double)c->y, (double)c->w, (double)c->p0, (double)c->p1);
            cairo_stroke(cr);
        }
    }
}

uint64_t blood_gtk_canvas_new(int32_t content_w, int32_t content_h) {
    gpointer area = gtk_drawing_area_new();
    if (!area) return 0;
    if (content_w > 0) gtk_drawing_area_set_content_width(area, content_w);
    if (content_h > 0) gtk_drawing_area_set_content_height(area, content_h);
    BloodCanvasBuf *buf = (BloodCanvasBuf *)calloc(1, sizeof(BloodCanvasBuf));
    if (buf) {
        g_object_set_data_full(area, "blood_canvas_buf", buf, NULL);
        gtk_drawing_area_set_draw_func(area, on_blood_canvas_draw, buf, blood_canvas_buf_free);
    }
    return (uint64_t)(uintptr_t)g_object_ref_sink(area);
}

void blood_gtk_canvas_set_size(uint64_t canvas, int32_t content_w, int32_t content_h) {
    if (!canvas) return;
    gpointer area = (gpointer)(uintptr_t)canvas;
    if (content_w > 0) gtk_drawing_area_set_content_width(area, content_w);
    if (content_h > 0) gtk_drawing_area_set_content_height(area, content_h);
}

void blood_gtk_canvas_set_cmds(uint64_t canvas, const BloodCanvasCmd *cmds, size_t count) {
    if (!canvas) return;
    gpointer area = (gpointer)(uintptr_t)canvas;
    BloodCanvasBuf *buf = (BloodCanvasBuf *)g_object_get_data(area, "blood_canvas_buf");
    if (!buf) return;
    if (count > buf->cap) {
        size_t new_cap = count < 32u ? 32u : count;
        BloodCanvasCmd *grown = (BloodCanvasCmd *)realloc(buf->cmds, new_cap * sizeof(BloodCanvasCmd));
        if (!grown) return;
        buf->cmds = grown;
        buf->cap = new_cap;
    }
    if (count > 0 && cmds != NULL) {
        memcpy(buf->cmds, cmds, count * sizeof(BloodCanvasCmd));
    }
    buf->len = count;
    gtk_widget_queue_draw(area);
}
