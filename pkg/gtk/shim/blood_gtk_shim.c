// Headerless C23 shim for GTK4 widgets, signals, CSS, GtkBuilder, virtualized GtkListView,
// GdkFrameClock ticks, and GSK PNG screenshot capture.
// Zero GTK/GLib headers needed: works identically across Fedora, Debian/Ubuntu, Arch, and NixOS.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
#endif

#if defined(__clang__)
#define BLOOD_COLD __attribute__((cold, minsize))
#elif defined(__GNUC__)
#define BLOOD_COLD __attribute__((cold, optimize("Os")))
#else
#define BLOOD_COLD
#endif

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

// ---- Inline SWAR/SSE2 copy + NUL check (zero PLT memcpy/memchr on hot paths) ----
#if !defined(__SSE2__)
static inline bool blood_has_zero64(uint64_t w) {
    return ((w - 0x0101010101010101ULL) & ~w & 0x8080808080808080ULL) != 0ULL;
}
#endif

// Copies [ptr, ptr+len) to dst and appends '\0'. Returns false if any embedded NUL is present.
// Precondition: ptr != NULL, 1 <= len < dst_cap.
static inline bool blood_cstr_copy_nonul_fast(char *dst, const uint8_t *ptr, size_t len) {
    if (__builtin_expect((len - 8u) <= 8u, 1)) {
        // 8..16 bytes (covers 90%+ of short live labels with 1 range branch and 0 loops)
        uint64_t w0, w1;
        memcpy(&w0, ptr, 8);
        memcpy(&w1, ptr + len - 8u, 8);
        uint64_t z = ((w0 - 0x0101010101010101ULL) & ~w0)
                   | ((w1 - 0x0101010101010101ULL) & ~w1);
        if (__builtin_expect((z & 0x8080808080808080ULL) != 0ULL, 0)) {
            return false;
        }
        memcpy(dst, &w0, 8);
        memcpy(dst + len - 8u, &w1, 8);
        dst[len] = '\0';
        return true;
    }
    if (len > 16u) {
#if defined(__SSE2__)
        const __m128i zero = _mm_setzero_si128();
        size_t i = 0;
        do {
            __m128i v = _mm_loadu_si128((const __m128i *)(ptr + i));
            if (__builtin_expect(_mm_movemask_epi8(_mm_cmpeq_epi8(v, zero)) != 0, 0)) {
                return false;
            }
            _mm_storeu_si128((__m128i *)(dst + i), v);
            i += 16u;
        } while (i + 16u <= len);
        if (i < len) {
            __m128i v = _mm_loadu_si128((const __m128i *)(ptr + len - 16u));
            if (__builtin_expect(_mm_movemask_epi8(_mm_cmpeq_epi8(v, zero)) != 0, 0)) {
                return false;
            }
            _mm_storeu_si128((__m128i *)(dst + len - 16u), v);
        }
#else
        size_t i = 0;
        do {
            uint64_t w;
            memcpy(&w, ptr + i, 8);
            if (__builtin_expect(blood_has_zero64(w), 0)) {
                return false;
            }
            memcpy(dst + i, &w, 8);
            i += 8u;
        } while (i + 8u <= len);
        if (i < len) {
            uint64_t w;
            memcpy(&w, ptr + len - 8u, 8);
            if (__builtin_expect(blood_has_zero64(w), 0)) {
                return false;
            }
            memcpy(dst + len - 8u, &w, 8);
        }
#endif
        dst[len] = '\0';
        return true;
    }
    if (len >= 4u) {
        uint32_t w0, w1;
        memcpy(&w0, ptr, 4);
        memcpy(&w1, ptr + len - 4u, 4);
        uint32_t z = ((w0 - 0x01010101U) & ~w0) | ((w1 - 0x01010101U) & ~w1);
        if (__builtin_expect((z & 0x80808080U) != 0U, 0)) {
            return false;
        }
        memcpy(dst, &w0, 4);
        memcpy(dst + len - 4u, &w1, 4);
        dst[len] = '\0';
        return true;
    }
    for (size_t i = 0; i < len; ++i) {
        uint8_t c = ptr[i];
        if (__builtin_expect(c == 0, 0)) return false;
        dst[i] = (char)c;
    }
    dst[len] = '\0';
    return true;
}

