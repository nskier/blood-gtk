/* ASan + UBSan native harness testing the headerless C23 shims directly against live
 * GLib, GTK4, and Libadwaita under G_DEBUG=fatal-criticals,fatal-warnings. */
#include <assert.h>
#include <cairo/cairo.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct BloodRawEvent {
    uint32_t kind;
    uint32_t slot;
    int64_t a;
    int64_t b;
    uint32_t text_off;
    uint32_t text_len;
} BloodRawEvent;

extern void blood_gobj_reset_queue(void);
extern void blood_gobj_push_event(uint32_t kind, uint32_t slot, int64_t a, int64_t b,
                                  const char *text, size_t text_len);
extern size_t blood_gobj_drain_events(BloodRawEvent *out_events, size_t out_cap,
                                      uint8_t *out_text, size_t out_text_cap,
                                      size_t *out_text_written);
extern uint64_t blood_gobj_dropped_events(void);
extern uint64_t blood_gobj_poll_events(int32_t, BloodRawEvent *, size_t, uint8_t *, size_t, uint64_t *);
extern uint32_t blood_gobj_idle_wake(uint32_t, int64_t);
extern int32_t blood_gobj_is_a(void *obj, const uint8_t *type_name, size_t len);
extern void blood_gobj_unref(void *obj);

extern void *blood_gtk_builder_from_string(const uint8_t *xml, size_t len);
extern void *gtk_builder_get_object(void *builder, const char *name);
extern int32_t gtk_init_check(void);
extern void adw_init(void);
extern void *gtk_check_button_new_with_label(const char *label);
extern void gtk_check_button_set_label(void *btn, const char *label);
extern const char *gtk_check_button_get_label(void *btn);
extern void *g_object_ref_sink(void *obj);
extern void *adw_preferences_page_new(void);
extern void *adw_preferences_group_new(void);
extern void adw_preferences_page_add(void *page, void *group);
extern void adw_preferences_page_remove(void *page, void *group);
extern void *adw_view_stack_new(void);
extern void *adw_view_stack_add_titled_with_icon(void *stack, void *child, const char *name,
                                                 const char *title, const char *icon);
extern void *adw_view_stack_get_page(void *stack, void *child);
extern void adw_view_stack_page_set_title(void *page, const char *title);
extern const char *adw_view_stack_page_get_title(void *page);
extern void adw_view_stack_page_set_icon_name(void *page, const char *icon);
extern void *gtk_box_new(int32_t orient, int32_t spacing);

/* VList model internals tested directly against GListModel contract */
extern void *blood_gtk_vlist_new(uint32_t activate_slot);
extern void blood_gtk_vlist_set_rows(void *lv, const uint8_t *data, size_t len);
extern void *gtk_list_view_get_model(void *lv);
extern void *gtk_single_selection_get_model(void *sel);
extern uint32_t g_list_model_get_n_items(void *model);
extern void *g_list_model_get_item(void *model, uint32_t position);
extern void *gtk_single_selection_new(void *model);
extern void gtk_list_view_set_model(void *lv, void *model);

/* Media, overlay, navigation, dialog, and scroll/activate/pop hooks */
extern uint64_t blood_gtk_texture_from_pixels(const uint8_t *pixels, size_t len, int32_t w, int32_t h, int32_t fmt, size_t stride);
extern uint64_t blood_gtk_texture_from_encoded(const uint8_t *data, size_t len);
extern int32_t blood_gtk_texture_download(uint64_t tex, uint8_t *out, size_t out_cap, size_t stride);
extern int32_t gdk_texture_get_width(void *tex);
extern int32_t gdk_texture_get_height(void *tex);
extern void *gtk_picture_new(void);
extern void gtk_picture_set_paintable(void *pic, void *paintable);
extern void gtk_picture_set_content_fit(void *pic, int32_t fit);
extern void *gtk_overlay_new(void);
extern void gtk_overlay_set_child(void *ov, void *child);
extern void gtk_overlay_add_overlay(void *ov, void *child);
extern void gtk_overlay_set_measure_overlay(void *ov, void *child, int32_t measure);
extern void gtk_overlay_set_clip_overlay(void *ov, void *child, int32_t clip);
extern void *gtk_scrolled_window_new(void);
extern void *gtk_scrolled_window_get_vadjustment(void *sw);
extern void gtk_adjustment_configure(void *adj, double val, double lo, double hi, double step, double page_inc, double page_sz);
extern void gtk_adjustment_set_value(void *adj, double val);
extern uint64_t blood_gtk_scrolled_connect_scroll(uint64_t sw, int32_t horizontal, uint32_t slot);
extern void *gtk_entry_new(void);
extern void gtk_editable_set_text(void *ed, const char *txt);
extern size_t blood_gtk_editable_get_text(uint64_t ed, uint8_t *dst, size_t cap);
extern uint64_t blood_gtk_connect_widget(uint64_t obj, uint32_t kind, uint32_t slot);
extern void g_signal_emit_by_name(void *instance, const char *detailed_signal, ...);

extern void *adw_navigation_view_new(void);
extern void *adw_navigation_page_new_with_tag(void *child, const char *title, const char *tag);
extern void adw_navigation_view_add(void *nv, void *page);
extern void adw_navigation_view_push(void *nv, void *page);
extern int32_t adw_navigation_view_pop(void *nv);
extern size_t blood_adw_nav_page_get_title(uint64_t page, uint8_t *dst, size_t cap);
extern size_t blood_adw_nav_page_get_tag(uint64_t page, uint8_t *dst, size_t cap);
extern uint64_t blood_adw_connect_widget(uint64_t obj, uint32_t kind, uint32_t slot);
extern void *adw_dialog_new(void);
extern void *adw_preferences_dialog_new(void);
extern void *adw_breakpoint_bin_new(void);
extern void blood_adw_breakpoint_bin_add_max_width(uint64_t bin, int32_t max_px, uint32_t slot);
extern void *adw_wrap_box_new(void);
extern void adw_wrap_box_append(void *wb, void *child);
extern void adw_wrap_box_remove_all(void *wb);
extern void *adw_avatar_new(int32_t size, const char *text, int32_t show_initials);
extern void *adw_password_entry_row_new(void);
extern void *adw_view_switcher_new(void);
extern void adw_view_switcher_set_policy(void *sw, int32_t policy);

/* Gestures, DnD, hover, color, replaceable CSS, SpinButton */
extern uint64_t blood_gtk_widget_connect_click(uint64_t w, uint32_t button, uint32_t slot);
extern uint64_t blood_gtk_widget_connect_click_phase(uint64_t w, uint32_t button, int32_t phase, uint32_t slot);
extern void blood_gtk_widget_add_drag_source(uint64_t w, const uint8_t *payload, size_t len, uint64_t icon_w, int32_t actions);
extern void blood_gtk_widget_add_drop_target(uint64_t w, int64_t target_tag, uint32_t slot, int32_t actions);
extern void blood_gtk_widget_add_drop_target_motion(uint64_t w, int64_t target_tag, uint32_t drop_slot, uint32_t motion_slot, int32_t actions);
extern void blood_gtk_widget_get_color(uint64_t w, float *out_rgba, size_t len);
extern int32_t blood_gtk_label_set_text_if_changed(uint64_t lbl, const uint8_t *ptr, size_t len);
extern void blood_gtk_listbox_move_row(uint64_t lb, uint64_t row, int32_t index);
extern void *gtk_label_new(const char *s);
extern void *gtk_list_box_new(void);
extern void *gtk_list_box_row_new(void);
extern void gtk_list_box_append(void *lb, void *child);
extern void *gtk_list_box_get_row_at_index(void *lb, int32_t idx);
extern void blood_adw_view_stack_reorder_pages(uint64_t stack, const uint64_t *children, size_t len);
extern void adw_view_stack_set_visible_child_name(void *stack, const char *name);
extern const char *adw_view_stack_get_visible_child_name(void *stack);
extern void adw_view_stack_page_set_badge_number(void *page, uint32_t badge);
extern uint32_t adw_view_stack_page_get_badge_number(void *page);
extern void adw_view_stack_page_set_needs_attention(void *page, int32_t attn);
extern int32_t adw_view_stack_page_get_needs_attention(void *page);
extern uint64_t blood_gtk_css_provider_new(uint32_t priority);
extern void blood_gtk_css_provider_load(uint64_t prov, const uint8_t *ptr, size_t len);
extern void blood_gtk_css_provider_remove(uint64_t prov);
extern void *gtk_spin_button_new_with_range(double min, double max, double step);
extern void gtk_spin_button_set_value(void *sb, double val);

/* GPU GSK Scene Paintable */
typedef struct {
    float offset;
    float r, g, b, a;
} TestColorStop;

typedef struct {
    uint64_t handle;
    uint32_t kind;
    uint16_t stop_off;
    uint16_t stop_len;
    float x, y, w, h;
    float p0, p1, p2, p3;
    float r, g, b, a;
} TestSceneCmd;

