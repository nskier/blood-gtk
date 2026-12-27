// Headerless C23 shim for GTK4 callbacks, hot SWAR label text, async GtkFileDialog,
// GtkDrawingArea Cairo canvas, GSK screenshot capture, and direct-API compatibility.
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
const char *blood_gtk_cstr_make_cold(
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
    const char *name = blood_gtk_cstr_make_cold((ptr), (len), name##_stack, sizeof(name##_stack), &name##_heap)

#define BLOOD_CSTR_EXIT(name) \
    do {                      \
        if (__builtin_expect(name##_heap != NULL, 0)) free(name##_heap); \
    } while (0)

// ---- Minimal stable GLib / GObject / GTK4 / GDK4 / GSK4 / Cairo C ABI ----
typedef int gboolean;
typedef int gint;
typedef unsigned int guint;
typedef uint32_t GQuark;
typedef void *gpointer;
typedef void (*GCallback)(void);
typedef void (*GClosureNotify)(gpointer data, void *closure);
typedef void (*GDestroyNotify)(gpointer data);
typedef gboolean (*GtkTickCallback)(gpointer widget, gpointer frame_clock, gpointer user_data);
typedef void (*GAsyncReadyCallback)(gpointer source_object, gpointer res, gpointer user_data);
typedef void (*GtkDrawingAreaDrawFunc)(gpointer drawing_area, gpointer cr, int width, int height, gpointer user_data);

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
typedef struct {
    uint32_t domain;
    int32_t code;
    char *message;
} BloodGError;

typedef struct {
    uint64_t g_type;
    uint64_t data[2];
} BloodGValue;

typedef struct {
    float r, g, b, a;
} BloodRGBA;

extern BloodGValue *g_value_init(BloodGValue *value, uint64_t g_type);
extern void g_value_set_string(BloodGValue *value, const char *v_string);
extern const char *g_value_get_string(const BloodGValue *value);
extern void g_value_unset(BloodGValue *value);

extern void g_error_free(BloodGError *error);
extern gpointer g_bytes_new(const void *data, size_t size);
extern void g_bytes_unref(gpointer bytes);
extern gboolean g_application_register(gpointer app, gpointer cancellable, BloodGError **error);
extern void g_application_hold(gpointer app);
extern void g_application_release(gpointer app);
extern char *g_file_get_path(gpointer file);
extern char *g_file_get_uri(gpointer file);

// GTK4 / GDK4 / GSK4 / Cairo symbols genuinely needed by C helpers & callbacks
extern gboolean gtk_init_check(void);
extern GQuark gtk_dialog_error_quark(void);
extern gpointer gdk_display_get_default(void);
extern int64_t gdk_frame_clock_get_frame_time(gpointer clock);

extern gpointer gtk_application_new(const char *app_id, gint flags);
extern void gtk_application_set_accels_for_action(gpointer app, const char *detailed_action, const char *const *accels);

extern void gtk_widget_set_hexpand(gpointer w, gboolean expand);
extern void gtk_widget_set_vexpand(gpointer w, gboolean expand);
extern void gtk_widget_add_css_class(gpointer w, const char *cls);
extern void gtk_widget_remove_css_class(gpointer w, const char *cls);
extern gint gtk_widget_get_width(gpointer w);
extern gint gtk_widget_get_height(gpointer w);
extern gboolean gtk_widget_get_mapped(gpointer w);
extern void gtk_widget_queue_draw(gpointer w);
extern gpointer gtk_widget_get_native(gpointer w);
extern guint gtk_widget_add_tick_callback(gpointer w, GtkTickCallback cb, gpointer user_data, GDestroyNotify notify);

extern void gtk_window_set_title(gpointer win, const char *title);
extern gpointer gtk_box_new(gint orientation, gint spacing);
extern gpointer gtk_scrolled_window_new(void);
extern gpointer gtk_label_new(const char *str);
extern void gtk_label_set_text(gpointer label, const char *str);
extern const char *gtk_label_get_text(gpointer label);
extern gboolean gtk_widget_has_css_class(gpointer widget, const char *css_class);
extern void gtk_list_box_remove(gpointer box, gpointer child);
extern void gtk_list_box_insert(gpointer box, gpointer child, gint position);
extern void gtk_event_controller_set_propagation_phase(gpointer controller, gint phase);

extern gboolean gtk_toggle_button_get_active(gpointer btn);
extern gboolean gtk_switch_get_active(gpointer sw);
extern gboolean gtk_check_button_get_active(gpointer btn);
extern const char *gtk_editable_get_text(gpointer editable);
extern void gtk_editable_set_text(gpointer editable, const char *text);
extern double gtk_range_get_value(gpointer range);
extern double gtk_spin_button_get_value(gpointer spin);
extern guint gtk_widget_get_state_flags(gpointer widget);
extern void gtk_widget_get_color(gpointer widget, BloodRGBA *color);
extern void gtk_widget_add_controller(gpointer widget, gpointer controller);
extern gpointer gtk_gesture_click_new(void);
extern void gtk_gesture_single_set_button(gpointer gesture, guint button);
extern gpointer gtk_drag_source_new(void);
extern void gtk_drag_source_set_actions(gpointer source, gint actions);
extern void gtk_drag_source_set_content(gpointer source, gpointer content);
extern void gtk_drag_source_set_icon(gpointer source, gpointer paintable, gint hot_x, gint hot_y);
extern gpointer gtk_drop_target_new(uint64_t type, gint actions);
extern gpointer gdk_content_provider_new_for_value(const BloodGValue *value);
extern gpointer gtk_widget_paintable_new(gpointer widget);
extern gint gtk_list_box_row_get_index(gpointer row);
extern guint gtk_drop_down_get_selected(gpointer dropdown);
extern gpointer gtk_scrolled_window_get_vadjustment(gpointer sw);
extern gpointer gtk_scrolled_window_get_hadjustment(gpointer sw);
extern double gtk_adjustment_get_value(gpointer adj);
extern double gtk_adjustment_get_upper(gpointer adj);
extern double gtk_adjustment_get_page_size(gpointer adj);
extern gpointer gdk_memory_texture_new(gint width, gint height, gint format, gpointer bytes, size_t stride);
extern gpointer gdk_texture_new_from_bytes(gpointer bytes, BloodGError **error);
extern gint gdk_texture_get_width(gpointer texture);
extern gint gdk_texture_get_height(gpointer texture);
extern void gdk_texture_download(gpointer texture, uint8_t *data, size_t stride);

extern gpointer gtk_css_provider_new(void);
extern void gtk_css_provider_load_from_string(gpointer provider, const char *css);
extern void gtk_style_context_add_provider_for_display(gpointer display, gpointer provider, guint priority);
extern void gtk_style_context_remove_provider_for_display(gpointer display, gpointer provider);
extern gpointer gtk_builder_new(void);
extern gboolean gtk_builder_add_from_string(gpointer builder, const char *buffer, ptrdiff_t length, BloodGError **error);
extern gpointer gtk_builder_get_object(gpointer builder, const char *name);

extern gpointer gtk_file_dialog_new(void);
extern void gtk_file_dialog_set_title(gpointer dlg, const char *title);
extern void gtk_file_dialog_set_initial_name(gpointer dlg, const char *name);
extern void gtk_file_dialog_open(gpointer dlg, gpointer parent, gpointer cancellable, GAsyncReadyCallback cb, gpointer data);
extern gpointer gtk_file_dialog_open_finish(gpointer dlg, gpointer res, BloodGError **err);
extern void gtk_file_dialog_save(gpointer dlg, gpointer parent, gpointer cancellable, GAsyncReadyCallback cb, gpointer data);
extern gpointer gtk_file_dialog_save_finish(gpointer dlg, gpointer res, BloodGError **err);
extern void gtk_file_dialog_select_folder(gpointer dlg, gpointer parent, gpointer cancellable, GAsyncReadyCallback cb, gpointer data);
extern gpointer gtk_file_dialog_select_folder_finish(gpointer dlg, gpointer res, BloodGError **err);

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
__attribute__((noinline)) BLOOD_COLD
uint64_t blood_gtk_connect_slot(uint64_t obj, const char *sig, GCallback cb, uint32_t slot) {
    if (!obj) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)obj, sig, cb, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

BLOOD_COLD
static void on_clicked(gpointer widget, gpointer user_data) {
    (void)widget;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(1u, (uint32_t)(uintptr_t)user_data, 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_switch_active(gpointer sw, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(2u, (uint32_t)(uintptr_t)user_data, gtk_switch_get_active(sw) ? 1 : 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_toggle_toggled(gpointer btn, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(2u, (uint32_t)(uintptr_t)user_data, gtk_toggle_button_get_active(btn) ? 1 : 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_check_toggled(gpointer btn, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(2u, (uint32_t)(uintptr_t)user_data, gtk_check_button_get_active(btn) ? 1 : 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_editable_changed(gpointer editable, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    const char *txt = gtk_editable_get_text(editable);
    blood_gobj_push_event_cstr(3u, (uint32_t)(uintptr_t)user_data, 0, 0, txt != NULL ? txt : "");
}

BLOOD_COLD
static void on_range_value_changed(gpointer range, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    double val = gtk_range_get_value(range);
    int64_t bits = 0;
    memcpy(&bits, &val, sizeof(double));
    blood_gobj_push_event(4u, (uint32_t)(uintptr_t)user_data, bits, 0, NULL, 0);
}

BLOOD_COLD
static void on_listbox_row_selected(gpointer lb, gpointer row, gpointer user_data) {
    (void)lb;
    if (blood_gobj_is_suppressed()) return;
    int64_t idx = row != NULL ? (int64_t)gtk_list_box_row_get_index(row) : -1;
    blood_gobj_push_event(5u, (uint32_t)(uintptr_t)user_data, idx, 0, NULL, 0);
}

BLOOD_COLD
static gboolean on_close_request(gpointer win, gpointer user_data) {
    (void)win;
    blood_gobj_push_event(7u, (uint32_t)(uintptr_t)user_data, 0, 0, NULL, 0);
    return 0;
}

static gboolean on_frame_tick(gpointer widget, gpointer clock, gpointer user_data) {
    (void)widget;
    int64_t us = gdk_frame_clock_get_frame_time(clock);
    blood_gobj_push_event(10u, (uint32_t)(uintptr_t)user_data, us, 0, NULL, 0);
    return 1;
}

BLOOD_COLD
static gboolean on_first_frame_tick(gpointer widget, gpointer clock, gpointer user_data) {
    (void)widget;
    int64_t us = gdk_frame_clock_get_frame_time(clock);
    blood_gobj_push_event(10u, (uint32_t)(uintptr_t)user_data, us, 0, NULL, 0);
    return 0; // G_SOURCE_REMOVE (one-shot)
}

BLOOD_COLD
static void on_entry_activated(gpointer editable, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    const char *txt = gtk_editable_get_text(editable);
    blood_gobj_push_event_cstr(18u, (uint32_t)(uintptr_t)user_data, 0, 0, txt != NULL ? txt : "");
}

BLOOD_COLD
static void on_dropdown_selected(gpointer dd, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(5u, (uint32_t)(uintptr_t)user_data, (int64_t)gtk_drop_down_get_selected(dd), 0, NULL, 0);
}

BLOOD_COLD
static void on_adj_value_changed(gpointer adj, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    double val = gtk_adjustment_get_value(adj);
    double max_scroll = gtk_adjustment_get_upper(adj) - gtk_adjustment_get_page_size(adj);
    if (max_scroll < 0.0) max_scroll = 0.0;
    int64_t a_bits = 0, b_bits = 0;
    memcpy(&a_bits, &val, sizeof(double));
    memcpy(&b_bits, &max_scroll, sizeof(double));
    blood_gobj_push_event(19u, (uint32_t)(uintptr_t)user_data, a_bits, b_bits, NULL, 0);
}

BLOOD_COLD
static void on_app_activate(gpointer app, gpointer user_data) {
    (void)app;
    blood_gobj_push_event(23u, (uint32_t)(uintptr_t)user_data, 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_spin_button_value_changed(gpointer spin, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    double val = gtk_spin_button_get_value(spin);
    int64_t bits = 0;
    memcpy(&bits, &val, sizeof(double));
    blood_gobj_push_event(4u, (uint32_t)(uintptr_t)user_data, bits, 0, NULL, 0);
}

BLOOD_COLD
static void on_state_flags_changed(gpointer widget, guint prev_flags, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    guint cur = gtk_widget_get_state_flags(widget);
    blood_gobj_push_event(27u, (uint32_t)(uintptr_t)user_data, (int64_t)cur, (int64_t)prev_flags, NULL, 0);
}

BLOOD_COLD
static void on_gesture_click_pressed(gpointer gesture, gint n_press, double x, double y, gpointer user_data) {
    (void)gesture;
    if (blood_gobj_is_suppressed()) return;
    float fx = (float)x;
    float fy = (float)y;
    uint32_t bx = 0, by = 0;
    memcpy(&bx, &fx, sizeof(uint32_t));
    memcpy(&by, &fy, sizeof(uint32_t));
    int64_t packed = (int64_t)(((uint64_t)bx << 32) | (uint64_t)by);
    blood_gobj_push_event(25u, (uint32_t)(uintptr_t)user_data, (int64_t)n_press, packed, NULL, 0);
}

typedef struct {
    int64_t target_tag;
    uint32_t drop_slot;
    uint32_t motion_slot;
    int32_t actions;
} BloodDropCtx;

static GQuark g_drop_ctx_q = 0;

BLOOD_COLD
static int64_t pack_xy_f32(double x, double y) {
    float fx = (float)x;
    float fy = (float)y;
    uint32_t bx = 0, by = 0;
    memcpy(&bx, &fx, sizeof(uint32_t));
    memcpy(&by, &fy, sizeof(uint32_t));
    return (int64_t)(((uint64_t)bx << 32) | (uint64_t)by);
}

BLOOD_COLD
static gboolean on_drop_received(gpointer target, const BloodGValue *val, double x, double y, gpointer user_data) {
    (void)target;
    BloodDropCtx *ctx = (BloodDropCtx *)user_data;
    if (!ctx || !val) return 0;
    const char *s = g_value_get_string(val);
    if (!s) return 0;
    blood_gobj_push_event_cstr(26u, ctx->drop_slot, ctx->target_tag, pack_xy_f32(x, y), s);
    return 1;
}

BLOOD_COLD
static gint on_drop_motion(gpointer target, double x, double y, gpointer user_data) {
    (void)target;
    BloodDropCtx *ctx = (BloodDropCtx *)user_data;
    if (!ctx) return 0;
    if (ctx->motion_slot != 0u) {
        blood_gobj_push_event(32u, ctx->motion_slot, ctx->target_tag, pack_xy_f32(x, y), NULL, 0);
    }
    return ctx->actions;
}

BLOOD_COLD
static void on_drop_leave(gpointer target, gpointer user_data) {
    (void)target;
    BloodDropCtx *ctx = (BloodDropCtx *)user_data;
    if (!ctx || ctx->motion_slot == 0u) return;
    blood_gobj_push_event(33u, ctx->motion_slot, ctx->target_tag, 0, NULL, 0);
}

// ---- Hot SWAR label setter (zero callee-save spills, zero PLT memcpy/memchr!) ----
__attribute__((noinline)) BLOOD_COLD
static void blood_gtk_label_set_text_slow(gpointer lbl, const uint8_t *ptr, size_t len) {
    char stack[512];
    char *heap = NULL;
    const char *s = blood_gtk_cstr_make_cold(ptr, len, stack, sizeof(stack), &heap);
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
int32_t blood_gtk_label_set_text_if_changed(uint64_t lbl, const uint8_t *ptr, size_t len) {
    if (!lbl) return 0;
    gpointer p_lbl = (gpointer)(uintptr_t)lbl;
    const char *cur = gtk_label_get_text(p_lbl);
    if (cur != NULL) {
        size_t cur_len = strlen(cur);
        if (cur_len == len && (len == 0 || (ptr != NULL && memcmp(cur, ptr, len) == 0))) {
            return 0;
        }
    }
    blood_gtk_label_set_text(lbl, ptr, len);
    return 1;
}

BLOOD_COLD
void blood_gtk_listbox_move_row(uint64_t lb, uint64_t row, int32_t index) {
    if (!lb || !row) return;
    gpointer plb = (gpointer)(uintptr_t)lb;
    gpointer prow = (gpointer)(uintptr_t)row;
    (void)g_object_ref(prow);
    gtk_list_box_remove(plb, prow);
    gtk_list_box_insert(plb, prow, index);
    g_object_unref(prow);
}

// ---- Minimal direct-API compatibility wrappers (used by bench/blood-direct & examples/plain-gtk) ----
BLOOD_COLD
void blood_gtk_widget_set_expand(uint64_t w, int32_t hexpand, int32_t vexpand) {
    if (!w) return;
    gpointer p = (gpointer)(uintptr_t)w;
    gtk_widget_set_hexpand(p, hexpand ? 1 : 0);
    gtk_widget_set_vexpand(p, vexpand ? 1 : 0);
}

BLOOD_COLD
void blood_gtk_widget_add_css_class(uint64_t w, const uint8_t *ptr, size_t len) {
    if (!w || len == 0) return;
    BLOOD_CSTR_ENTER(ptr, len, cls);
    gtk_widget_add_css_class((gpointer)(uintptr_t)w, cls);
    BLOOD_CSTR_EXIT(cls);
}

BLOOD_COLD
void blood_gtk_widget_remove_css_class(uint64_t w, const uint8_t *ptr, size_t len) {
    if (!w || len == 0) return;
    BLOOD_CSTR_ENTER(ptr, len, cls);
    gtk_widget_remove_css_class((gpointer)(uintptr_t)w, cls);
    BLOOD_CSTR_EXIT(cls);
}

BLOOD_COLD
void blood_gtk_window_set_title(uint64_t win, const uint8_t *ptr, size_t len) {
    if (!win) return;
    BLOOD_CSTR_ENTER(ptr, len, s);
    gtk_window_set_title((gpointer)(uintptr_t)win, s);
    BLOOD_CSTR_EXIT(s);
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
uint64_t blood_gtk_box_new(int32_t orientation, int32_t spacing) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_box_new(orientation, spacing));
}

BLOOD_COLD
uint64_t blood_gtk_scrolled_window_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(gtk_scrolled_window_new());
}

BLOOD_COLD
uint64_t blood_gtk_label_new(const uint8_t *ptr, size_t len) {
    BLOOD_CSTR_ENTER(ptr, len, s);
    gpointer w = gtk_label_new(s);
    BLOOD_CSTR_EXIT(s);
    return (uint64_t)(uintptr_t)g_object_ref_sink(w);
}

// ---- Signal connection helpers ----
BLOOD_COLD
uint32_t blood_gtk_widget_add_tick(uint64_t w, uint32_t slot) {
    if (!w) return 0;
    return (uint32_t)gtk_widget_add_tick_callback(
        (gpointer)(uintptr_t)w, on_frame_tick, (gpointer)(uintptr_t)slot, NULL
    );
}

BLOOD_COLD
uint64_t blood_gtk_window_connect_close(uint64_t win, uint32_t slot) {
    return blood_gtk_connect_slot(win, "close-request", (GCallback)on_close_request, slot);
}

BLOOD_COLD
uint64_t blood_gtk_button_connect_clicked(uint64_t btn, uint32_t slot) {
    return blood_gtk_connect_slot(btn, "clicked", (GCallback)on_clicked, slot);
}

BLOOD_COLD
uint64_t blood_gtk_connect_widget(uint64_t obj, uint32_t kind, uint32_t slot) {
    static const struct { const char *sig; GCallback cb; } tbl[12] = {
        { "toggled",             (GCallback)on_toggle_toggled },
        { "notify::active",      (GCallback)on_switch_active },
        { "toggled",             (GCallback)on_check_toggled },
        { "changed",             (GCallback)on_editable_changed },
        { "search-changed",      (GCallback)on_editable_changed },
        { "value-changed",       (GCallback)on_range_value_changed },
        { "row-selected",        (GCallback)on_listbox_row_selected },
        { "activate",            (GCallback)on_entry_activated },
        { "notify::selected",    (GCallback)on_dropdown_selected },
        { "activate",            (GCallback)on_app_activate },
        { "value-changed",       (GCallback)on_spin_button_value_changed },
        { "state-flags-changed", (GCallback)on_state_flags_changed },
    };
    if (kind < 1u || kind > 12u) return 0;
    return blood_gtk_connect_slot(obj, tbl[kind - 1u].sig, tbl[kind - 1u].cb, slot);
}

BLOOD_COLD
uint64_t blood_gtk_widget_connect_click_phase(uint64_t w, uint32_t button, int32_t phase, uint32_t slot) {
    if (!w) return 0;
    gpointer gesture = gtk_gesture_click_new();
    if (!gesture) return 0;
    gtk_gesture_single_set_button(gesture, button);
    gtk_event_controller_set_propagation_phase(gesture, phase);
    uint64_t hid = blood_gtk_connect_slot((uint64_t)(uintptr_t)gesture, "pressed", (GCallback)on_gesture_click_pressed, slot);
    gtk_widget_add_controller((gpointer)(uintptr_t)w, gesture);
    return hid;
}

BLOOD_COLD
uint64_t blood_gtk_widget_connect_click(uint64_t w, uint32_t button, uint32_t slot) {
    return blood_gtk_widget_connect_click_phase(w, button, 2 /* GTK_PHASE_BUBBLE */, slot);
}

BLOOD_COLD
void blood_gtk_widget_add_drag_source(
    uint64_t w, const uint8_t *payload_ptr, size_t payload_len, uint64_t icon_w, int32_t actions
) {
    if (!w || !payload_ptr || payload_len == 0) return;
    BLOOD_CSTR_ENTER(payload_ptr, payload_len, payload);
    gpointer src = gtk_drag_source_new();
    if (src) {
        gtk_drag_source_set_actions(src, actions);
        BloodGValue gv = {0};
        g_value_init(&gv, 64UL); // G_TYPE_STRING
        g_value_set_string(&gv, payload);
        gpointer prov = gdk_content_provider_new_for_value(&gv);
        if (prov) {
            gtk_drag_source_set_content(src, prov);
            g_object_unref(prov);
        }
        g_value_unset(&gv);
        if (icon_w) {
            gpointer wp = gtk_widget_paintable_new((gpointer)(uintptr_t)icon_w);
            if (wp) {
                gtk_drag_source_set_icon(src, wp, 16, 16);
                g_object_unref(wp);
            }
        }
        gtk_widget_add_controller((gpointer)(uintptr_t)w, src);
    }
    BLOOD_CSTR_EXIT(payload);
}

BLOOD_COLD
void blood_gtk_widget_add_drop_target_motion(
    uint64_t w, int64_t target_tag, uint32_t drop_slot, uint32_t motion_slot, int32_t actions
) {
    if (!w || (drop_slot == 0u && motion_slot == 0u)) return;
    gpointer dt = gtk_drop_target_new(64UL, actions); // G_TYPE_STRING
    if (!dt) return;
    BloodDropCtx *ctx = (BloodDropCtx *)malloc(sizeof(BloodDropCtx));
    if (!ctx) {
        g_object_unref(dt);
        return;
    }
    ctx->target_tag = target_tag;
    ctx->drop_slot = drop_slot;
    ctx->motion_slot = motion_slot;
    ctx->actions = actions;
    if (!g_drop_ctx_q) g_drop_ctx_q = g_quark_from_static_string("blood-drop-ctx");
    g_object_set_qdata_full(dt, g_drop_ctx_q, ctx, free);
    if (drop_slot != 0u) {
        (void)g_signal_connect_data(dt, "drop", (GCallback)on_drop_received, ctx, NULL, 0);
    }
    if (motion_slot != 0u) {
        (void)g_signal_connect_data(dt, "motion", (GCallback)on_drop_motion, ctx, NULL, 0);
        (void)g_signal_connect_data(dt, "leave", (GCallback)on_drop_leave, ctx, NULL, 0);
    }
    gtk_widget_add_controller((gpointer)(uintptr_t)w, dt);
}

BLOOD_COLD
void blood_gtk_widget_add_drop_target(uint64_t w, int64_t target_tag, uint32_t slot, int32_t actions) {
    blood_gtk_widget_add_drop_target_motion(w, target_tag, slot, 0u, actions);
}

BLOOD_COLD
void blood_gtk_widget_get_color(uint64_t w, float *out_rgba, size_t len) {
    if (!out_rgba || len < 4u) return;
    BloodRGBA c = { 0.0f, 0.0f, 0.0f, 1.0f };
    if (w) gtk_widget_get_color((gpointer)(uintptr_t)w, &c);
    out_rgba[0] = c.r;
    out_rgba[1] = c.g;
    out_rgba[2] = c.b;
    out_rgba[3] = c.a;
}

BLOOD_COLD
uint64_t blood_gtk_css_provider_new(uint32_t priority) {
    gpointer prov = gtk_css_provider_new();
    if (!prov) return 0;
    gpointer display = gdk_display_get_default();
    if (display) {
        gtk_style_context_add_provider_for_display(display, prov, priority);
    }
    return (uint64_t)(uintptr_t)prov;
}

BLOOD_COLD
void blood_gtk_css_provider_load(uint64_t prov, const uint8_t *ptr, size_t len) {
    if (!prov) return;
    BLOOD_CSTR_ENTER(ptr, len, css);
    gtk_css_provider_load_from_string((gpointer)(uintptr_t)prov, len > 0 ? css : "");
    BLOOD_CSTR_EXIT(css);
}

BLOOD_COLD
void blood_gtk_css_provider_remove(uint64_t prov) {
    if (!prov) return;
    gpointer display = gdk_display_get_default();
    if (display) {
        gtk_style_context_remove_provider_for_display(display, (gpointer)(uintptr_t)prov);
    }
}

BLOOD_COLD
uint32_t blood_gtk_widget_connect_first_frame(uint64_t w, uint32_t slot) {
    if (!w) return 0;
    return (uint32_t)gtk_widget_add_tick_callback(
        (gpointer)(uintptr_t)w, on_first_frame_tick, (gpointer)(uintptr_t)slot, NULL
    );
}

BLOOD_COLD
uint64_t blood_gtk_scrolled_connect_scroll(uint64_t sw, int32_t horizontal, uint32_t slot) {
    if (!sw) return 0;
    gpointer p = (gpointer)(uintptr_t)sw;
    gpointer adj = horizontal ? gtk_scrolled_window_get_hadjustment(p) : gtk_scrolled_window_get_vadjustment(p);
    if (!adj) return 0;
    return blood_gtk_connect_slot((uint64_t)(uintptr_t)adj, "value-changed", (GCallback)on_adj_value_changed, slot);
}

BLOOD_COLD
size_t blood_gtk_editable_get_text(uint64_t ed, uint8_t *dst, size_t cap) {
    if (!ed || !dst || cap == 0) return 0;
    const char *txt = gtk_editable_get_text((gpointer)(uintptr_t)ed);
    if (!txt) return 0;
    size_t n = strlen(txt);
    if (n > cap) n = cap;
    if (n > 0) memcpy(dst, txt, n);
    return n;
}

// ---- GdkTexture creation (memory pixels + encoded bytes) & pixel download ----
BLOOD_COLD
uint64_t blood_gtk_texture_from_pixels(
    const uint8_t *pixels, size_t len, int32_t width, int32_t height, int32_t format, size_t stride
) {
    if (!pixels || width <= 0 || height <= 0 || stride == 0) return 0;
    size_t h = (size_t)height;
    if (h > SIZE_MAX / stride) return 0;
    size_t need = h * stride;
    if (len < need) return 0;
    gpointer bytes = g_bytes_new(pixels, need);
    if (!bytes) return 0;
    gpointer tex = gdk_memory_texture_new(width, height, format, bytes, stride);
    g_bytes_unref(bytes);
    return (uint64_t)(uintptr_t)tex;
}

BLOOD_COLD
uint64_t blood_gtk_texture_from_encoded(const uint8_t *data, size_t len) {
    if (!data || len == 0) return 0;
    gpointer bytes = g_bytes_new(data, len);
    if (!bytes) return 0;
    BloodGError *err = NULL;
    gpointer tex = gdk_texture_new_from_bytes(bytes, &err);
    g_bytes_unref(bytes);
    if (err != NULL) {
        g_error_free(err);
    }
    return (uint64_t)(uintptr_t)tex;
}

BLOOD_COLD
int32_t blood_gtk_texture_download(uint64_t tex, uint8_t *out, size_t out_cap, size_t stride) {
    if (!tex || !out || stride == 0) return 0;
    gpointer p = (gpointer)(uintptr_t)tex;
    int32_t w = gdk_texture_get_width(p);
    int32_t h = gdk_texture_get_height(p);
    if (w <= 0 || h <= 0) return 0;
    size_t min_stride = (size_t)w * 4u;
    if (stride < min_stride) return 0;
    size_t hu = (size_t)h;
    if (hu > SIZE_MAX / stride) return 0;
    if (out_cap < hu * stride) return 0;
    gdk_texture_download(p, out, stride);
    return 1;
}

// ---- Plain GTK4 Application, CSS, Builder from_string / get_object ----
__attribute__((noinline)) BLOOD_COLD
uint64_t blood_gtk_app_finish(gpointer app) {
    if (!app) return 0;
    BloodGError *err = NULL;
    if (!g_application_register(app, NULL, &err)) {
        if (err) g_error_free(err);
        g_object_unref(app);
        return 0;
    }
    if (err) g_error_free(err);
    g_application_hold(app);
    return (uint64_t)(uintptr_t)app;
}

BLOOD_COLD
uint64_t blood_gtk_app_new(const uint8_t *id_ptr, size_t id_len, int32_t flags) {
    if (!gtk_init_check()) return 0;
    BLOOD_CSTR_ENTER(id_ptr, id_len, app_id);
    gpointer app = gtk_application_new(id_len > 0 ? app_id : NULL, flags);
    BLOOD_CSTR_EXIT(app_id);
    return blood_gtk_app_finish(app);
}

BLOOD_COLD
void blood_gtk_app_release(uint64_t app) {
    if (app) g_application_release((gpointer)(uintptr_t)app);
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

static gpointer g_last_css_provider = NULL;
static gpointer g_last_css_display = NULL;

BLOOD_COLD
void blood_gtk_apply_css(const uint8_t *ptr, size_t len) {
    gpointer display = gdk_display_get_default();
    if (!display) return;
    if (g_last_css_provider != NULL && g_last_css_display == display) {
        gtk_style_context_remove_provider_for_display(display, g_last_css_provider);
        g_object_unref(g_last_css_provider);
        g_last_css_provider = NULL;
        g_last_css_display = NULL;
    }
    if (len == 0) return;
    BLOOD_CSTR_ENTER(ptr, len, css);
    gpointer prov = gtk_css_provider_new();
    gtk_css_provider_load_from_string(prov, css);
    gtk_style_context_add_provider_for_display(display, prov, 600u);
    g_last_css_provider = prov; // retained until replaced so removal is clean
    g_last_css_display = display;
    BLOOD_CSTR_EXIT(css);
}

BLOOD_COLD
uint64_t blood_gtk_builder_from_string(const uint8_t *ptr, size_t len) {
    if (ptr == NULL || len == 0) return 0;
    gpointer builder = gtk_builder_new();
    if (!builder) return 0;
    BloodGError *err = NULL;
    gboolean ok = gtk_builder_add_from_string(builder, (const char *)ptr, (ptrdiff_t)len, &err);
    if (!ok) {
        if (err) g_error_free(err);
        g_object_unref(builder);
        return 0;
    }
    if (err) g_error_free(err);
    return (uint64_t)(uintptr_t)builder;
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

// ---- Real GSK Widget Screenshot Capture ----
BLOOD_COLD
int32_t blood_gtk_screenshot_widget(uint64_t widget_u64, const uint8_t *path_ptr, size_t path_len) {
    if (!widget_u64 || path_len == 0) return -1;
    gpointer widget = (gpointer)(uintptr_t)widget_u64;

    for (int i = 0; i < 150; ++i) {
        while (g_main_context_pending(NULL)) {
            g_main_context_iteration(NULL, 0);
        }
        if (gtk_widget_get_mapped(widget) && gtk_widget_get_width(widget) > 0 && gtk_widget_get_height(widget) > 0) {
            if (i >= 15) break;
        }
        g_usleep(10000UL);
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

    BloodGError *err = NULL;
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
        if (path == NULL) {
            path = g_file_get_uri(file);
        }
        blood_gobj_push_event_cstr(13u, slot, 1, (int64_t)mode, path ? path : "");
        g_free(path);
        g_object_unref(file);
    } else {
        // Distinguish user cancel/dismiss (a=0) from genuine dialog errors (a=-1, text=message).
        bool is_dismissed = (err == NULL)
            || (err->domain == gtk_dialog_error_quark() && (err->code == 1 || err->code == 2));
        if (is_dismissed) {
            blood_gobj_push_event(13u, slot, 0, (int64_t)mode, NULL, 0);
        } else {
            blood_gobj_push_event_cstr(13u, slot, -1, (int64_t)mode, err->message ? err->message : "file dialog failed");
        }
    }
    if (err != NULL) {
        g_error_free(err);
    }
    g_object_unref(source);
}

BLOOD_COLD
void blood_gtk_file_dialog(
    uint64_t parent_win,
    uint32_t mode,
    const uint8_t *title_ptr, size_t title_len,
    const uint8_t *init_ptr, size_t init_len,
    uint32_t slot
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
            cairo_set_line_cap(cr, 1);
            cairo_set_line_width(cr, (double)(c->p0 > 0.0f ? c->p0 : 2.0f));
            cairo_move_to(cr, (double)c->x, (double)c->y);
            cairo_line_to(cr, (double)c->w, (double)c->h);
            cairo_stroke(cr);
        } else if (c->kind == 4u) {
            cairo_set_line_cap(cr, 1);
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