__attribute__((noinline)) BLOOD_COLD
static const char *blood_cstr_make_cold(
    const uint8_t *ptr, size_t len, char *stack_buf, size_t stack_cap, char **heap_out
) {
    *heap_out = NULL;
    if (ptr == NULL || len == 0) return "";
    char *dst = stack_buf;
    size_t n = len;
    if (len >= stack_cap) {
        *heap_out = (char *)malloc(len + 1u);
        if (*heap_out != NULL) {
            dst = *heap_out;
        } else {
            n = stack_cap - 1u;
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

#define BLOOD_CSTR_ENTER(ptr, len, name)                                     \
    char name##_stack[256];                                                  \
    char *name##_heap = NULL;                                                \
    const char *name = blood_cstr_make_cold((ptr), (len), name##_stack, sizeof(name##_stack), &name##_heap)

#define BLOOD_CSTR_EXIT(name) \
    do {                      \
        if (__builtin_expect(name##_heap != NULL, 0)) free(name##_heap); \
    } while (0)

// ---- Forward declarations of stable GLib / GObject / GTK4 / GDK4 / GSK4 C ABI ----
typedef int gboolean;
typedef int gint;
typedef unsigned int guint;
typedef uint32_t GQuark;
typedef long gssize;
typedef void *gpointer;
typedef void (*GCallback)(void);
typedef void (*GClosureNotify)(gpointer data, void *closure);
typedef void (*GDestroyNotify)(gpointer data);
typedef gboolean (*GtkTickCallback)(gpointer widget, gpointer frame_clock, gpointer user_data);

extern gpointer g_object_ref(gpointer obj);
extern gpointer g_object_ref_sink(gpointer obj);
extern void g_object_unref(gpointer obj);
extern GQuark g_quark_from_static_string(const char *string);
extern void g_object_set_qdata_full(gpointer obj, GQuark quark, gpointer data, GDestroyNotify destroy);
extern gpointer g_object_get_qdata(gpointer obj, GQuark quark);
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
extern const char *gtk_label_get_text(gpointer label);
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

// Virtualized GtkListView + GtkSingleSelection + GtkSignalListItemFactory
extern gpointer gtk_single_selection_new(gpointer model);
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

// ---- Compact cold trampolines (eliminate duplicated C-string & signal boilerplate) ----
typedef void (*BloodCStrSetterFn)(gpointer, const char *);
typedef gpointer (*BloodCStrCtorFn)(const char *);

__attribute__((noinline)) BLOOD_COLD
static void blood_call_cstr_setter(uint64_t obj, const uint8_t *ptr, size_t len, BloodCStrSetterFn fn) {
    if (!obj) return;
    BLOOD_CSTR_ENTER(ptr, len, s);
    fn((gpointer)(uintptr_t)obj, s);
    BLOOD_CSTR_EXIT(s);
}

__attribute__((noinline)) BLOOD_COLD
static uint64_t blood_call_cstr_ctor(const uint8_t *ptr, size_t len, BloodCStrCtorFn fn) {
    BLOOD_CSTR_ENTER(ptr, len, s);
    gpointer w = fn(s);
    BLOOD_CSTR_EXIT(s);
    return (uint64_t)(uintptr_t)g_object_ref_sink(w);
}

__attribute__((noinline)) BLOOD_COLD
static uint64_t blood_connect_slot(uint64_t obj, const char *sig, GCallback cb, uint32_t slot) {
    if (!obj) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)obj, sig, cb, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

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
BLOOD_COLD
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

BLOOD_COLD
void blood_gtk_widget_add_css_class(uint64_t w, const uint8_t *ptr, size_t len) {
    if (len == 0) return;
    blood_call_cstr_setter(w, ptr, len, gtk_widget_add_css_class);
}

BLOOD_COLD
void blood_gtk_widget_remove_css_class(uint64_t w, const uint8_t *ptr, size_t len) {
    if (len == 0) return;
    blood_call_cstr_setter(w, ptr, len, gtk_widget_remove_css_class);
}

BLOOD_COLD
void blood_gtk_widget_set_margins(uint64_t w, int32_t top, int32_t bottom, int32_t start, int32_t end) {
    if (!w) return;
    gpointer p = (gpointer)(uintptr_t)w;
    gtk_widget_set_margin_top(p, top);
    gtk_widget_set_margin_bottom(p, bottom);
    gtk_widget_set_margin_start(p, start);
    gtk_widget_set_margin_end(p, end);
}

BLOOD_COLD
void blood_gtk_widget_set_expand(uint64_t w, int32_t hexpand, int32_t vexpand) {
    if (!w) return;
    gpointer p = (gpointer)(uintptr_t)w;
    gtk_widget_set_hexpand(p, hexpand ? 1 : 0);
    gtk_widget_set_vexpand(p, vexpand ? 1 : 0);
}

BLOOD_COLD
void blood_gtk_widget_set_align(uint64_t w, int32_t halign, int32_t valign) {
    if (!w) return;
    gpointer p = (gpointer)(uintptr_t)w;
    gtk_widget_set_halign(p, halign);
    gtk_widget_set_valign(p, valign);
}

BLOOD_COLD
void blood_gtk_widget_set_size_request(uint64_t w, int32_t width, int32_t height) {
    if (w) gtk_widget_set_size_request((gpointer)(uintptr_t)w, width, height);
}

BLOOD_COLD
void blood_gtk_widget_set_tooltip(uint64_t w, const uint8_t *ptr, size_t len) {
    if (!w) return;
    if (len == 0) {
        gtk_widget_set_tooltip_text((gpointer)(uintptr_t)w, NULL);
        return;
    }
    blood_call_cstr_setter(w, ptr, len, gtk_widget_set_tooltip_text);
}

int32_t blood_gtk_widget_get_width(uint64_t w) {
    return w ? gtk_widget_get_width((gpointer)(uintptr_t)w) : 0;
}

int32_t blood_gtk_widget_get_height(uint64_t w) {
    return w ? gtk_widget_get_height((gpointer)(uintptr_t)w) : 0;
}

BLOOD_COLD
void blood_gtk_widget_unparent(uint64_t w) {
    if (w) gtk_widget_unparent((gpointer)(uintptr_t)w);
}

BLOOD_COLD
uint32_t blood_gtk_widget_add_tick(uint64_t w, uint32_t slot) {
    if (!w) return 0;
    return (uint32_t)gtk_widget_add_tick_callback(
        (gpointer)(uintptr_t)w, on_frame_tick, (gpointer)(uintptr_t)slot, NULL
    );
}

BLOOD_COLD
void blood_gtk_widget_remove_tick(uint64_t w, uint32_t tick_id) {
    if (w && tick_id) gtk_widget_remove_tick_callback((gpointer)(uintptr_t)w, tick_id);
}

// Window
BLOOD_COLD
uint64_t blood_gtk_window_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_window_new());
}

BLOOD_COLD
void blood_gtk_window_set_title(uint64_t win, const uint8_t *ptr, size_t len) {
    blood_call_cstr_setter(win, ptr, len, gtk_window_set_title);
}

BLOOD_COLD
void blood_gtk_window_set_default_size(uint64_t win, int32_t w, int32_t h) {
    if (win) gtk_window_set_default_size((gpointer)(uintptr_t)win, w, h);
}

BLOOD_COLD
void blood_gtk_window_set_resizable(uint64_t win, int32_t resizable) {
    if (win) gtk_window_set_resizable((gpointer)(uintptr_t)win, resizable ? 1 : 0);
}

BLOOD_COLD
void blood_gtk_window_set_child(uint64_t win, uint64_t child) {
    if (win) gtk_window_set_child((gpointer)(uintptr_t)win, (gpointer)(uintptr_t)child);
}

BLOOD_COLD
void blood_gtk_window_present(uint64_t win) {
    if (win) gtk_window_present((gpointer)(uintptr_t)win);
}

BLOOD_COLD
void blood_gtk_window_close(uint64_t win) {
    if (win) gtk_window_close((gpointer)(uintptr_t)win);
}

BLOOD_COLD
uint64_t blood_gtk_window_connect_close(uint64_t win, uint32_t slot) {
    return blood_connect_slot(win, "close-request", (GCallback)on_close_request, slot);
}

// Box
BLOOD_COLD
uint64_t blood_gtk_box_new(int32_t orientation, int32_t spacing) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_box_new(orientation, spacing));
}

BLOOD_COLD
void blood_gtk_box_append(uint64_t box, uint64_t child) {
    if (box && child) gtk_box_append((gpointer)(uintptr_t)box, (gpointer)(uintptr_t)child);
}

BLOOD_COLD
void blood_gtk_box_remove(uint64_t box, uint64_t child) {
    if (box && child) gtk_box_remove((gpointer)(uintptr_t)box, (gpointer)(uintptr_t)child);
}

BLOOD_COLD
void blood_gtk_box_set_spacing(uint64_t box, int32_t spacing) {
    if (box) gtk_box_set_spacing((gpointer)(uintptr_t)box, spacing);
}

BLOOD_COLD
void blood_gtk_box_set_homogeneous(uint64_t box, int32_t homo) {
    if (box) gtk_box_set_homogeneous((gpointer)(uintptr_t)box, homo ? 1 : 0);
}

BLOOD_COLD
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

// Label (blood_gtk_label_set_text is ULTRA-HOT: zero callee-save spills, zero PLT memcpy/memchr!)
BLOOD_COLD
uint64_t blood_gtk_label_new(const uint8_t *ptr, size_t len) {
    return blood_call_cstr_ctor(ptr, len, gtk_label_new);
}

__attribute__((noinline)) BLOOD_COLD
static void blood_gtk_label_set_text_slow(gpointer lbl, const uint8_t *ptr, size_t len) {
    char stack[512];
    char *heap = NULL;
    const char *s = blood_cstr_make_cold(ptr, len, stack, sizeof(stack), &heap);
    gtk_label_set_text(lbl, s);
    if (heap != NULL) free(heap);
}

void blood_gtk_label_set_text(uint64_t lbl, const uint8_t *ptr, size_t len) {
    if (__builtin_expect(lbl == 0, 0)) return;
    gpointer p_lbl = (gpointer)(uintptr_t)lbl;
    if (__builtin_expect(ptr == NULL || len == 0, 0)) {
        gtk_label_set_text(p_lbl, "");
        return;
    }
    char buf[256];
    if (__builtin_expect(len < sizeof(buf) && blood_cstr_copy_nonul_fast(buf, ptr, len), 1)) {
        gtk_label_set_text(p_lbl, buf);
        return;
    }
    blood_gtk_label_set_text_slow(p_lbl, ptr, len);
}

BLOOD_COLD
void blood_gtk_label_set_xalign(uint64_t lbl, float xalign) {
    if (lbl) gtk_label_set_xalign((gpointer)(uintptr_t)lbl, xalign);
}

BLOOD_COLD
void blood_gtk_label_set_wrap(uint64_t lbl, int32_t wrap) {
    if (lbl) gtk_label_set_wrap((gpointer)(uintptr_t)lbl, wrap ? 1 : 0);
}

BLOOD_COLD
void blood_gtk_label_set_selectable(uint64_t lbl, int32_t sel) {
    if (lbl) gtk_label_set_selectable((gpointer)(uintptr_t)lbl, sel ? 1 : 0);
}

BLOOD_COLD
void blood_gtk_label_set_ellipsize(uint64_t lbl, int32_t mode) {
    if (lbl) gtk_label_set_ellipsize((gpointer)(uintptr_t)lbl, mode);
}

// Button
BLOOD_COLD
uint64_t blood_gtk_button_new(const uint8_t *ptr, size_t len) {
    if (len == 0) {
        return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_button_new());
    }
    return blood_call_cstr_ctor(ptr, len, gtk_button_new_with_label);
}

BLOOD_COLD
void blood_gtk_button_set_label(uint64_t btn, const uint8_t *ptr, size_t len) {
    blood_call_cstr_setter(btn, ptr, len, gtk_button_set_label);
}

BLOOD_COLD
void blood_gtk_button_set_icon_name(uint64_t btn, const uint8_t *ptr, size_t len) {
    blood_call_cstr_setter(btn, ptr, len, gtk_button_set_icon_name);
}

BLOOD_COLD
void blood_gtk_button_set_child(uint64_t btn, uint64_t child) {
    if (btn) gtk_button_set_child((gpointer)(uintptr_t)btn, (gpointer)(uintptr_t)child);
}

BLOOD_COLD
uint64_t blood_gtk_button_connect_clicked(uint64_t btn, uint32_t slot) {
    return blood_connect_slot(btn, "clicked", (GCallback)on_clicked, slot);
}

// ToggleButton
BLOOD_COLD
uint64_t blood_gtk_toggle_button_new(const uint8_t *ptr, size_t len) {
    return blood_call_cstr_ctor(ptr, len, gtk_toggle_button_new_with_label);
}

BLOOD_COLD
void blood_gtk_toggle_button_set_active(uint64_t btn, int32_t active) {
    if (btn) gtk_toggle_button_set_active((gpointer)(uintptr_t)btn, active ? 1 : 0);
}

BLOOD_COLD
uint64_t blood_gtk_toggle_button_connect_toggled(uint64_t btn, uint32_t slot) {
    return blood_connect_slot(btn, "toggled", (GCallback)on_toggle_toggled, slot);
}

// Switch
BLOOD_COLD
uint64_t blood_gtk_switch_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_switch_new());
}