extern uint64_t blood_gtk_scene_new(uint32_t resize_slot);
extern void blood_gtk_scene_set_size(uint64_t scene, int32_t width, int32_t height);
extern void blood_gtk_scene_submit(uint64_t scene, const TestSceneCmd *cmds, size_t cmd_len, const TestColorStop *stops, size_t stop_len);
extern void *gtk_snapshot_new(void);
extern void *gtk_snapshot_free_to_node(void *snap);
extern void gsk_render_node_unref(void *node);
extern void gdk_paintable_snapshot(void *paintable, void *snap, double width, double height);
extern int32_t gdk_paintable_get_intrinsic_width(void *paintable);
extern int32_t gdk_paintable_get_intrinsic_height(void *paintable);
extern void gsk_render_node_draw(void *node, cairo_t *cr);

static void scene_pixels(uint64_t scene, uint32_t *pixels, int width, int height) {
    void *snap = gtk_snapshot_new();
    gdk_paintable_snapshot((void *)(uintptr_t)scene, snap, width, height);
    void *node = gtk_snapshot_free_to_node(snap);
    assert(node);
    memset(pixels, 0, (size_t)width * height * sizeof(*pixels));
    cairo_surface_t *surface = cairo_image_surface_create_for_data(
        (unsigned char *)pixels, CAIRO_FORMAT_ARGB32, width, height, 4 * width);
    cairo_t *cr = cairo_create(surface);
    gsk_render_node_draw(node, cr);
    assert(cairo_status(cr) == CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_flush(surface);
    cairo_surface_destroy(surface);
    gsk_render_node_unref(node);
}

static void test_retained_scene(void) {
    uint64_t parent = blood_gtk_scene_new(0);
    uint64_t child = blood_gtk_scene_new(0);
    TestSceneCmd commands[64] = {0};
    uint32_t pixels[64];
    for (unsigned i = 0; i < 64; ++i) {
        commands[i] = (TestSceneCmd){ .x = (float)(i % 8), .y = (float)(i / 8), .w = 1, .h = 1, .r = 1, .a = 1 };
    }
    blood_gtk_scene_submit(child, commands, 64, NULL, 0);
    for (int i = 0; i < 3; ++i) {
        scene_pixels(child, pixels, 8, 8);
        for (int j = 0; j < 64; ++j) assert(pixels[j] == 0xffff0000u);
    }
    /* A nested paintable can change without a new submission to its parent. */
    TestSceneCmd nested[8] = {{ .kind = 2, .handle = child, .w = 8, .h = 8 }};
    blood_gtk_scene_submit(parent, nested, 8, NULL, 0);
    for (int i = 0; i < 3; ++i) scene_pixels(parent, pixels, 8, 8);
    assert(pixels[63] == 0xffff0000u);
    commands[63].g = 1;
    blood_gtk_scene_submit(child, commands, 64, NULL, 0);
    scene_pixels(parent, pixels, 8, 8);
    assert(pixels[63] == 0xffffff00u);
    /* Empty scene (cmd_count == 0) must not UB and produces a NULL render node. */
    blood_gtk_scene_submit(parent, NULL, 0, NULL, 0);
    void *empty = gtk_snapshot_new();
    gdk_paintable_snapshot((void *)(uintptr_t)parent, empty, 8, 8);
    assert(!gtk_snapshot_free_to_node(empty));
    /* Fresh scene (cmds == NULL, cmd_count == 0) must also snapshot cleanly without UB. */
    uint64_t fresh = blood_gtk_scene_new(0);
    void *fresh_snap = gtk_snapshot_new();
    gdk_paintable_snapshot((void *)(uintptr_t)fresh, fresh_snap, 16, 12);
    assert(!gtk_snapshot_free_to_node(fresh_snap));
    blood_gobj_unref((void *)(uintptr_t)fresh);
    blood_gobj_unref((void *)(uintptr_t)parent);
    blood_gobj_unref((void *)(uintptr_t)child);
}

/* Template-and-Slot VirtualView (GtkGridView + GtkListView) */
extern uint64_t blood_gtk_vview_new(int32_t is_grid, const uint8_t *xml, size_t xml_len, const uint8_t *root, size_t root_len, uint32_t slot, uint32_t min_cols, uint32_t max_cols, int32_t single_select);
extern void blood_gtk_vview_add_bind(uint64_t v, uint32_t kind, const uint8_t *wid, size_t wid_len, const uint8_t *tid, size_t tid_len, const uint8_t *ex, size_t ex_len, uint32_t slot_or_bit, uint32_t param);
extern void blood_gtk_vview_begin_batch(uint64_t v);
extern void blood_gtk_vview_end_batch(uint64_t v);
extern void blood_gtk_vview_set_len(uint64_t v, uint32_t len);
extern uint32_t blood_gtk_vview_len(uint64_t v);
extern void blood_gtk_vview_set_text(uint64_t v, uint32_t idx, uint32_t slot, const uint8_t *ptr, size_t len);
extern void blood_gtk_vview_set_texture(uint64_t v, uint32_t idx, uint32_t slot, uint64_t tex_h);
extern void blood_gtk_vview_set_float(uint64_t v, uint32_t idx, uint32_t slot, double value);
extern uint32_t blood_gtk_vview_set_floats(uint64_t v, uint32_t start, uint32_t slot, const double *values, size_t count);
extern uint32_t blood_gtk_vview_set_flags_range(uint64_t v, uint32_t start, const uint64_t *flags, size_t count);
extern void blood_gtk_vview_set_flags(uint64_t v, uint32_t idx, uint64_t flags);
extern void blood_gtk_vview_set_flag_bit(uint64_t v, uint32_t idx, uint32_t bit, int32_t on);
extern void *gtk_grid_view_get_model(void *gv);
extern void *gtk_no_selection_get_model(void *sel);
extern void g_object_add_weak_pointer(void *object, void **weak_pointer_location);
extern void *gtk_window_new(void);
extern void gtk_window_destroy(void *window);
extern void gtk_window_set_child(void *window, void *child);
extern void gtk_window_present(void *window);
extern void *gtk_widget_get_first_child(void *widget);
extern void *gtk_widget_get_next_sibling(void *widget);
extern const char *gtk_label_get_text(void *label);
extern int32_t gtk_widget_has_css_class(void *widget, const char *name);
extern double gtk_progress_bar_get_fraction(void *bar);
extern int32_t g_main_context_iteration(void *ctx, int32_t may_block);

static void *find_child(void *root, const char *type) {
    if (blood_gobj_is_a(root, (const uint8_t *)type, strlen(type))) return root;
    for (void *w = gtk_widget_get_first_child(root); w; w = gtk_widget_get_next_sibling(w)) {
        void *found = find_child(w, type);
        if (found) return found;
    }
    return NULL;
}

static void test_virtual_view_live_rows(void) {
    static const uint8_t xml[] =
        "<interface><object class=\"GtkBox\" id=\"row\">"
        "<child><object class=\"GtkLabel\" id=\"label\"/></child>"
        "<child><object class=\"GtkProgressBar\" id=\"bar\"/></child>"
        "</object></interface>";
    uint64_t v = blood_gtk_vview_new(0, xml, sizeof(xml) - 1, (const uint8_t *)"row", 3, 0, 0, 0, 0);
    assert(v);
    void *view = (void *)(uintptr_t)v;
    blood_gtk_vview_add_bind(v, 1, (const uint8_t *)"label", 5, NULL, 0, NULL, 0, 7, 0);
    blood_gtk_vview_add_bind(v, 5, (const uint8_t *)"bar", 3, NULL, 0, NULL, 0, 3, 0);
    blood_gtk_vview_add_bind(v, 7, (const uint8_t *)"label", 5, NULL, 0, (const uint8_t *)"active", 6, 63, 0);
    blood_gtk_vview_begin_batch(v);
    blood_gtk_vview_set_len(v, 1000000);
    blood_gtk_vview_set_text(v, 0, 7, (const uint8_t *)"first", 5);
    double fractions[130] = { 0.25, 0.75 };
    assert(blood_gtk_vview_set_floats(v, 0, 3, fractions, 130) == 130);
    assert(blood_gtk_vview_set_floats(v, 0, 4, fractions, 130) == 0);
    assert(blood_gtk_vview_set_floats(v, UINT32_MAX, 3, fractions, 130) == 0);
    assert(blood_gtk_vview_set_floats(v, 999999, 3, fractions, 130) == 1);
    blood_gtk_vview_set_flags(v, 0, 1ULL << 63);
    /* Drop both a partial and a whole page, and retain the first row. */
    blood_gtk_vview_set_text(v, 1, 7, (const uint8_t *)"old", 3);
    blood_gtk_vview_set_text(v, 999999, 7, (const uint8_t *)"last", 4);
    blood_gtk_vview_set_len(v, 1);
    blood_gtk_vview_set_len(v, 2);
    blood_gtk_vview_end_batch(v);
    void *win = gtk_window_new();
    gtk_window_set_child(win, view);
    gtk_window_present(win);
    for (int i = 0; i < 100 && g_main_context_iteration(NULL, 0); ++i) {}
    void *label = find_child(view, "GtkLabel");
    void *bar = find_child(view, "GtkProgressBar");
    assert(label && bar && !strcmp(gtk_label_get_text(label), "first"));
    assert(gtk_widget_has_css_class(label, "active") && gtk_progress_bar_get_fraction(bar) == 0.25);
    void *row2 = gtk_widget_get_next_sibling(gtk_widget_get_first_child(view));
    assert(row2);
    void *label2 = find_child(row2, "GtkLabel");
    assert(label2 && !strcmp(gtk_label_get_text(label2), ""));
    blood_gtk_vview_set_text(v, 0, 7, (const uint8_t *)"a\0b", 3);
    blood_gtk_vview_set_float(v, 0, 3, 1.5);
    blood_gtk_vview_set_flag_bit(v, 0, 63, 0);
    blood_gtk_vview_set_text(v, 1, 7, (const uint8_t *)"second", 6);
    assert(!strcmp(gtk_label_get_text(label), "a b") && !strcmp(gtk_label_get_text(label2), "second"));
    assert(!gtk_widget_has_css_class(label, "active") && gtk_progress_bar_get_fraction(bar) == 1.0);
    /* Shared string reuse across rows, including embedded NUL matching sanitized cache. */
    blood_gtk_vview_set_text(v, 1, 7, (const uint8_t *)"a b", 3);
    blood_gtk_vview_set_text(v, 0, 7, (const uint8_t *)"a\0b", 3);
    assert(!strcmp(gtk_label_get_text(label), "a b") && !strcmp(gtk_label_get_text(label2), "a b"));
    blood_gtk_vview_set_text(v, 0, 7, (const uint8_t *)"diff", 4);
    assert(!strcmp(gtk_label_get_text(label), "diff") && !strcmp(gtk_label_get_text(label2), "a b"));
    blood_gtk_vview_set_text(v, 1, 7, NULL, 0);
    assert(!strcmp(gtk_label_get_text(label), "diff") && !strcmp(gtk_label_get_text(label2), ""));
    uint64_t flags[] = { 1ULL << 63, 1ULL << 63 };
    assert(blood_gtk_vview_set_flags_range(v, 1, flags, 2) == 1);
    assert(!gtk_widget_has_css_class(label, "active") && gtk_widget_has_css_class(label2, "active"));
    assert(blood_gtk_vview_set_floats(v, 0, 3, fractions, 130) == 2);
    assert(gtk_progress_bar_get_fraction(bar) == 0.25);
    blood_gtk_vview_set_len(v, 4);
    assert(blood_gtk_vview_set_flags_range(v, 0, (uint64_t[4]){1ULL << 63, 0, 0, 0}, 4) == 4);
    assert(gtk_widget_has_css_class(label, "active") && !gtk_widget_has_css_class(label2, "active"));
    /* Batch bulk update on existing visible rows refreshes live widgets without unbind/rebind. */
    blood_gtk_vview_begin_batch(v);
    assert(blood_gtk_vview_set_floats(v, 0, 3, (double[2]){0.5, 0.8}, 2) == 2);
    assert(blood_gtk_vview_set_flags_range(v, 0, (uint64_t[2]){0, 1ULL << 63}, 2) == 2);
    blood_gtk_vview_end_batch(v);
    assert(gtk_progress_bar_get_fraction(bar) == 0.5);
    assert(!gtk_widget_has_css_class(label, "active") && gtk_widget_has_css_class(label2, "active"));
    /* Overwrite existing non-zero page with an all-zero slice and verify live clear. */
    assert(blood_gtk_vview_set_floats(v, 0, 3, (double[2]){0.0, 0.0}, 2) == 2);
    assert(blood_gtk_vview_set_flags_range(v, 0, (uint64_t[2]){0, 0}, 2) == 2);
    assert(gtk_progress_bar_get_fraction(bar) == 0.0);
    assert(!gtk_widget_has_css_class(label, "active") && !gtk_widget_has_css_class(label2, "active"));
    /* Batch text update on surviving bound cell after clear + regrow. */
    blood_gtk_vview_set_len(v, 0);
    blood_gtk_vview_set_len(v, 1);
    label = find_child(view, "GtkLabel");
    assert(label && !strcmp(gtk_label_get_text(label), ""));
    blood_gtk_vview_begin_batch(v);
    blood_gtk_vview_set_text(v, 0, 7, (const uint8_t *)"batch", 5);
    blood_gtk_vview_end_batch(v);
    label = find_child(view, "GtkLabel");
    assert(label && !strcmp(gtk_label_get_text(label), "batch"));
    gtk_window_destroy(win);
}

static void test_virtual_view_sparse_and_bulk(void) {
    static const uint8_t xml[] =
        "<interface><object class=\"GtkBox\" id=\"row\">"
        "<child><object class=\"GtkLabel\" id=\"label\"/></child>"
        "<child><object class=\"GtkProgressBar\" id=\"bar\"/></child>"
        "<child><object class=\"GtkPicture\" id=\"pic\"/></child>"
        "</object></interface>";
    uint64_t v = blood_gtk_vview_new(0, xml, sizeof(xml) - 1, (const uint8_t *)"row", 3, 0, 0, 0, 0);
    assert(v);
    g_object_ref_sink((void *)(uintptr_t)v);
    blood_gtk_vview_add_bind(v, 1, (const uint8_t *)"label", 5, NULL, 0, NULL, 0, 0, 0);
    blood_gtk_vview_add_bind(v, 3, (const uint8_t *)"pic", 3, NULL, 0, NULL, 0, 0, 0);
    blood_gtk_vview_add_bind(v, 5, (const uint8_t *)"bar", 3, NULL, 0, NULL, 0, 0, 0);
    blood_gtk_vview_add_bind(v, 7, (const uint8_t *)"label", 5, NULL, 0, (const uint8_t *)"on", 2, 0, 0);

    blood_gtk_vview_set_len(v, 4096u);

    /* Sparse bulk all-zero writes on untouched pages succeed without failing or allocating. */
    double *zero_f = (double *)calloc(2500u, sizeof(double));
    uint64_t *zero_flags = (uint64_t *)calloc(2500u, sizeof(uint64_t));
    assert(zero_f && zero_flags);
    assert(blood_gtk_vview_set_floats(v, 0u, 0u, zero_f, 2500u) == 2500u);
    assert(blood_gtk_vview_set_flags_range(v, 500u, zero_flags, 2500u) == 2500u);
    assert(blood_gtk_vview_set_floats(v, 0u, 0u, zero_f, 0u) == 0u);
    assert(blood_gtk_vview_set_floats(v, 0u, 0u, NULL, 10u) == 0u);
    assert(blood_gtk_vview_set_flags_range(v, 0u, NULL, 10u) == 0u);
    assert(blood_gtk_vview_set_flags_range(v, 4096u, zero_flags, 10u) == 0u);
    free(zero_f);
    free(zero_flags);

    /* Cross-page bulk numeric & flags writes spanning 1024-row boundaries (page 0 -> 1 -> 2). */
    double *vals = (double *)malloc(1035u * sizeof(double));
    uint64_t *flgs = (uint64_t *)malloc(1035u * sizeof(uint64_t));
    assert(vals && flgs);
    for (uint32_t i = 0; i < 1035u; ++i) {
        vals[i] = (i & 1u) ? 0.5 : 0.0;
        flgs[i] = (i & 1u) ? 1ULL : 0ULL;
    }
    assert(blood_gtk_vview_set_floats(v, 1020u, 0u, vals, 1035u) == 1035u);
    assert(blood_gtk_vview_set_flags_range(v, 1020u, flgs, 1035u) == 1035u);
    free(vals);
    free(flgs);

    /* Shared string reuse across 256-row text page boundaries + long (>256B) string with NUL. */
    for (uint32_t i = 0; i < 600u; ++i) {
        blood_gtk_vview_set_text(v, i, 0u, (const uint8_t *)"shared-row", 10u);
    }
    blood_gtk_vview_set_text(v, 255u, 0u, (const uint8_t *)"edge\0two", 8u);
    blood_gtk_vview_set_text(v, 256u, 0u, (const uint8_t *)"edge two", 8u);
    blood_gtk_vview_set_text(v, 511u, 0u, (const uint8_t *)"edge\0two", 8u);
    uint8_t long_str[300];
    memset(long_str, 'Z', sizeof(long_str));
    long_str[150] = '\0';
    blood_gtk_vview_set_text(v, 512u, 0u, long_str, sizeof(long_str));

    /* Partial-page and whole-page truncation verified via weak pointers on GdkTextures
     * placed around the 1024-row value page boundary (1023, 1024, 1025). */
    uint8_t px[16] = { 0 };
    void *t1023 = (void *)(uintptr_t)blood_gtk_texture_from_pixels(px, sizeof(px), 2, 2, 5, 8);
    void *t1024 = (void *)(uintptr_t)blood_gtk_texture_from_pixels(px, sizeof(px), 2, 2, 5, 8);
    void *t1025 = (void *)(uintptr_t)blood_gtk_texture_from_pixels(px, sizeof(px), 2, 2, 5, 8);
    assert(t1023 && t1024 && t1025);
    void *w1023 = t1023, *w1024 = t1024, *w1025 = t1025;
    g_object_add_weak_pointer(t1023, &w1023);
    g_object_add_weak_pointer(t1024, &w1024);
    g_object_add_weak_pointer(t1025, &w1025);

    blood_gtk_vview_set_texture(v, 1023u, 0u, (uint64_t)(uintptr_t)t1023);
    blood_gtk_vview_set_texture(v, 1024u, 0u, (uint64_t)(uintptr_t)t1024);
    blood_gtk_vview_set_texture(v, 1025u, 0u, (uint64_t)(uintptr_t)t1025);
    blood_gobj_unref(t1023);
    blood_gobj_unref(t1024);
    blood_gobj_unref(t1025);
    assert(w1023 != NULL && w1024 != NULL && w1025 != NULL);

    /* Partial-page truncation inside page 1 drops row 1025, keeps 1023 & 1024. */
    blood_gtk_vview_set_len(v, 1025u);
    assert(w1025 == NULL && w1024 != NULL && w1023 != NULL);
    /* Whole-page truncation drops page 1 (row 1024), keeps row 1023. */
    blood_gtk_vview_set_len(v, 1024u);
    assert(w1024 == NULL && w1023 != NULL);
    /* Partial-page truncation inside page 0 drops row 1023. */
    blood_gtk_vview_set_len(v, 1023u);
    assert(w1023 == NULL);

    /* Partial text-page truncation (row 256 dropped, 255 kept) followed by regrow. */
    blood_gtk_vview_set_len(v, 256u);
    blood_gtk_vview_set_len(v, 512u);
    blood_gtk_vview_set_text(v, 256u, 0u, (const uint8_t *)"regrown", 7u);

    /* Large allocation (>256 KiB across numeric & flag pages) followed by clear (malloc_trim path). */
    blood_gtk_vview_set_len(v, 40000u);
    double ones[1024];
    uint64_t masks[1024];
    for (uint32_t i = 0; i < 1024u; ++i) {
        ones[i] = 0.5;
        masks[i] = 1ULL;
    }
    for (uint32_t off = 0; off < 40000u; off += 1024u) {
        assert(blood_gtk_vview_set_floats(v, off, 0u, ones, 1024u) > 0u);
        assert(blood_gtk_vview_set_flags_range(v, off, masks, 1024u) > 0u);
    }
    blood_gtk_vview_set_len(v, 0u);
    assert(blood_gtk_vview_len(v) == 0u);
    blood_gtk_vview_set_len(v, 4u);
    blood_gtk_vview_set_text(v, 0u, 0u, (const uint8_t *)"reused", 6u);
    assert(blood_gtk_vview_len(v) == 4u);

    blood_gobj_unref((void *)(uintptr_t)v);
}

static void test_event_queue_wrap_and_growth(void) {
    /* Run before any other pushes so both rings start at their initial capacity. */
    blood_gobj_reset_queue();
    BloodRawEvent evs[128];
    uint8_t out[2048];
    size_t written = 0;
    char payload[16];
    for (unsigned i = 0; i < 120; ++i) {
        if (i == 64) {
            assert(blood_gobj_drain_events(evs, 45, out, sizeof(out), &written) == 45);
            assert(written == 45 * sizeof(payload));
        }
        memset(payload, 'A' + (int)(i % 26), sizeof(payload));
        blood_gobj_push_event(i == 71 ? 10 : 3, i, 0, 0, payload, sizeof(payload));
    }
    /* A tick in the wrapped prefix must still coalesce after both rings grow. */
    blood_gobj_push_event(10, 71, 123, 456, NULL, 0);
    assert(blood_gobj_drain_events(evs, 128, out, sizeof(out), &written) == 75);
    assert(written == 75 * sizeof(payload));
    for (unsigned j = 0; j < 75; ++j) {
        assert(evs[j].slot == j + 45 && evs[j].text_off == j * sizeof(payload));
        assert(evs[j].text_len == sizeof(payload));
        memset(payload, 'A' + (int)((j + 45) % 26), sizeof(payload));
        assert(!memcmp(out + evs[j].text_off, payload, sizeof(payload)));
    }
    assert(evs[26].a == 123 && evs[26].b == 456);

    /* Split a UTF-8 scalar across the 2048-byte ring boundary. After clamping
       to 4 bytes, a one-byte event still fits and must skip the discarded tail. */
    memset(out, 'X', sizeof(out));
    blood_gobj_push_event(3, 0, 0, 0, (const char *)out, 2000);
    blood_gobj_push_event(3, 1, 0, 0, (const char *)out, 46);
    assert(blood_gobj_drain_events(evs, 1, out, sizeof(out), &written) == 1);
    const char emoji[] = "\xf0\x9f\x98\x80\xf0\x9f\x98\x80";
    blood_gobj_push_event(3, 2, 0, 0, emoji, 8);
    blood_gobj_push_event(3, 3, 0, 0, "!", 1);
    assert(blood_gobj_drain_events(evs, 1, out, sizeof(out), &written) == 1);
    assert(blood_gobj_drain_events(evs, 2, out, 5, &written) == 2);
    assert(written == 5 && evs[0].text_len == 4 && evs[1].text_off == 4);
    assert(!memcmp(out, emoji, 4) && out[4] == '!' && blood_gobj_dropped_events() == 1);
}

static void test_event_queue_atomic_drain(void) {
    blood_gobj_reset_queue();
    char *buf10k = (char *)malloc(10000);
    assert(buf10k != NULL);
    memset(buf10k, 'A', 10000);
    blood_gobj_push_event(4, 1, 0, 0, buf10k, 10000);
    memset(buf10k, 'B', 10000);
    blood_gobj_push_event(4, 2, 0, 0, buf10k, 10000);

    BloodRawEvent evs[8];
    uint8_t out[16384];
    size_t written = 0;

    size_t n1 = blood_gobj_drain_events(evs, 8, out, sizeof(out), &written);
    assert(n1 == 1);
    assert(written == 10000);
    assert(evs[0].slot == 1 && evs[0].text_off == 0 && evs[0].text_len == 10000);
    assert(out[0] == 'A' && out[9999] == 'A');

    size_t n2 = blood_gobj_drain_events(evs, 8, out, sizeof(out), &written);
    assert(n2 == 1);
    assert(written == 10000);
    assert(evs[0].slot == 2 && evs[0].text_off == 0 && evs[0].text_len == 10000);
    assert(out[0] == 'B' && out[9999] == 'B');

    assert(blood_gobj_dropped_events() == 0);
    free(buf10k);
}

static void test_utf8_clamp_never_splits(void) {
    blood_gobj_reset_queue();
    /* 100 copies of 4-byte emoji U+1F600 = 400 bytes */
    char emoji[400];
    for (int i = 0; i < 100; ++i) {
        emoji[i * 4 + 0] = (char)0xF0;
        emoji[i * 4 + 1] = (char)0x9F;
        emoji[i * 4 + 2] = (char)0x98;
        emoji[i * 4 + 3] = (char)0x80;
    }
    blood_gobj_push_event(4, 7, 0, 0, emoji, sizeof(emoji));
    BloodRawEvent evs[4];
    uint8_t tiny[19]; /* not a multiple of 4 -> must clamp to 16 */
    size_t written = 0;
    size_t n = blood_gobj_drain_events(evs, 4, tiny, sizeof(tiny), &written);
    assert(n == 1);
    assert(written == 16);
    assert(evs[0].text_len == 16);
}

static void test_close_request_survives_flood_and_tick_coalesces(void) {
    blood_gobj_reset_queue();
    for (int i = 0; i < 1100; ++i) {
        blood_gobj_push_event(9, 1, i, 0, NULL, 0); /* EV_WAKE */
    }
    blood_gobj_push_event(7, 0x7FFFFFFFu, 0, 0, NULL, 0); /* EV_CLOSE_REQUEST = 7 */
    assert(blood_gobj_dropped_events() > 0);

    BloodRawEvent evs[16];
    uint8_t txt[64];
    size_t written = 0;
    size_t n = blood_gobj_drain_events(evs, 16, txt, sizeof(txt), &written);
    assert(n >= 1);
    /* EV_CLOSE_REQUEST MUST be emitted first even after queue saturation! */
    assert(evs[0].kind == 7 && evs[0].slot == 0x7FFFFFFFu);

    /* EV_TICK (kind=10) coalesces in-place per slot */
    blood_gobj_reset_queue();
    for (int i = 1; i <= 500; ++i) {
        blood_gobj_push_event(10, 42, i * 16667, 0, NULL, 0);
    }
    n = blood_gobj_drain_events(evs, 16, txt, sizeof(txt), &written);
    assert(n == 1);
    assert(evs[0].kind == 10 && evs[0].slot == 42 && evs[0].a == 500 * 16667);

    /* Verify poll_events dispatches ready idle sources alongside coalesced tick slots */
    blood_gobj_push_event(1, 42, 0, 0, NULL, 0);
    for (int i = 1; i <= 50; ++i) {
        blood_gobj_push_event(10, 42, i, 0, NULL, 0);
        blood_gobj_push_event(10, 58, -i, 0, NULL, 0);
    }
    assert(blood_gobj_idle_wake(777, 999));
    uint64_t poll_written = 0;
    n = blood_gobj_poll_events(1, evs, 16, txt, sizeof(txt), &poll_written);
    assert(n == 4 && poll_written == 0);
    assert(evs[0].kind == 1 && evs[0].a == 0);
    assert(evs[1].slot == 42 && evs[1].a == 50);
    assert(evs[2].slot == 58 && evs[2].a == -50);
    assert(evs[3].kind == 9 && evs[3].slot == 777 && evs[3].a == 999);
}

static void test_vlist_live_labels(void) {
    void *view = blood_gtk_vlist_new(0);
    void *win = gtk_window_new();
    gtk_window_set_child(win, view);
    gtk_window_present(win);
    uint8_t row[700];
    for (unsigned i = 0; i < 600; i += 3) memcpy(row + i, "\xe2\x9c\x93", 3);
    static const char rest[] = "\tA\0B\ttail\0end\n";
    memcpy(row + 600, rest, sizeof(rest) - 1);
    blood_gtk_vlist_set_rows(view, row, 600 + sizeof(rest) - 1);
    for (int i = 0; i < 100 && g_main_context_iteration(NULL, 0); ++i) {}
    void *badge = find_child(view, "GtkLabel");
    assert(badge && strlen(gtk_label_get_text(badge)) == 600);
    assert(!memcmp(gtk_label_get_text(badge), row, 600));
    void *title = find_child(gtk_widget_get_next_sibling(badge), "GtkLabel");
    void *sub = gtk_widget_get_next_sibling(title);
    assert(title && sub && !strcmp(gtk_label_get_text(title), "A B"));
    assert(!strcmp(gtk_label_get_text(sub), "tail end"));
    blood_gtk_vlist_set_rows(view, row, 600 + sizeof(rest) - 1);
    static const uint8_t short_row[] = "X\0Y\tnew title\tupdated\n";
    blood_gtk_vlist_set_rows(view, short_row, sizeof(short_row) - 1);
    assert(!strcmp(gtk_label_get_text(badge), "X Y"));
    assert(!strcmp(gtk_label_get_text(title), "new title"));
    assert(!strcmp(gtk_label_get_text(sub), "updated"));
    blood_gtk_vlist_set_rows(view, NULL, 0);
    blood_gtk_vlist_set_rows(view, row, 600 + sizeof(rest) - 1);
    badge = find_child(view, "GtkLabel");
    assert(badge && strlen(gtk_label_get_text(badge)) == 600);
    gtk_window_destroy(win);
    blood_gobj_unref(view);
}

static void test_live_gtk_builder_vlist_and_widgets(void) {
    if (!gtk_init_check()) {
        fprintf(stderr, "native_shim_asan: skipped live GTK checks (no display)\n");
        return;
    }
    adw_init();
    test_vlist_live_labels();
    test_virtual_view_live_rows();
    test_virtual_view_sparse_and_bulk();

    /* 1. Recoverable GtkBuilder: invalid XML returns NULL without aborting */
    const char *bad_xml = "<interface><object class=\"NonExistentWidget\" id=\"x\"/></interface>";
    void *bad = blood_gtk_builder_from_string((const uint8_t *)bad_xml, strlen(bad_xml));
    assert(bad == NULL);

    const char *good_xml =
        "<interface><object class=\"GtkCheckButton\" id=\"chk\">"
        "<property name=\"label\">Initial</property></object></interface>";
    void *b = blood_gtk_builder_from_string((const uint8_t *)good_xml, strlen(good_xml));
    assert(b != NULL);
    void *chk = gtk_builder_get_object(b, "chk");
    assert(chk != NULL);
    assert(blood_gobj_is_a(chk, (const uint8_t *)"GtkCheckButton", 14) == 1);
    assert(blood_gobj_is_a(chk, (const uint8_t *)"GtkButton", 9) == 0);
    gtk_check_button_set_label(chk, "Updated Check");
    assert(strcmp(gtk_check_button_get_label(chk), "Updated Check") == 0);
    blood_gobj_unref(b);

    /* 2. PrefsPage add + remove & ViewStack page title/icon update */
    void *pp = g_object_ref_sink(adw_preferences_page_new());
    void *g1 = g_object_ref_sink(adw_preferences_group_new());
    void *g2 = g_object_ref_sink(adw_preferences_group_new());
    adw_preferences_page_add(pp, g1);
    adw_preferences_page_add(pp, g2);
    adw_preferences_page_remove(pp, g1);
    adw_preferences_page_remove(pp, g2);
    blood_gobj_unref(g1);
    blood_gobj_unref(g2);
    blood_gobj_unref(pp);

    void *vs = g_object_ref_sink(adw_view_stack_new());
    void *child = g_object_ref_sink(gtk_box_new(1, 0));
    (void)adw_view_stack_add_titled_with_icon(vs, child, "p1", "Old", "go-home-symbolic");
    void *pg = adw_view_stack_get_page(vs, child);
    assert(pg != NULL);
    adw_view_stack_page_set_title(pg, "New Title");
    adw_view_stack_page_set_icon_name(pg, "view-grid-symbolic");
    assert(strcmp(adw_view_stack_page_get_title(pg), "New Title") == 0);
    blood_gobj_unref(child);
    blood_gobj_unref(vs);

    /* 3. BloodVListModel: GListModel object identity + long >512B UTF-8 row + LZ4 + model swap */
    void *lv = blood_gtk_vlist_new(99);
    assert(lv != NULL);

    /* Construct a >900-byte UTF-8 row */
    size_t long_cap = 1200;
    char *long_tsv = (char *)malloc(long_cap);
    assert(long_tsv != NULL);
    strcpy(long_tsv, "INFO\t");
    size_t pos = strlen(long_tsv);
    for (int i = 0; i < 200; ++i) {
        memcpy(long_tsv + pos, "\xE2\x9C\x93", 3); /* 3-byte UTF-8 checkmark */
        pos += 3;
    }
    memcpy(long_tsv + pos, "\tsub\nERR\tsecond\tsub2\n", 21);
    pos += 21;
    blood_gtk_vlist_set_rows(lv, (const uint8_t *)long_tsv, pos);
    free(long_tsv);

    void *sel = gtk_list_view_get_model(lv);
    void *model = gtk_single_selection_get_model(sel);
    assert(g_list_model_get_n_items(model) == 2);

    /* GListModel contract: identical live GObject pointer for same position! */
    void *item_a = g_list_model_get_item(model, 0);
    void *item_b = g_list_model_get_item(model, 0);
    assert(item_a != NULL && item_a == item_b);
    void *item_1 = g_list_model_get_item(model, 1);
    assert(item_1 != NULL && item_1 != item_a);

    /* Shrink rows while item_1 is alive (exercises tail drop) */
    const char *one_row = "OK\tonly\tone\n";
    blood_gtk_vlist_set_rows(lv, (const uint8_t *)one_row, strlen(one_row));
    assert(g_list_model_get_n_items(model) == 1);
    blood_gobj_unref(item_a);
    blood_gobj_unref(item_b);
    blood_gobj_unref(item_1);

    /* Exercise LZ4 compression path (>2.5 MB dataset) */
    size_t big_sz = 50000 * 96;
    char *big_tsv = (char *)malloc(big_sz + 64);
    assert(big_tsv != NULL);
    size_t boff = 0;
    for (int i = 0; i < 50000; ++i) {
        int n = snprintf(big_tsv + boff, 128, "INFO\tRow #%05d [blood.vlist] repetitive compressed row\tsub-%d\n", i, i);
        boff += (size_t)n;
    }
    assert(boff > 2621440);
    blood_gtk_vlist_set_rows(lv, (const uint8_t *)big_tsv, boff);
    free(big_tsv);
    assert(g_list_model_get_n_items(model) == 50000);
    void *m0 = g_list_model_get_item(model, 0);
    void *m0b = g_list_model_get_item(model, 0);
    void *m_last = g_list_model_get_item(model, 49999);
    assert(m0 == m0b && m_last != NULL);
    blood_gobj_unref(m0);
    blood_gobj_unref(m0b);
    blood_gobj_unref(m_last);

    /* Replace GtkListView's model externally, then update rows (must NOT UAF st->model!) */
    void *empty_sel = gtk_single_selection_new(NULL);
    gtk_list_view_set_model(lv, empty_sel);
    blood_gobj_unref(empty_sel);
    blood_gtk_vlist_set_rows(lv, (const uint8_t *)one_row, strlen(one_row));

    blood_gobj_unref(lv);

    /* 4. GdkTexture (pixels + download + bad encoded) + GtkPicture + GtkOverlay */
    uint8_t rgba[4 * 3 * 4];
    for (int i = 0; i < 4 * 3; ++i) {
        rgba[i * 4 + 0] = 0x10; /* R */
        rgba[i * 4 + 1] = 0x80; /* G */
        rgba[i * 4 + 2] = 0xE0; /* B */
        rgba[i * 4 + 3] = 0xFF; /* A */
    }
    uint64_t tex = blood_gtk_texture_from_pixels(rgba, sizeof(rgba), 4, 3, 5 /* R8G8B8A8 */, 16);
    assert(tex != 0);
    assert(gdk_texture_get_width((void *)(uintptr_t)tex) == 4);
    assert(gdk_texture_get_height((void *)(uintptr_t)tex) == 3);
    uint8_t bgra[4 * 3 * 4];
    memset(bgra, 0, sizeof(bgra));
    assert(blood_gtk_texture_download(tex, bgra, sizeof(bgra), 16) == 1);
    assert(bgra[0] == 0xE0 && bgra[1] == 0x80 && bgra[2] == 0x10 && bgra[3] == 0xFF);
    /* Too-small buffer & bad encoded bytes fail cleanly without leaking */
    assert(blood_gtk_texture_download(tex, bgra, 8, 16) == 0);
    const uint8_t junk[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    assert(blood_gtk_texture_from_encoded(junk, sizeof(junk)) == 0);

    void *pic = g_object_ref_sink(gtk_picture_new());
    gtk_picture_set_content_fit(pic, 2 /* COVER */);
    gtk_picture_set_paintable(pic, (void *)(uintptr_t)tex);
    void *ov = g_object_ref_sink(gtk_overlay_new());
    void *badge = g_object_ref_sink(gtk_box_new(0, 0));
    gtk_overlay_set_child(ov, pic);
    gtk_overlay_add_overlay(ov, badge);
    gtk_overlay_set_measure_overlay(ov, badge, 0);
    gtk_overlay_set_clip_overlay(ov, badge, 1);
    blood_gobj_unref(badge);
    blood_gobj_unref(pic);
    blood_gobj_unref(ov);
    blood_gobj_unref((void *)(uintptr_t)tex);

    /* 5. Scroll & Entry activate event hooks + editable_get_text */
    blood_gobj_reset_queue();
    void *sw = g_object_ref_sink(gtk_scrolled_window_new());
    assert(blood_gtk_scrolled_connect_scroll((uint64_t)(uintptr_t)sw, 0, 501) != 0);
    void *vadj = gtk_scrolled_window_get_vadjustment(sw);
    gtk_adjustment_configure(vadj, 0.0, 0.0, 1000.0, 10.0, 100.0, 200.0);
    gtk_adjustment_set_value(vadj, 125.5);

    void *ent = g_object_ref_sink(gtk_entry_new());
    gtk_editable_set_text(ent, "hello-blood");
    uint8_t txt_out[64];
    size_t tn = blood_gtk_editable_get_text((uint64_t)(uintptr_t)ent, txt_out, sizeof(txt_out));
    assert(tn == 11 && memcmp(txt_out, "hello-blood", 11) == 0);
    assert(blood_gtk_connect_widget((uint64_t)(uintptr_t)ent, 8 /* CONN_ENTRY_ACTIVATE */, 502) != 0);
    g_signal_emit_by_name(ent, "activate");

    BloodRawEvent evs[8];
    uint8_t ev_txt[256];
    size_t ev_tw = 0;
    size_t ev_n = blood_gobj_drain_events(evs, 8, ev_txt, sizeof(ev_txt), &ev_tw);
    int saw_scroll = 0, saw_act = 0;
    for (size_t i = 0; i < ev_n; ++i) {
        if (evs[i].kind == 19 && evs[i].slot == 501) {
            double sval = 0.0, smax = 0.0;
            memcpy(&sval, &evs[i].a, sizeof(double));
            memcpy(&smax, &evs[i].b, sizeof(double));
            if (sval == 125.5 && smax == 800.0) saw_scroll = 1;
        } else if (evs[i].kind == 18 && evs[i].slot == 502) {
            if (evs[i].text_len == 11 && memcmp(ev_txt + evs[i].text_off, "hello-blood", 11) == 0) saw_act = 1;
        }
    }
    assert(saw_scroll == 1 && saw_act == 1);
    blood_gobj_unref(ent);
    blood_gobj_unref(sw);

    /* 6. AdwNavigationView (push + pop -> EV_NAV_POPPED), AdwDialog, PreferencesDialog, BreakpointBin, WrapBox, Avatar, PasswordEntryRow */
    blood_gobj_reset_queue();
    void *nv = g_object_ref_sink(adw_navigation_view_new());
    assert(blood_adw_connect_widget((uint64_t)(uintptr_t)nv, 8 /* CONN_NAV_VIEW_POPPED */, 601) != 0);
    void *c1 = g_object_ref_sink(gtk_box_new(1, 0));
    void *c2 = g_object_ref_sink(gtk_box_new(1, 0));
    void *p1 = g_object_ref_sink(adw_navigation_page_new_with_tag(c1, "Home", "home-tag"));
    void *p2 = g_object_ref_sink(adw_navigation_page_new_with_tag(c2, "Detail", "detail-tag"));
    size_t t1 = blood_adw_nav_page_get_title((uint64_t)(uintptr_t)p2, txt_out, sizeof(txt_out));
    assert(t1 == 6 && memcmp(txt_out, "Detail", 6) == 0);
    size_t g1_len = blood_adw_nav_page_get_tag((uint64_t)(uintptr_t)p2, txt_out, sizeof(txt_out));
    assert(g1_len == 10 && memcmp(txt_out, "detail-tag", 10) == 0);
    adw_navigation_view_add(nv, p1);
    adw_navigation_view_push(nv, p2);
    assert(adw_navigation_view_pop(nv) == 1);

    ev_n = blood_gobj_drain_events(evs, 8, ev_txt, sizeof(ev_txt), &ev_tw);
    int saw_pop = 0;
    for (size_t i = 0; i < ev_n; ++i) {
        if (evs[i].kind == 20 && evs[i].slot == 601 && evs[i].a == (int64_t)(uintptr_t)p2) {
            if (evs[i].text_len == 10 && memcmp(ev_txt + evs[i].text_off, "detail-tag", 10) == 0) saw_pop = 1;
        }
    }
    assert(saw_pop == 1);
    blood_gobj_unref(p2);
    blood_gobj_unref(p1);
    blood_gobj_unref(c2);
    blood_gobj_unref(c1);
    blood_gobj_unref(nv);

    void *dlg = g_object_ref_sink(adw_dialog_new());
    assert(blood_adw_connect_widget((uint64_t)(uintptr_t)dlg, 9 /* CONN_DIALOG_CLOSED */, 602) != 0);
    void *pdlg = g_object_ref_sink(adw_preferences_dialog_new());
    void *bbin = g_object_ref_sink(adw_breakpoint_bin_new());
    blood_adw_breakpoint_bin_add_max_width((uint64_t)(uintptr_t)bbin, 640, 603);
    void *wb = g_object_ref_sink(adw_wrap_box_new());
    void *av = g_object_ref_sink(adw_avatar_new(40, "Ada Lovelace", 1));
    void *pw = g_object_ref_sink(adw_password_entry_row_new());
    adw_wrap_box_append(wb, av);
    adw_wrap_box_remove_all(wb);
    blood_gobj_unref(pw);
    blood_gobj_unref(av);
    blood_gobj_unref(wb);
    blood_gobj_unref(bbin);
    blood_gobj_unref(pdlg);
    blood_gobj_unref(dlg);

    /* 7. Gestures, DnD, Hover, Color, Replaceable CSS, SpinButton, ViewSwitcherPolicy */
    blood_gobj_reset_queue();
    uint64_t cssp = blood_gtk_css_provider_new(650u);
    assert(cssp != 0);
    const char *css_rule = ".test-accent { color: #89b4fa; }";
    blood_gtk_css_provider_load(cssp, (const uint8_t *)css_rule, strlen(css_rule));
    blood_gtk_css_provider_remove(cssp);
    blood_gobj_unref((void *)(uintptr_t)cssp);

    void *box_dnd = g_object_ref_sink(gtk_box_new(0, 4));
    float rgba_out[4] = { -1.0f, -1.0f, -1.0f, -1.0f };
    blood_gtk_widget_get_color((uint64_t)(uintptr_t)box_dnd, rgba_out, 4);
    assert(rgba_out[3] >= 0.0f && rgba_out[3] <= 1.0f);
    assert(blood_gtk_widget_connect_click((uint64_t)(uintptr_t)box_dnd, 1u, 701u) != 0);
    assert(blood_gtk_connect_widget((uint64_t)(uintptr_t)box_dnd, 12u /* CONN_STATE_FLAGS */, 702u) != 0);
    const char *drag_id = "item-42";
    blood_gtk_widget_add_drag_source((uint64_t)(uintptr_t)box_dnd, (const uint8_t *)drag_id, strlen(drag_id), (uint64_t)(uintptr_t)box_dnd, 2);
    blood_gtk_widget_add_drop_target((uint64_t)(uintptr_t)box_dnd, 99, 703u, 2);

    void *spin = g_object_ref_sink(gtk_spin_button_new_with_range(0.0, 100.0, 1.0));
    assert(blood_gtk_connect_widget((uint64_t)(uintptr_t)spin, 11u /* CONN_SPIN_BUTTON */, 704u) != 0);
    gtk_spin_button_set_value(spin, 42.5);

    void *vsw = g_object_ref_sink(adw_view_switcher_new());
    assert(blood_adw_connect_widget((uint64_t)(uintptr_t)vsw, 12u /* CONN_VIEW_SWITCHER_POLICY */, 705u) != 0);
    adw_view_switcher_set_policy(vsw, 1 /* WIDE */);

    ev_n = blood_gobj_drain_events(evs, 8, ev_txt, sizeof(ev_txt), &ev_tw);
    int saw_spin = 0, saw_pol = 0;
    for (size_t i = 0; i < ev_n; ++i) {
        if (evs[i].kind == 4 && evs[i].slot == 704) {
            double v = 0.0;
            memcpy(&v, &evs[i].a, sizeof(double));
            if (v == 42.5) saw_spin = 1;
        } else if (evs[i].kind == 28 && evs[i].slot == 705 && evs[i].a == 1) {
            saw_pol = 1;
        }
    }
    assert(saw_spin == 1 && saw_pol == 1);
    blood_gobj_unref(vsw);
    blood_gobj_unref(spin);
    blood_gobj_unref(box_dnd);

    /* 8. GPU GSK Scene Paintable (full command replay + EV_RESIZE + texture ref reuse + auto-balance) */
    blood_gobj_reset_queue();
    uint64_t scene_tex = blood_gtk_texture_from_pixels(rgba, sizeof(rgba), 4, 3, 5, 16);
    assert(scene_tex != 0);
    uint64_t scene = blood_gtk_scene_new(801u);
    assert(scene != 0);
    blood_gtk_scene_set_size(scene, 640, 360);
    assert(gdk_paintable_get_intrinsic_width((void *)(uintptr_t)scene) == 640);
    assert(gdk_paintable_get_intrinsic_height((void *)(uintptr_t)scene) == 360);

    TestColorStop stops[3] = {
        { 0.0f, 0.1f, 0.1f, 0.2f, 0.0f },
        { 0.5f, 0.1f, 0.1f, 0.2f, 0.7f },
        { 1.0f, 0.1f, 0.1f, 0.2f, 1.0f },
    };
    TestSceneCmd scmds[10];
    memset(scmds, 0, sizeof(scmds));
    scmds[0] = (TestSceneCmd){ .kind = 0 /* COLOR */, .w = 640.0f, .h = 360.0f, .r = 0.1f, .g = 0.1f, .b = 0.15f, .a = 1.0f };
    scmds[1] = (TestSceneCmd){ .kind = 7 /* PUSH_ROUNDED_CLIP */, .x = 10.0f, .y = 10.0f, .w = 620.0f, .h = 340.0f, .p0 = 16.0f, .p1 = 16.0f, .p2 = 16.0f, .p3 = 16.0f };
    scmds[2] = (TestSceneCmd){ .kind = 8 /* PUSH_OPACITY */, .p0 = 0.85f };
    scmds[3] = (TestSceneCmd){ .kind = 1 /* TEXTURE */, .handle = scene_tex, .x = 0.0f, .y = 0.0f, .w = 640.0f, .h = 360.0f };
    scmds[4] = (TestSceneCmd){ .kind = 3 /* LINEAR_GRADIENT */, .stop_off = 0, .stop_len = 3, .x = 0.0f, .y = 180.0f, .w = 640.0f, .h = 180.0f, .p0 = 0.0f, .p1 = 180.0f, .p2 = 0.0f, .p3 = 360.0f };
    scmds[5] = (TestSceneCmd){ .kind = 4 /* RADIAL_GRADIENT */, .stop_off = 0, .stop_len = 2, .x = 0.0f, .y = 0.0f, .w = 200.0f, .h = 200.0f, .p0 = 100.0f, .p1 = 100.0f, .p2 = 80.0f, .p3 = 80.0f, .r = 0.0f, .g = 1.0f };
    scmds[6] = (TestSceneCmd){ .kind = 5 /* BORDER */, .x = 10.0f, .y = 10.0f, .w = 620.0f, .h = 340.0f, .p0 = 16.0f, .p1 = 2.0f, .r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 0.4f };
    scmds[7] = (TestSceneCmd){ .kind = 9 /* PUSH_BLUR */, .p0 = 4.0f };
    scmds[8] = (TestSceneCmd){ .kind = 11 /* SAVE */ };
    scmds[9] = (TestSceneCmd){ .kind = 13 /* TRANSLATE */, .x = 4.0f, .y = 4.0f };
    /* Intentionally leave 3 pushes + 1 save unpopped to verify automatic stack cleanup! */
    blood_gtk_scene_submit(scene, scmds, 10, stops, 3);
    /* Re-submit with same texture to verify ref-before-unref safety */
    blood_gtk_scene_submit(scene, scmds, 10, stops, 3);

    /* Compare original direct replay, first cached render, and subsequent cache reuse */
    size_t pixel_bytes = 640 * 360 * sizeof(uint32_t);
    uint32_t *first_frame = (uint32_t *)malloc(pixel_bytes);
    uint32_t *later_frame = (uint32_t *)malloc(pixel_bytes);
    assert(first_frame != NULL && later_frame != NULL);
    scene_pixels(scene, first_frame, 640, 360);
    for (int i = 0; i < 2; ++i) {
        scene_pixels(scene, later_frame, 640, 360);
        assert(!memcmp(first_frame, later_frame, pixel_bytes));
    }
    free(first_frame);
    free(later_frame);

    /* Resize notification must still fire before returning from cached_node */
    void *resize_snap = gtk_snapshot_new();
    gdk_paintable_snapshot((void *)(uintptr_t)scene, resize_snap, 800.0, 450.0);
    void *resize_node = gtk_snapshot_free_to_node(resize_snap);
    if (resize_node) gsk_render_node_unref(resize_node);

    test_retained_scene();

    ev_n = blood_gobj_drain_events(evs, 8, ev_txt, sizeof(ev_txt), &ev_tw);
    int saw_resize = 0;
    int saw_cached_resize = 0;
    for (size_t i = 0; i < ev_n; ++i) {
        if (evs[i].kind == 24 && evs[i].slot == 801 && evs[i].a == 640 && evs[i].b == 360) saw_resize = 1;
        if (evs[i].kind == 24 && evs[i].slot == 801 && evs[i].a == 800 && evs[i].b == 450) saw_cached_resize = 1;
    }
    assert(saw_resize == 1 && saw_cached_resize == 1);
    blood_gobj_unref((void *)(uintptr_t)scene);
    blood_gobj_unref((void *)(uintptr_t)scene_tex);

    /* 9. Generic Template-and-Slot VirtualView (GtkGridView + GtkListView + BloodSlotModel) */
    const char *bad_vview_xml = "<interface><broken";
    assert(blood_gtk_vview_new(1, (const uint8_t *)bad_vview_xml, strlen(bad_vview_xml), (const uint8_t *)"root", 4, 901u, 2u, 6u, 0) == 0);

    const char *card_xml =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
        "<interface>"
        "  <object class=\"GtkBox\" id=\"root\">"
        "    <property name=\"orientation\">vertical</property>"
        "    <child><object class=\"GtkButton\" id=\"play_btn\">"
        "      <property name=\"child\"><object class=\"GtkPicture\" id=\"poster\"/></property>"
        "    </object></child>"
        "    <child><object class=\"GtkLabel\" id=\"title\"/></child>"
        "    <child><object class=\"GtkProgressBar\" id=\"prog\"/></child>"
        "    <child><object class=\"GtkImage\" id=\"badge\"/></child>"
        "  </object>"
        "</interface>";
    uint64_t gv = blood_gtk_vview_new(
        1, (const uint8_t *)card_xml, strlen(card_xml), (const uint8_t *)"root", 4, 901u, 2u, 6u, 0
    );
    assert(gv != 0);
    g_object_ref_sink((void *)(uintptr_t)gv);

    blood_gtk_vview_add_bind(gv, 1 /* TEXT */, (const uint8_t *)"title", 5, NULL, 0, NULL, 0, 0, 0);
    blood_gtk_vview_add_bind(gv, 2 /* TOOLTIP */, (const uint8_t *)"title", 5, NULL, 0, NULL, 0, 0, 0);
    blood_gtk_vview_add_bind(gv, 3 /* TEXTURE */, (const uint8_t *)"poster", 6, NULL, 0, NULL, 0, 0, 0);
    blood_gtk_vview_add_bind(gv, 4 /* ICON */, (const uint8_t *)"badge", 5, NULL, 0, NULL, 0, 1, 0);
    blood_gtk_vview_add_bind(gv, 5 /* FRACTION */, (const uint8_t *)"prog", 4, NULL, 0, NULL, 0, 0, 1);
    blood_gtk_vview_add_bind(gv, 6 /* VISIBLE */, (const uint8_t *)"badge", 5, NULL, 0, NULL, 0, 0, 0);
    blood_gtk_vview_add_bind(gv, 7 /* CSS_CLASS */, (const uint8_t *)"root", 4, NULL, 0, (const uint8_t *)"watched", 7, 0, 0);
    blood_gtk_vview_add_bind(gv, 8 /* CLICK_ACTION */, (const uint8_t *)"play_btn", 8, NULL, 0, NULL, 0, 1, 0);
    blood_gtk_vview_add_bind(gv, 9 /* HOVER_CLASS */, (const uint8_t *)"play_btn", 8, (const uint8_t *)"poster", 6, (const uint8_t *)"hovered", 7, 0, 0);

    uint64_t vtex = blood_gtk_texture_from_pixels(rgba, sizeof(rgba), 4, 3, 5, 16);
    assert(vtex != 0);
    blood_gtk_vview_begin_batch(gv);
    blood_gtk_vview_set_len(gv, 128u);
    for (uint32_t i = 0; i < 128u; ++i) {
        char buf[32];
        int n = snprintf(buf, sizeof(buf), "Movie #%u", i);
        blood_gtk_vview_set_text(gv, i, 0, (const uint8_t *)buf, (size_t)n);
        blood_gtk_vview_set_text(gv, i, 1, (const uint8_t *)"object-select-symbolic", 22);
        blood_gtk_vview_set_float(gv, i, 0, (double)(i % 10u) / 10.0);
        blood_gtk_vview_set_flags(gv, i, (i & 1u) ? 1ULL : 0ULL);
    }
    blood_gtk_vview_set_texture(gv, 0, 0, vtex);
    blood_gtk_vview_set_texture(gv, 0, 0, vtex); /* self-reuse refcount check */
    blood_gtk_vview_end_batch(gv);
    assert(blood_gtk_vview_len(gv) == 128u);

    /* Verify GListModel identity contract on BloodSlotModel */
    void *gv_sel = gtk_grid_view_get_model((void *)(uintptr_t)gv);
    void *gv_model = gtk_no_selection_get_model(gv_sel);
    assert(g_list_model_get_n_items(gv_model) == 128u);
    void *gi0a = g_list_model_get_item(gv_model, 0u);
    void *gi0b = g_list_model_get_item(gv_model, 0u);
    void *gi1 = g_list_model_get_item(gv_model, 1u);
    assert(gi0a != NULL && gi0a == gi0b && gi1 != NULL && gi1 != gi0a);

    /* Shrink while live items exist, then live-update */
    blood_gtk_vview_set_len(gv, 1u);
    assert(blood_gtk_vview_len(gv) == 1u);
    blood_gtk_vview_set_flag_bit(gv, 0, 0, 1);
    blood_gtk_vview_set_texture(gv, 0, 0, 0);
    blood_gobj_unref(gi0a);
    blood_gobj_unref(gi0b);
    blood_gobj_unref(gi1);
    blood_gobj_unref((void *)(uintptr_t)vtex);
    blood_gobj_unref((void *)(uintptr_t)gv);

    /* Also exercise VirtualList with SingleSelection */
    uint64_t vl = blood_gtk_vview_new(
        0, (const uint8_t *)card_xml, strlen(card_xml), (const uint8_t *)"root", 4, 902u, 0u, 0u, 1
    );
    assert(vl != 0);
    g_object_ref_sink((void *)(uintptr_t)vl);
    blood_gtk_vview_set_len(vl, 5u);
    assert(blood_gtk_vview_len(vl) == 5u);
    blood_gobj_unref((void *)(uintptr_t)vl);

    /* 10. Safe reorder helpers, idempotent label setter, CAPTURE phase click, DnD motion, ViewStack reorder */
    void *lbl = g_object_ref_sink(gtk_label_new("initial"));
    assert(blood_gtk_label_set_text_if_changed((uint64_t)(uintptr_t)lbl, (const uint8_t *)"initial", 7) == 0);
    assert(blood_gtk_label_set_text_if_changed((uint64_t)(uintptr_t)lbl, (const uint8_t *)"changed", 7) == 1);
    assert(blood_gtk_label_set_text_if_changed((uint64_t)(uintptr_t)lbl, (const uint8_t *)"changed", 7) == 0);
    blood_gobj_unref(lbl);

    void *lb = g_object_ref_sink(gtk_list_box_new());
    void *r0 = g_object_ref_sink(gtk_list_box_row_new());
    void *r1 = g_object_ref_sink(gtk_list_box_row_new());
    void *r2 = g_object_ref_sink(gtk_list_box_row_new());
    gtk_list_box_append(lb, r0);
    gtk_list_box_append(lb, r1);
    gtk_list_box_append(lb, r2);
    assert(gtk_list_box_get_row_at_index(lb, 0) == r0);
    blood_gtk_listbox_move_row((uint64_t)(uintptr_t)lb, (uint64_t)(uintptr_t)r2, 0);
    assert(gtk_list_box_get_row_at_index(lb, 0) == r2);
    assert(gtk_list_box_get_row_at_index(lb, 1) == r0);
    assert(blood_gtk_widget_connect_click_phase((uint64_t)(uintptr_t)r2, 1u, 1 /* CAPTURE */, 950u) != 0);
    blood_gtk_widget_add_drop_target_motion((uint64_t)(uintptr_t)r2, 7, 951u, 952u, 2);
    blood_gobj_unref(r2);
    blood_gobj_unref(r1);
    blood_gobj_unref(r0);
    blood_gobj_unref(lb);

    blood_gobj_reset_queue();
    void *vs2 = g_object_ref_sink(adw_view_stack_new());
    assert(blood_adw_connect_widget((uint64_t)(uintptr_t)vs2, 6 /* CONN_VIEW_STACK */, 960u) != 0);
    void *vc_a = g_object_ref_sink(gtk_box_new(1, 0));
    void *vc_b = g_object_ref_sink(gtk_box_new(1, 0));
    void *vc_c = g_object_ref_sink(gtk_box_new(1, 0));
    (void)adw_view_stack_add_titled_with_icon(vs2, vc_a, "a", "Alpha", "folder-symbolic");
    void *pg_b = adw_view_stack_add_titled_with_icon(vs2, vc_b, "b", "Beta", "star-symbolic");
    (void)adw_view_stack_add_titled_with_icon(vs2, vc_c, "c", "Gamma", "music-symbolic");
    adw_view_stack_page_set_badge_number(pg_b, 5u);
    adw_view_stack_page_set_needs_attention(pg_b, 1);
    adw_view_stack_set_visible_child_name(vs2, "b");
    blood_gobj_reset_queue();

    uint64_t reordered[3] = { (uint64_t)(uintptr_t)vc_c, (uint64_t)(uintptr_t)vc_a, (uint64_t)(uintptr_t)vc_b };
    blood_adw_view_stack_reorder_pages((uint64_t)(uintptr_t)vs2, reordered, 3);
    const char *vis_after = adw_view_stack_get_visible_child_name(vs2);
    assert(vis_after != NULL && strcmp(vis_after, "b") == 0);
    void *pg_b_after = adw_view_stack_get_page(vs2, vc_b);
    assert(pg_b_after != NULL);
    assert(adw_view_stack_page_get_badge_number(pg_b_after) == 5u);
    assert(adw_view_stack_page_get_needs_attention(pg_b_after) == 1);
    /* Reorder must suppress intermediate notify::visible-child-name signals! */
    ev_n = blood_gobj_drain_events(evs, 8, ev_txt, sizeof(ev_txt), &ev_tw);
    assert(ev_n == 0);
    blood_gobj_unref(vc_c);
    blood_gobj_unref(vc_b);
    blood_gobj_unref(vc_a);
    blood_gobj_unref(vs2);
}

int main(void) {
    test_event_queue_wrap_and_growth();
    test_event_queue_atomic_drain();
    test_utf8_clamp_never_splits();
    test_close_request_survives_flood_and_tick_coalesces();
    test_live_gtk_builder_vlist_and_widgets();
    printf("native_shim_asan: ALL CHECKS PASSED\n");
    return 0;
}