BLOOD_COLD
void blood_gtk_switch_set_active(uint64_t sw, int32_t active) {
    if (sw) gtk_switch_set_active((gpointer)(uintptr_t)sw, active ? 1 : 0);
}

BLOOD_COLD
uint64_t blood_gtk_switch_connect_active(uint64_t sw, uint32_t slot) {
    return blood_connect_slot(sw, "notify::active", (GCallback)on_switch_active, slot);
}

// CheckButton
BLOOD_COLD
uint64_t blood_gtk_check_button_new(const uint8_t *ptr, size_t len) {
    return blood_call_cstr_ctor(ptr, len, gtk_check_button_new_with_label);
}

BLOOD_COLD
void blood_gtk_check_button_set_active(uint64_t btn, int32_t active) {
    if (btn) gtk_check_button_set_active((gpointer)(uintptr_t)btn, active ? 1 : 0);
}

BLOOD_COLD
uint64_t blood_gtk_check_button_connect_toggled(uint64_t btn, uint32_t slot) {
    return blood_connect_slot(btn, "toggled", (GCallback)on_check_toggled, slot);
}

// Entry & SearchEntry
BLOOD_COLD
uint64_t blood_gtk_entry_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_entry_new());
}

BLOOD_COLD
void blood_gtk_entry_set_placeholder(uint64_t entry, const uint8_t *ptr, size_t len) {
    blood_call_cstr_setter(entry, ptr, len, gtk_entry_set_placeholder_text);
}

BLOOD_COLD
uint64_t blood_gtk_search_entry_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_search_entry_new());
}

BLOOD_COLD
void blood_gtk_search_entry_set_placeholder(uint64_t entry, const uint8_t *ptr, size_t len) {
    blood_call_cstr_setter(entry, ptr, len, gtk_search_entry_set_placeholder_text);
}

BLOOD_COLD
void blood_gtk_editable_set_text(uint64_t ed, const uint8_t *ptr, size_t len) {
    if (!ed) return;
    BLOOD_CSTR_ENTER(ptr, len, text);
    const char *cur = gtk_editable_get_text((gpointer)(uintptr_t)ed);
    if (cur == NULL || strcmp(cur, text) != 0) {
        gtk_editable_set_text((gpointer)(uintptr_t)ed, text);
    }
    BLOOD_CSTR_EXIT(text);
}

BLOOD_COLD
uint64_t blood_gtk_editable_connect_changed(uint64_t ed, uint32_t slot) {
    return blood_connect_slot(ed, "changed", (GCallback)on_editable_changed, slot);
}

BLOOD_COLD
uint64_t blood_gtk_search_entry_connect_changed(uint64_t ed, uint32_t slot) {
    return blood_connect_slot(ed, "search-changed", (GCallback)on_editable_changed, slot);
}

// Scale, ProgressBar, Image, Separator, ScrolledWindow, Stack, ListBox
BLOOD_COLD
uint64_t blood_gtk_scale_new(int32_t orientation, double min, double max, double step) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_scale_new_with_range(orientation, min, max, step));
}

void blood_gtk_scale_set_value(uint64_t scale, double val) {
    if (scale) gtk_range_set_value((gpointer)(uintptr_t)scale, val);
}

BLOOD_COLD
void blood_gtk_scale_set_draw_value(uint64_t scale, int32_t draw) {
    if (scale) gtk_scale_set_draw_value((gpointer)(uintptr_t)scale, draw ? 1 : 0);
}

BLOOD_COLD
uint64_t blood_gtk_scale_connect_changed(uint64_t scale, uint32_t slot) {
    return blood_connect_slot(scale, "value-changed", (GCallback)on_range_value_changed, slot);
}

BLOOD_COLD
uint64_t blood_gtk_progress_bar_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_progress_bar_new());
}

void blood_gtk_progress_bar_set_fraction(uint64_t pbar, double frac) {
    if (pbar) gtk_progress_bar_set_fraction((gpointer)(uintptr_t)pbar, frac);
}

BLOOD_COLD
void blood_gtk_progress_bar_set_text(uint64_t pbar, const uint8_t *ptr, size_t len) {
    if (!pbar) return;
    if (len == 0) {
        gtk_progress_bar_set_show_text((gpointer)(uintptr_t)pbar, 0);
        return;
    }
    gtk_progress_bar_set_show_text((gpointer)(uintptr_t)pbar, 1);
    blood_call_cstr_setter(pbar, ptr, len, gtk_progress_bar_set_text);
}

BLOOD_COLD
uint64_t blood_gtk_image_new_icon(const uint8_t *ptr, size_t len, int32_t pixel_size) {
    uint64_t img = blood_call_cstr_ctor(ptr, len, gtk_image_new_from_icon_name);
    if (pixel_size > 0 && img) gtk_image_set_pixel_size((gpointer)(uintptr_t)img, pixel_size);
    return img;
}

BLOOD_COLD
void blood_gtk_image_set_icon(uint64_t img, const uint8_t *ptr, size_t len, int32_t pixel_size) {
    if (!img) return;
    blood_call_cstr_setter(img, ptr, len, gtk_image_set_from_icon_name);
    if (pixel_size > 0) gtk_image_set_pixel_size((gpointer)(uintptr_t)img, pixel_size);
}

BLOOD_COLD
uint64_t blood_gtk_separator_new(int32_t orientation) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_separator_new(orientation));
}

BLOOD_COLD
uint64_t blood_gtk_scrolled_window_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_scrolled_window_new());
}

BLOOD_COLD
void blood_gtk_scrolled_window_set_child(uint64_t sw, uint64_t child) {
    if (sw) gtk_scrolled_window_set_child((gpointer)(uintptr_t)sw, (gpointer)(uintptr_t)child);
}

BLOOD_COLD
void blood_gtk_scrolled_window_set_policy(uint64_t sw, int32_t hp, int32_t vp) {
    if (sw) gtk_scrolled_window_set_policy((gpointer)(uintptr_t)sw, hp, vp);
}

BLOOD_COLD
void blood_gtk_scrolled_window_set_min_height(uint64_t sw, int32_t h) {
    if (sw) gtk_scrolled_window_set_min_content_height((gpointer)(uintptr_t)sw, h);
}

BLOOD_COLD
uint64_t blood_gtk_stack_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_stack_new());
}

BLOOD_COLD
void blood_gtk_stack_add_named(uint64_t stack, uint64_t child, const uint8_t *ptr, size_t len) {
    if (!stack || !child) return;
    BLOOD_CSTR_ENTER(ptr, len, name);
    gtk_stack_add_named((gpointer)(uintptr_t)stack, (gpointer)(uintptr_t)child, name);
    BLOOD_CSTR_EXIT(name);
}

BLOOD_COLD
void blood_gtk_stack_set_visible(uint64_t stack, const uint8_t *ptr, size_t len) {
    blood_call_cstr_setter(stack, ptr, len, gtk_stack_set_visible_child_name);
}

BLOOD_COLD
void blood_gtk_stack_set_transition(uint64_t stack, int32_t transition_type) {
    if (stack) gtk_stack_set_transition_type((gpointer)(uintptr_t)stack, transition_type);
}

BLOOD_COLD
uint64_t blood_gtk_listbox_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_list_box_new());
}

BLOOD_COLD
void blood_gtk_listbox_append(uint64_t lb, uint64_t child) {
    if (lb && child) gtk_list_box_append((gpointer)(uintptr_t)lb, (gpointer)(uintptr_t)child);
}

BLOOD_COLD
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

BLOOD_COLD
void blood_gtk_listbox_set_selection_mode(uint64_t lb, int32_t mode) {
    if (lb) gtk_list_box_set_selection_mode((gpointer)(uintptr_t)lb, mode);
}

BLOOD_COLD
void blood_gtk_listbox_select_index(uint64_t lb, int32_t idx) {
    if (!lb) return;
    gpointer row = gtk_list_box_get_row_at_index((gpointer)(uintptr_t)lb, idx);
    if (row) gtk_list_box_select_row((gpointer)(uintptr_t)lb, row);
}

BLOOD_COLD
uint64_t blood_gtk_listbox_connect_selected(uint64_t lb, uint32_t slot) {
    return blood_connect_slot(lb, "row-selected", (GCallback)on_listbox_row_selected, slot);
}

// CSS & Builder
BLOOD_COLD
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

BLOOD_COLD
uint64_t blood_gtk_builder_from_string(const uint8_t *ptr, size_t len) {
    if (len == 0) return 0;
    gpointer b = gtk_builder_new_from_string((const char *)ptr, (gssize)len);
    return b ? (uint64_t)(uintptr_t)b : 0;
}

BLOOD_COLD
uint64_t blood_gtk_builder_get_object(uint64_t builder, const uint8_t *ptr, size_t len) {
    if (!builder || len == 0) return 0;
    BLOOD_CSTR_ENTER(ptr, len, name);
    gpointer obj = gtk_builder_get_object((gpointer)(uintptr_t)builder, name);
    BLOOD_CSTR_EXIT(name);
    if (!obj) return 0;
    return (uint64_t)(uintptr_t)g_object_ref(obj);
}

// ---- High-Speed Zero-GObject Virtualized GtkListView (custom GListModel + flat C arena) ----
// Implements GListModel directly (GType registered once) with O(1) g_list_model_items_changed,
// fused AVX2 copy+newline indexing, single offsets[row_count+1] index (halving index RAM),
// and per-bound-row widget/text/visibility caching to skip unchanged GTK updates.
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

BLOOD_COLD
static void blood_vlist_model_iface_init(gpointer g_iface, gpointer iface_data) {
    (void)iface_data;
    BloodGListModelInterface *iface = (BloodGListModelInterface *)g_iface;
    iface->get_item_type = blood_vlist_model_get_item_type;
    iface->get_n_items = blood_vlist_model_get_n_items;
    iface->get_item = blood_vlist_model_get_item;
}

BLOOD_COLD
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

// Fits cleanly in one 64-byte cache line (4.5x smaller than buffering title+sub inline).
typedef struct {
    gpointer badge;
    gpointer title;
    gpointer sub;
    uint64_t last_gen;
    uint64_t title_fp;
    uint64_t sub_fp;
    uint8_t badge_vis;
    uint8_t sub_vis;
    uint8_t badge_len; // 0..12 cached in last_badge, 255 = long/uncached
    char last_badge[13];
} BloodVListRow;

_Static_assert(sizeof(BloodVListRow) == 64, "BloodVListRow must fit in 64 bytes");

typedef struct {
    gpointer item;
    BloodVListRow *rw;
} BloodVListBound;

typedef struct {
    BloodVListModel *model;
    gpointer selection;
    uint64_t generation;
    uint32_t row_count;
    uint32_t row_cap;   // capacity in uint32_t elements of offsets (needs row_count + 1)
    uint32_t *offsets;  // row i spans [offsets[i], offsets[i + 1] - 1)
    char *arena;
    size_t arena_len;
    size_t arena_cap;
    BloodVListBound *bound_items;
    uint32_t bound_count;
    uint32_t bound_cap;
    uint32_t slot;
} BloodVListState;

static GQuark s_vlist_state_quark = 0;
static GQuark s_vlist_row_quark = 0;

BLOOD_COLD
static void vlist_state_free(gpointer data) {
    BloodVListState *st = (BloodVListState *)data;
    if (!st) return;
    free(st->bound_items);
    free(st->offsets);
    free(st->arena);
    free(st);
}

BLOOD_COLD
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

    BloodVListRow *rw = (BloodVListRow *)calloc(1, sizeof(BloodVListRow));
    if (rw) {
        rw->badge = badge;
        rw->title = title;
        rw->sub = sub;
        rw->badge_vis = 1u;
        rw->sub_vis = 1u;
        g_object_set_qdata_full(row, s_vlist_row_quark, rw, free);
    }

    gtk_list_item_set_child(item, row);
}

static inline const char *blood_find_byte_swar(const char *p, size_t n, uint8_t needle) {
#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
    uint64_t splat = (uint64_t)needle * 0x0101010101010101ULL;
    size_t i = 0;
    while (i + 8u <= n) {
        uint64_t w;
        memcpy(&w, p + i, 8);
        uint64_t x = w ^ splat;
        uint64_t m = (x - 0x0101010101010101ULL) & ~x & 0x8080808080808080ULL;
        if (m != 0ULL) {
            return p + i + ((unsigned)__builtin_ctzll(m) >> 3);
        }
        i += 8u;
    }
    while (i < n) {
        if ((uint8_t)p[i] == needle) return p + i;
        i++;
    }
    return NULL;
#else
    return (const char *)memchr(p, (int)needle, n);
#endif
}

static inline uint64_t blood_str_fp(const char *s, size_t len) {
    if (len == 0) return 0ULL;
    uint64_t h = (uint64_t)len * 0x9E3779B97F4A7C15ULL;
    if (len >= 8u) {
        uint64_t w0, w1;
        memcpy(&w0, s, 8);
        memcpy(&w1, s + len - 8u, 8);
        h ^= w0 * 0xBF58476D1CE4E5B9ULL;
        h ^= w1 * 0x94D049BB133111EBULL;
        if (len >= 16u) {
            uint64_t wm;
            memcpy(&wm, s + (len >> 1) - 4u, 8);
            h ^= wm;
        }
    } else {
        uint64_t w = (uint64_t)(uint8_t)s[0]
                   | ((uint64_t)(uint8_t)s[len >> 1] << 8)
                   | ((uint64_t)(uint8_t)s[len - 1u] << 16);
        h ^= w * 0xBF58476D1CE4E5B9ULL;
    }
    return h | 1ULL;
}

__attribute__((noinline)) BLOOD_COLD
static void blood_vlist_set_long_badge(gpointer lbl, const char *src, size_t len, uint8_t *cached_len) {
    char tmp[512];
    size_t n = len < sizeof(tmp) - 1u ? len : sizeof(tmp) - 1u;
    memcpy(tmp, src, n);
    tmp[n] = '\0';
    const char *cur = gtk_label_get_text(lbl);
    if (cur == NULL || strcmp(cur, tmp) != 0) {
        gtk_label_set_text(lbl, tmp);
    }
    *cached_len = 255u;
}

__attribute__((noinline))
static void blood_vlist_set_fp_label(
    gpointer lbl, const char *src, size_t len, uint64_t *cached_fp, char *tmp_buf
) {
    uint64_t fp = blood_str_fp(src, len);
    if (fp == *cached_fp) {
        if (len == 0) return;
        const char *cur = gtk_label_get_text(lbl);
        if (cur != NULL && memcmp(cur, src, len) == 0 && cur[len] == '\0') {
            return;
        }
    }
    *cached_fp = fp;
    if (len == 0) {
        gtk_label_set_text(lbl, "");
        return;
    }
    memcpy(tmp_buf, src, len);
    tmp_buf[len] = '\0';
    gtk_label_set_text(lbl, tmp_buf);
}

static void blood_vlist_update_item(BloodVListState *st, gpointer item, BloodVListRow *rw) {
    if (__builtin_expect(!st || !rw, 0)) return;
    guint pos = gtk_list_item_get_position(item);
    if (__builtin_expect(pos >= st->row_count, 0)) return;
    rw->last_gen = st->generation;

    uint32_t start = st->offsets[pos];
    uint32_t total = st->offsets[pos + 1u] - start - 1u;
    const char *base = st->arena + start;
    size_t n = total < 511u ? (size_t)total : 511u;

    const char *s_badge = "";
    size_t l_badge = 0;
    const char *s_title = base;
    size_t l_title = n;
    const char *s_sub = "";
    size_t l_sub = 0;

    const char *p1 = blood_find_byte_swar(base, n, (uint8_t)'\t');
    if (p1 != NULL) {
        s_badge = base;
        l_badge = (size_t)(p1 - base);
        s_title = p1 + 1;
        size_t rem = n - l_badge - 1u;
        const char *p2 = blood_find_byte_swar(s_title, rem, (uint8_t)'\t');
        if (p2 != NULL) {
            l_title = (size_t)(p2 - s_title);
            s_sub = p2 + 1;
            l_sub = rem - l_title - 1u;
        } else {
            l_title = rem;
        }
    }

    uint8_t want_badge_vis = (l_badge > 0 && s_badge[0] != '\0') ? 1u : 0u;
    if (__builtin_expect(l_badge < sizeof(rw->last_badge), 1)) {
        if (rw->badge_len != (uint8_t)l_badge || (l_badge > 0 && memcmp(rw->last_badge, s_badge, l_badge) != 0)) {
            if (l_badge > 0) memcpy(rw->last_badge, s_badge, l_badge);
            rw->last_badge[l_badge] = '\0';
            rw->badge_len = (uint8_t)l_badge;
            gtk_label_set_text(rw->badge, rw->last_badge);
        }
    } else {
        blood_vlist_set_long_badge(rw->badge, s_badge, l_badge, &rw->badge_len);
    }
    if (__builtin_expect(want_badge_vis != rw->badge_vis, 0)) {
        rw->badge_vis = want_badge_vis;
        gtk_widget_set_visible(rw->badge, want_badge_vis);
    }

    char tmp[512];
    blood_vlist_set_fp_label(rw->title, s_title, l_title, &rw->title_fp, tmp);

    uint8_t want_sub_vis = (l_sub > 0 && s_sub[0] != '\0') ? 1u : 0u;
    blood_vlist_set_fp_label(rw->sub, s_sub, l_sub, &rw->sub_fp, tmp);
    if (__builtin_expect(want_sub_vis != rw->sub_vis, 0)) {
        rw->sub_vis = want_sub_vis;
        gtk_widget_set_visible(rw->sub, want_sub_vis);
    }
}

__attribute__((noinline)) BLOOD_COLD
static bool vlist_grow_bound(BloodVListState *st) {
    uint32_t ncap = st->bound_cap ? st->bound_cap * 2u : 64u;
    BloodVListBound *grown = (BloodVListBound *)realloc(st->bound_items, (size_t)ncap * sizeof(BloodVListBound));
    if (!grown) return false;
    st->bound_items = grown;
    st->bound_cap = ncap;
    return true;
}

static void on_vlist_bind(gpointer factory, gpointer item, gpointer user_data) {
    (void)factory;
    BloodVListState *st = (BloodVListState *)user_data;
    if (!st || !item) return;
    gpointer row = gtk_list_item_get_child(item);
    BloodVListRow *rw = row ? (BloodVListRow *)g_object_get_qdata(row, s_vlist_row_quark) : NULL;
    if (!rw) return;

    bool found = false;
    for (uint32_t i = 0; i < st->bound_count; ++i) {
        if (st->bound_items[i].item == item) {
            st->bound_items[i].rw = rw;
            found = true;
            break;
        }
    }
    if (!found) {
        if (__builtin_expect(st->bound_count >= st->bound_cap, 0)) {
            if (!vlist_grow_bound(st)) {
                blood_vlist_update_item(st, item, rw);
                return;
            }
        }
        st->bound_items[st->bound_count++] = (BloodVListBound){ .item = item, .rw = rw };
    }
    blood_vlist_update_item(st, item, rw);
}

static void on_vlist_unbind(gpointer factory, gpointer item, gpointer user_data) {
    (void)factory;
    BloodVListState *st = (BloodVListState *)user_data;
    if (!st || !item) return;
    for (uint32_t i = 0; i < st->bound_count; ++i) {
        if (st->bound_items[i].item == item) {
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

BLOOD_COLD
uint64_t blood_gtk_vlist_new(uint32_t slot) {
    if (__builtin_expect(s_vlist_state_quark == 0, 0)) {
        s_vlist_state_quark = g_quark_from_static_string("blood_vlist_state");
        s_vlist_row_quark = g_quark_from_static_string("blood_vlist_row");
    }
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
    g_object_set_qdata_full(lv, s_vlist_state_quark, st, vlist_state_free);
    g_signal_connect_data(lv, "activate", (GCallback)on_vlist_activate, (gpointer)(uintptr_t)slot, NULL, 0);
    return (uint64_t)(uintptr_t)g_object_ref_sink(lv);
}

__attribute__((noinline)) BLOOD_COLD
static bool vlist_grow_offsets(BloodVListState *st, uint32_t min_cap) {
    uint32_t next_cap = st->row_cap ? st->row_cap * 2u : 1024u;
    while (next_cap < min_cap) {
        if (next_cap > (UINT32_MAX / 2u)) {
            next_cap = min_cap;
            break;
        }
        next_cap *= 2u;
    }
    uint32_t *grown = (uint32_t *)realloc(st->offsets, (size_t)next_cap * sizeof(uint32_t));
    if (!grown) return false;
    st->offsets = grown;
    st->row_cap = next_cap;
    return true;
}

#if defined(__x86_64__) || defined(_M_X64)
// Single-pass fused AVX2 copy + '\n' indexing into offsets[row_count + 1]:
// reads src once, writes arena once, and extracts newline offsets directly from YMM registers.
__attribute__((target("avx2"), noinline))
static uint32_t blood_vlist_copy_index_avx2(BloodVListState *st, const uint8_t *src, size_t len) {
    char *dst = st->arena;
    uint32_t *offsets = st->offsets;
    uint32_t cap = st->row_cap;
    offsets[0] = 0u;
    uint32_t count = 0u;

    const __m256i v_nl = _mm256_set1_epi8('\n');
    size_t pos = 0;
    while (pos + 64u <= len) {
        __m256i v0 = _mm256_loadu_si256((const __m256i *)(src + pos));
        __m256i v1 = _mm256_loadu_si256((const __m256i *)(src + pos + 32u));
        _mm256_storeu_si256((__m256i *)(dst + pos), v0);
        _mm256_storeu_si256((__m256i *)(dst + pos + 32u), v1);
        uint32_t m0 = (uint32_t)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v0, v_nl));
        uint32_t m1 = (uint32_t)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v1, v_nl));
        uint64_t mask = (uint64_t)m0 | ((uint64_t)m1 << 32);
        if (mask != 0ULL) {
            if (__builtin_expect(count + 66u > cap, 0)) {
                if (!vlist_grow_offsets(st, count + 66u)) {
                    dst[pos + 64u] = '\0';
                    return count;
                }
                offsets = st->offsets;
                cap = st->row_cap;
            }
            do {
                uint32_t bit = (uint32_t)__builtin_ctzll(mask);
                offsets[++count] = (uint32_t)(pos + bit + 1u);
                mask &= mask - 1ULL;
            } while (mask != 0ULL);
        }
        pos += 64u;
    }
    if (pos + 32u <= len) {
        __m256i v0 = _mm256_loadu_si256((const __m256i *)(src + pos));
        _mm256_storeu_si256((__m256i *)(dst + pos), v0);
        uint32_t m0 = (uint32_t)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v0, v_nl));
        if (m0 != 0u) {
            if (__builtin_expect(count + 34u > cap, 0)) {
                if (!vlist_grow_offsets(st, count + 34u)) {
                    dst[pos + 32u] = '\0';
                    return count;
                }
                offsets = st->offsets;
                cap = st->row_cap;
            }
            do {
                uint32_t bit = (uint32_t)__builtin_ctz(m0);
                offsets[++count] = (uint32_t)(pos + bit + 1u);
                m0 &= m0 - 1u;
            } while (m0 != 0u);
        }
        pos += 32u;
    }
    while (pos < len) {
        uint8_t c = src[pos];
        dst[pos] = (char)c;
        if (c == (uint8_t)'\n') {
            if (__builtin_expect(count + 2u >= cap, 0)) {
                if (!vlist_grow_offsets(st, count + 64u)) {
                    dst[pos + 1u] = '\0';
                    return count;
                }
                offsets = st->offsets;
                cap = st->row_cap;
            }
            offsets[++count] = (uint32_t)(pos + 1u);
        }
        pos++;
    }
    dst[len] = '\0';
    if (offsets[count] < (uint32_t)len) {
        if (__builtin_expect(count + 2u > cap, 0)) {
            if (!vlist_grow_offsets(st, count + 2u)) return count;
            offsets = st->offsets;
        }
        offsets[++count] = (uint32_t)(len + 1u);
    }
    return count;
}
#endif

__attribute__((noinline))
#if defined(__x86_64__) || defined(_M_X64)
BLOOD_COLD
#endif
static uint32_t blood_vlist_copy_index_portable(BloodVListState *st, const uint8_t *src, size_t len) {
    memcpy(st->arena, src, len);
    st->arena[len] = '\0';
    uint32_t *offsets = st->offsets;
    uint32_t cap = st->row_cap;
    offsets[0] = 0u;
    uint32_t count = 0u;
    const char *base = st->arena;
    const char *p = base;
    const char *end = base + len;
    while (p < end) {
        if (__builtin_expect(count + 2u > cap, 0)) {
            if (!vlist_grow_offsets(st, count + 64u)) return count;
            offsets = st->offsets;
            cap = st->row_cap;
        }
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        if (nl != NULL) {
            offsets[++count] = (uint32_t)((nl - base) + 1);
            p = nl + 1;
        } else {
            offsets[++count] = (uint32_t)(len + 1u);
            break;
        }
    }
    return count;
}

// Replace all virtualized rows from a single newline-delimited UTF-8 buffer in Blood.
// Uses fused AVX2 copy+indexing + single offsets[N+1] table + O(1) tail-delta items_changed
// + in-place cached visible-item rebind (zero widget teardown, zero double-alloc spikes).
void blood_gtk_vlist_set_rows(uint64_t lv_u64, const uint8_t *bytes, size_t bytes_len) {
    if (!lv_u64) return;
    gpointer lv = (gpointer)(uintptr_t)lv_u64;
    BloodVListState *st = (BloodVListState *)g_object_get_qdata(lv, s_vlist_state_quark);
    if (!st) return;

    uint32_t old_count = st->row_count;
    if (bytes == NULL || bytes_len == 0) {
        st->row_count = 0;
        st->arena_len = 0;
        st->model->row_count = 0;
        if (st->arena_cap > 262144u) {
            free(st->arena);
            st->arena = NULL;
            st->arena_cap = 0;
        }
        if (st->row_cap > 4096u) {
            free(st->offsets);
            st->offsets = NULL;
            st->row_cap = 0;
        }
        if (old_count > 0) {
            g_list_model_items_changed(st->model, 0, old_count, 0);
        }
        return;
    }

    if (__builtin_expect(bytes_len >= 0xFFFFFFFEu, 0)) {
        bytes_len = 0xFFFFFFFDu;
    }

    // Free-before-malloc avoids copying dead arena bytes and prevents temporary double-RAM.
    // Also reclaim huge (>4 MB) arenas when shrinking by >4x (e.g. 12.6 MB -> 618 KB).
    bool need_arena = (bytes_len + 1u > st->arena_cap)
        || (st->arena_cap > (4u * 1024u * 1024u) && (bytes_len + 1u) * 4u < st->arena_cap);
    if (need_arena) {
        free(st->arena);
        st->arena = NULL;
        st->arena_cap = 0;
        size_t new_cap = bytes_len + 1u;
        char *fresh = (char *)malloc(new_cap);
        if (!fresh) {
            st->row_count = 0;
            st->arena_len = 0;
            st->model->row_count = 0;
            if (old_count > 0) g_list_model_items_changed(st->model, 0, old_count, 0);
            return;
        }
        st->arena = fresh;
        st->arena_cap = new_cap;
    }
    st->arena_len = bytes_len;

    uint32_t est = (uint32_t)(bytes_len / 96u + 68u);
    bool need_off = (est > st->row_cap)
        || (st->row_cap > 65536u && est * 4u < st->row_cap);
    if (need_off) {
        free(st->offsets);
        st->offsets = NULL;
        st->row_cap = 0;
        uint32_t *fresh_off = (uint32_t *)malloc((size_t)est * sizeof(uint32_t));
        if (!fresh_off) {
            st->row_count = 0;
            st->model->row_count = 0;
            if (old_count > 0) g_list_model_items_changed(st->model, 0, old_count, 0);
            return;
        }
        st->offsets = fresh_off;
        st->row_cap = est;
    }

    uint32_t count;
#if defined(__x86_64__) || defined(_M_X64)
    if (__builtin_expect(__builtin_cpu_supports("avx2"), 1)) {
        count = blood_vlist_copy_index_avx2(st, bytes, bytes_len);
    } else {
        count = blood_vlist_copy_index_portable(st, bytes, bytes_len);
    }
#else
    count = blood_vlist_copy_index_portable(st, bytes, bytes_len);
#endif

    st->row_count = count;
    st->model->row_count = count;
    uint64_t gen = ++st->generation;

    // Update virtual list length via O(1) tail delta so GTK preserves bound GtkListItem widgets,
    // then refresh every currently bound viewport item not already updated during items_changed.
    if (old_count == 0) {
        g_list_model_items_changed(st->model, 0, 0, count);
    } else if (count > old_count) {
        g_list_model_items_changed(st->model, old_count, 0, count - old_count);
    } else if (old_count > count) {
        g_list_model_items_changed(st->model, count, old_count - count, 0);
    }
    for (uint32_t i = 0; i < st->bound_count; ++i) {
        BloodVListBound b = st->bound_items[i];
        if (b.rw->last_gen != gen) {
            blood_vlist_update_item(st, b.item, b.rw);
        }
    }
}

// ---- Real GSK Widget Screenshot Capture ----
// Renders a live realized GTK4/Adwaita window or widget into a crisp PNG file.
BLOOD_COLD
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
BLOOD_COLD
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

BLOOD_COLD
void blood_gtk_app_release(uint64_t app) {
    if (app) g_application_release((gpointer)(uintptr_t)app);
}

BLOOD_COLD
uint64_t blood_gtk_app_window_new(uint64_t app) {
    if (!app) return 0;
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_application_window_new((gpointer)(uintptr_t)app));
}

BLOOD_COLD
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

BLOOD_COLD
void blood_gtk_window_set_titlebar(uint64_t win, uint64_t bar) {
    if (win) gtk_window_set_titlebar((gpointer)(uintptr_t)win, (gpointer)(uintptr_t)bar);
}

BLOOD_COLD
uint64_t blood_gtk_header_bar_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_header_bar_new());
}

BLOOD_COLD
void blood_gtk_header_bar_pack_start(uint64_t hb, uint64_t child) {
    if (hb && child) gtk_header_bar_pack_start((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)child);
}

BLOOD_COLD
void blood_gtk_header_bar_pack_end(uint64_t hb, uint64_t child) {
    if (hb && child) gtk_header_bar_pack_end((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)child);
}

BLOOD_COLD
void blood_gtk_header_bar_set_title_widget(uint64_t hb, uint64_t w) {
    if (hb) gtk_header_bar_set_title_widget((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)w);
}

BLOOD_COLD
uint64_t blood_gtk_menu_button_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_menu_button_new());
}

BLOOD_COLD
void blood_gtk_menu_button_set_icon(uint64_t mb, const uint8_t *ptr, size_t len) {
    blood_call_cstr_setter(mb, ptr, len, gtk_menu_button_set_icon_name);
}

BLOOD_COLD
void blood_gtk_menu_button_set_menu(uint64_t mb, uint64_t menu_model) {
    if (mb) gtk_menu_button_set_menu_model((gpointer)(uintptr_t)mb, (gpointer)(uintptr_t)menu_model);
}

// ---- Async GtkFileDialog (Open / Save / Select Folder -> EV_FILE_CHOSEN = 13) ----
typedef struct {
    uint32_t slot;
    uint32_t mode; // 0 = open, 1 = save, 2 = select_folder
} BloodFileDlgCtx;

BLOOD_COLD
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

__attribute__((noinline)) BLOOD_COLD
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

BLOOD_COLD
void blood_gtk_file_dialog_open(uint64_t parent_win, const uint8_t *t_ptr, size_t t_len, uint32_t slot) {
    launch_file_dialog(parent_win, t_ptr, t_len, NULL, 0, slot, 0u);
}

BLOOD_COLD
void blood_gtk_file_dialog_save(
    uint64_t parent_win,
    const uint8_t *t_ptr, size_t t_len,
    const uint8_t *init_ptr, size_t init_len,
    uint32_t slot
) {
    launch_file_dialog(parent_win, t_ptr, t_len, init_ptr, init_len, slot, 1u);
}

BLOOD_COLD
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

static GQuark s_canvas_buf_quark = 0;

BLOOD_COLD
static void blood_canvas_buf_free(gpointer data) {
    BloodCanvasBuf *buf = (BloodCanvasBuf *)data;
    if (!buf) return;
    free(buf->cmds);
    free(buf);
}

BLOOD_COLD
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

BLOOD_COLD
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

BLOOD_COLD
uint64_t blood_gtk_canvas_new(int32_t content_w, int32_t content_h) {
    if (__builtin_expect(s_canvas_buf_quark == 0, 0)) {
        s_canvas_buf_quark = g_quark_from_static_string("blood_canvas_buf");
    }
    gpointer area = gtk_drawing_area_new();
    if (!area) return 0;
    if (content_w > 0) gtk_drawing_area_set_content_width(area, content_w);
    if (content_h > 0) gtk_drawing_area_set_content_height(area, content_h);
    BloodCanvasBuf *buf = (BloodCanvasBuf *)calloc(1, sizeof(BloodCanvasBuf));
    if (buf) {
        g_object_set_qdata_full(area, s_canvas_buf_quark, buf, NULL);
        gtk_drawing_area_set_draw_func(area, on_blood_canvas_draw, buf, blood_canvas_buf_free);
    }
    return (uint64_t)(uintptr_t)g_object_ref_sink(area);
}

BLOOD_COLD
void blood_gtk_canvas_set_size(uint64_t canvas, int32_t content_w, int32_t content_h) {
    if (!canvas) return;
    gpointer area = (gpointer)(uintptr_t)canvas;
    if (content_w > 0) gtk_drawing_area_set_content_width(area, content_w);
    if (content_h > 0) gtk_drawing_area_set_content_height(area, content_h);
}

BLOOD_COLD
void blood_gtk_canvas_set_cmds(uint64_t canvas, const BloodCanvasCmd *cmds, size_t count) {
    if (!canvas) return;
    gpointer area = (gpointer)(uintptr_t)canvas;
    BloodCanvasBuf *buf = (BloodCanvasBuf *)g_object_get_qdata(area, s_canvas_buf_quark);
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
