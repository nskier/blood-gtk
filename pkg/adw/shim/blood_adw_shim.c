// Headerless C23 shim for Libadwaita 1.x widgets, breakpoints, style manager,
// toasts, preferences rows, and alert dialogs.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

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

#define BLOOD_CSTR_ENTER(ptr, len, name)                                     \
    char name##_stack[512];                                                  \
    char *name##_heap = NULL;                                                \
    const char *name = "";                                                   \
    do {                                                                     \
        if ((ptr) != NULL && (len) > 0) {                                    \
            char *dst = name##_stack;                                        \
            if ((len) >= sizeof(name##_stack)) {                             \
                name##_heap = (char *)malloc((len) + 1);                     \
                dst = name##_heap != NULL ? name##_heap : name##_stack;      \
            }                                                                \
            size_t n = (name##_heap == NULL && (len) >= sizeof(name##_stack)) \
                ? (sizeof(name##_stack) - 1)                                 \
                : (len);                                                     \
            memcpy(dst, (ptr), n);                                           \
            for (size_t name##_idx = 0; name##_idx < n; ++name##_idx) {      \
                if (dst[name##_idx] == '\0') dst[name##_idx] = ' ';          \
            }                                                                \
            dst[n] = '\0';                                                   \
            name = dst;                                                      \
        }                                                                    \
    } while (0)

#define BLOOD_CSTR_EXIT(name) \
    do {                      \
        free(name##_heap);    \
    } while (0)

typedef int gboolean;
typedef int gint;
typedef unsigned int guint;
typedef unsigned long GType;
typedef void *gpointer;
typedef void (*GCallback)(void);
typedef void (*GClosureNotify)(gpointer data, void *closure);

// Verified ABI on 64-bit Linux: sizeof(GValue) == 24, alignof(GValue) == 8, G_TYPE_BOOLEAN == 20
typedef struct {
    GType g_type;
    union {
        int64_t v_int64;
        uint64_t v_uint64;
        double v_double;
        gpointer v_pointer;
    } data[2];
} BloodGValue;

_Static_assert(sizeof(BloodGValue) == 24, "GValue must be 24 bytes on LP64");

extern gpointer g_object_ref_sink(gpointer obj);
extern void g_object_unref(gpointer obj);
extern unsigned long g_signal_connect_data(
    gpointer instance,
    const char *detailed_signal,
    GCallback c_handler,
    gpointer data,
    GClosureNotify destroy_data,
    int connect_flags
);
extern BloodGValue *g_value_init(BloodGValue *value, GType g_type);
extern void g_value_set_boolean(BloodGValue *value, gboolean v_boolean);
extern void g_value_unset(BloodGValue *value);
extern gboolean g_application_register(gpointer app, gpointer cancellable, void **error);
extern void g_application_hold(gpointer app);
extern void g_application_release(gpointer app);
extern char *g_markup_escape_text(const char *text, long length);
extern void g_free(gpointer mem);

static char *blood_escape_markup_if_needed(const char *s, size_t len) {
    if (!s || len == 0) return NULL;
    for (size_t k = 0; k < len; ++k) {
        if (s[k] == '&' || s[k] == '<' || s[k] == '>') {
            return g_markup_escape_text(s, (long)len);
        }
    }
    return NULL;
}

// Libadwaita C ABI
extern void adw_init(void);
extern gpointer adw_application_new(const char *app_id, gint flags);
extern gpointer adw_application_window_new(gpointer app);
extern void adw_application_window_set_content(gpointer win, gpointer content);
extern void adw_application_window_add_breakpoint(gpointer win, gpointer breakpoint);
extern gpointer adw_window_new(void);
extern void adw_window_set_content(gpointer win, gpointer content);
extern void adw_window_add_breakpoint(gpointer win, gpointer breakpoint);

extern gpointer adw_style_manager_get_default(void);
extern void adw_style_manager_set_color_scheme(gpointer sm, gint scheme);
extern gboolean adw_style_manager_get_dark(gpointer sm);

extern gpointer adw_toolbar_view_new(void);
extern void adw_toolbar_view_add_top_bar(gpointer tv, gpointer bar);
extern void adw_toolbar_view_add_bottom_bar(gpointer tv, gpointer bar);
extern void adw_toolbar_view_set_content(gpointer tv, gpointer content);
extern void adw_toolbar_view_set_top_bar_style(gpointer tv, gint style);

extern gpointer adw_header_bar_new(void);
extern void adw_header_bar_pack_start(gpointer hb, gpointer child);
extern void adw_header_bar_pack_end(gpointer hb, gpointer child);
extern void adw_header_bar_set_title_widget(gpointer hb, gpointer title_widget);
extern void adw_header_bar_set_show_end_title_buttons(gpointer hb, gboolean show);
extern void adw_header_bar_set_show_start_title_buttons(gpointer hb, gboolean show);

extern gpointer adw_window_title_new(const char *title, const char *subtitle);
extern void adw_window_title_set_title(gpointer wt, const char *title);
extern void adw_window_title_set_subtitle(gpointer wt, const char *subtitle);

extern gpointer adw_clamp_new(void);
extern void adw_clamp_set_child(gpointer clamp, gpointer child);
extern void adw_clamp_set_maximum_size(gpointer clamp, gint max_size);
extern void adw_clamp_set_tightening_threshold(gpointer clamp, gint threshold);

extern gpointer adw_toast_overlay_new(void);
extern void adw_toast_overlay_set_child(gpointer to, gpointer child);
extern void adw_toast_overlay_add_toast(gpointer to, gpointer toast);
extern gpointer adw_toast_new(const char *title);
extern void adw_toast_set_timeout(gpointer toast, guint timeout);

extern gpointer adw_preferences_page_new(void);
extern void adw_preferences_page_add(gpointer page, gpointer group);
extern gpointer adw_preferences_group_new(void);
extern void adw_preferences_group_set_title(gpointer group, const char *title);
extern void adw_preferences_group_set_description(gpointer group, const char *desc);
extern void adw_preferences_group_add(gpointer group, gpointer child);
extern void adw_preferences_group_remove(gpointer group, gpointer child);
extern void adw_preferences_row_set_title(gpointer row, const char *title);

extern gpointer adw_action_row_new(void);
extern void adw_action_row_set_subtitle(gpointer row, const char *subtitle);
extern void adw_action_row_add_prefix(gpointer row, gpointer widget);
extern void adw_action_row_add_suffix(gpointer row, gpointer widget);
extern void adw_action_row_set_activatable_widget(gpointer row, gpointer widget);

extern gpointer adw_switch_row_new(void);
extern void adw_switch_row_set_active(gpointer row, gboolean active);
extern gboolean adw_switch_row_get_active(gpointer row);

extern gpointer adw_entry_row_new(void);
extern void adw_entry_row_set_show_apply_button(gpointer row, gboolean show);
extern const char *gtk_editable_get_text(gpointer editable);
extern void gtk_editable_set_text(gpointer editable, const char *text);

extern gpointer adw_status_page_new(void);
extern void adw_status_page_set_title(gpointer sp, const char *title);
extern void adw_status_page_set_description(gpointer sp, const char *desc);
extern void adw_status_page_set_icon_name(gpointer sp, const char *icon);
extern void adw_status_page_set_child(gpointer sp, gpointer child);

extern gpointer adw_navigation_split_view_new(void);
extern void adw_navigation_split_view_set_sidebar(gpointer sv, gpointer page);
extern void adw_navigation_split_view_set_content(gpointer sv, gpointer page);
extern void adw_navigation_split_view_set_collapsed(gpointer sv, gboolean collapsed);
extern void adw_navigation_split_view_set_show_content(gpointer sv, gboolean show);
extern void adw_navigation_split_view_set_min_sidebar_width(gpointer sv, double width);
extern void adw_navigation_split_view_set_max_sidebar_width(gpointer sv, double width);
extern gpointer adw_navigation_page_new(gpointer child, const char *title);
extern void adw_navigation_page_set_title(gpointer page, const char *title);
extern void adw_navigation_page_set_child(gpointer page, gpointer child);

extern gpointer adw_breakpoint_condition_parse(const char *str);
extern gpointer adw_breakpoint_new(gpointer condition);
extern void adw_breakpoint_add_setter(gpointer bp, gpointer obj, const char *prop, const BloodGValue *val);

extern gpointer adw_banner_new(const char *title);
extern void adw_banner_set_title(gpointer banner, const char *title);
extern void adw_banner_set_button_label(gpointer banner, const char *label);
extern void adw_banner_set_revealed(gpointer banner, gboolean revealed);

extern gpointer adw_alert_dialog_new(const char *heading, const char *body);
extern void adw_alert_dialog_add_response(gpointer dlg, const char *id, const char *label);
extern void adw_alert_dialog_set_response_appearance(gpointer dlg, const char *id, gint appearance);
extern void adw_alert_dialog_set_default_response(gpointer dlg, const char *id);
extern void adw_alert_dialog_set_close_response(gpointer dlg, const char *id);
extern void adw_dialog_present(gpointer dlg, gpointer parent);

// v2 Libadwaita widgets: ComboRow, SpinRow, ExpanderRow, ViewStack, ViewSwitcher, BottomSheet, PreferencesDialog
extern gpointer gtk_string_list_new(const char *const *strings);
extern gpointer adw_combo_row_new(void);
extern void adw_combo_row_set_model(gpointer row, gpointer model);
extern void adw_combo_row_set_selected(gpointer row, guint position);
extern guint adw_combo_row_get_selected(gpointer row);
extern gpointer adw_spin_row_new_with_range(double min, double max, double step);
extern void adw_spin_row_set_value(gpointer row, double value);
extern double adw_spin_row_get_value(gpointer row);
extern gpointer adw_expander_row_new(void);
extern void adw_expander_row_set_subtitle(gpointer row, const char *subtitle);
extern void adw_expander_row_add_row(gpointer row, gpointer child);
extern void adw_expander_row_remove(gpointer row, gpointer child);
extern void adw_expander_row_set_expanded(gpointer row, gboolean expanded);
extern gboolean adw_expander_row_get_expanded(gpointer row);
extern gpointer adw_view_stack_new(void);
extern gpointer adw_view_stack_add_titled_with_icon(gpointer stack, gpointer child, const char *name, const char *title, const char *icon_name);
extern void adw_view_stack_set_visible_child_name(gpointer stack, const char *name);
extern const char *adw_view_stack_get_visible_child_name(gpointer stack);
extern gpointer adw_view_switcher_new(void);
extern void adw_view_switcher_set_stack(gpointer sw, gpointer stack);
extern void adw_view_switcher_set_policy(gpointer sw, gint policy);
extern gpointer adw_bottom_sheet_new(void);
extern void adw_bottom_sheet_set_content(gpointer bs, gpointer content);
extern void adw_bottom_sheet_set_sheet(gpointer bs, gpointer sheet);
extern void adw_bottom_sheet_set_open(gpointer bs, gboolean open);
extern gboolean adw_bottom_sheet_get_open(gpointer bs);
extern gpointer adw_preferences_dialog_new(void);
extern void adw_preferences_dialog_add(gpointer dlg, gpointer page);

// ---- Signal trampolines ----
static void on_switch_row_active(gpointer row, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t active = adw_switch_row_get_active(row) ? 1 : 0;
    blood_gobj_push_event(2u, slot, active, 0, NULL, 0);
}

static void on_action_row_activated(gpointer row, gpointer user_data) {
    (void)row;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    blood_gobj_push_event(1u, slot, 0, 0, NULL, 0);
}

static void on_entry_row_changed(gpointer row, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    const char *txt = gtk_editable_get_text(row);
    blood_gobj_push_event_cstr(3u, slot, 0, 0, txt != NULL ? txt : "");
}

static void on_alert_response(gpointer dlg, const char *response, gpointer user_data) {
    (void)dlg;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    blood_gobj_push_event_cstr(6u, slot, 0, 0, response != NULL ? response : "");
}

static void on_banner_clicked(gpointer banner, gpointer user_data) {
    (void)banner;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    blood_gobj_push_event(12u, slot, 0, 0, NULL, 0);
}

// ---- Public Blood FFI functions ----
void blood_adw_init(void) {
    adw_init();
}

uint64_t blood_adw_app_new(const uint8_t *id_ptr, size_t id_len, int32_t flags) {
    adw_init();
    BLOOD_CSTR_ENTER(id_ptr, id_len, app_id);
    gpointer app = adw_application_new(id_len > 0 ? app_id : NULL, flags);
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

void blood_adw_app_release(uint64_t app) {
    if (!app) return;
    g_application_release((gpointer)(uintptr_t)app);
}

uint64_t blood_adw_app_window_new(uint64_t app) {
    if (!app) return 0;
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_application_window_new((gpointer)(uintptr_t)app));
}

void blood_adw_app_window_set_content(uint64_t win, uint64_t content) {
    if (win) adw_application_window_set_content((gpointer)(uintptr_t)win, (gpointer)(uintptr_t)content);
}

void blood_adw_app_window_add_bool_breakpoint(
    uint64_t win,
    const uint8_t *cond_ptr, size_t cond_len,
    uint64_t target,
    const uint8_t *prop_ptr, size_t prop_len,
    int32_t val
) {
    if (!win || !target || cond_len == 0 || prop_len == 0) return;
    BLOOD_CSTR_ENTER(cond_ptr, cond_len, cond_s);
    BLOOD_CSTR_ENTER(prop_ptr, prop_len, prop_s);
    gpointer cond = adw_breakpoint_condition_parse(cond_s);
    if (cond) {
        gpointer bp = adw_breakpoint_new(cond);
        BloodGValue gv = {0};
        g_value_init(&gv, 20UL); // G_TYPE_BOOLEAN
        g_value_set_boolean(&gv, val ? 1 : 0);
        adw_breakpoint_add_setter(bp, (gpointer)(uintptr_t)target, prop_s, &gv);
        g_value_unset(&gv);
        adw_application_window_add_breakpoint((gpointer)(uintptr_t)win, bp);
    }
    BLOOD_CSTR_EXIT(prop_s);
    BLOOD_CSTR_EXIT(cond_s);
}

// Style manager
void blood_adw_set_color_scheme(int32_t scheme) {
    gpointer sm = adw_style_manager_get_default();
    if (sm) adw_style_manager_set_color_scheme(sm, scheme);
}

int32_t blood_adw_get_dark(void) {
    gpointer sm = adw_style_manager_get_default();
    return sm ? (adw_style_manager_get_dark(sm) ? 1 : 0) : 0;
}

// ToolbarView
uint64_t blood_adw_toolbar_view_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_toolbar_view_new());
}

void blood_adw_toolbar_view_add_top_bar(uint64_t tv, uint64_t bar) {
    if (tv && bar) adw_toolbar_view_add_top_bar((gpointer)(uintptr_t)tv, (gpointer)(uintptr_t)bar);
}

void blood_adw_toolbar_view_add_bottom_bar(uint64_t tv, uint64_t bar) {
    if (tv && bar) adw_toolbar_view_add_bottom_bar((gpointer)(uintptr_t)tv, (gpointer)(uintptr_t)bar);
}

void blood_adw_toolbar_view_set_content(uint64_t tv, uint64_t content) {
    if (tv) adw_toolbar_view_set_content((gpointer)(uintptr_t)tv, (gpointer)(uintptr_t)content);
}

void blood_adw_toolbar_view_set_top_style(uint64_t tv, int32_t style) {
    if (tv) adw_toolbar_view_set_top_bar_style((gpointer)(uintptr_t)tv, style);
}

// HeaderBar & WindowTitle
uint64_t blood_adw_header_bar_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_header_bar_new());
}

void blood_adw_header_bar_pack_start(uint64_t hb, uint64_t child) {
    if (hb && child) adw_header_bar_pack_start((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)child);
}

void blood_adw_header_bar_pack_end(uint64_t hb, uint64_t child) {
    if (hb && child) adw_header_bar_pack_end((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)child);
}

void blood_adw_header_bar_set_title_widget(uint64_t hb, uint64_t w) {
    if (hb) adw_header_bar_set_title_widget((gpointer)(uintptr_t)hb, (gpointer)(uintptr_t)w);
}

void blood_adw_header_bar_set_title_buttons(uint64_t hb, int32_t start, int32_t end) {
    if (!hb) return;
    adw_header_bar_set_show_start_title_buttons((gpointer)(uintptr_t)hb, start ? 1 : 0);
    adw_header_bar_set_show_end_title_buttons((gpointer)(uintptr_t)hb, end ? 1 : 0);
}

uint64_t blood_adw_window_title_new(const uint8_t *t_ptr, size_t t_len, const uint8_t *s_ptr, size_t s_len) {
    BLOOD_CSTR_ENTER(t_ptr, t_len, t);
    BLOOD_CSTR_ENTER(s_ptr, s_len, s);
    gpointer wt = adw_window_title_new(t, s);
    BLOOD_CSTR_EXIT(s);
    BLOOD_CSTR_EXIT(t);
    return (uint64_t)(uintptr_t)g_object_ref_sink(wt);
}

void blood_adw_window_title_set(uint64_t wt, const uint8_t *t_ptr, size_t t_len, const uint8_t *s_ptr, size_t s_len) {
    if (!wt) return;
    BLOOD_CSTR_ENTER(t_ptr, t_len, t);
    BLOOD_CSTR_ENTER(s_ptr, s_len, s);
    adw_window_title_set_title((gpointer)(uintptr_t)wt, t);
    adw_window_title_set_subtitle((gpointer)(uintptr_t)wt, s);
    BLOOD_CSTR_EXIT(s);
    BLOOD_CSTR_EXIT(t);
}

// Clamp
uint64_t blood_adw_clamp_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_clamp_new());
}

void blood_adw_clamp_set_child(uint64_t clamp, uint64_t child) {
    if (clamp) adw_clamp_set_child((gpointer)(uintptr_t)clamp, (gpointer)(uintptr_t)child);
}

void blood_adw_clamp_set_max_size(uint64_t clamp, int32_t max_size) {
    if (clamp) adw_clamp_set_maximum_size((gpointer)(uintptr_t)clamp, max_size);
}

// ToastOverlay
uint64_t blood_adw_toast_overlay_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_toast_overlay_new());
}

void blood_adw_toast_overlay_set_child(uint64_t to, uint64_t child) {
    if (to) adw_toast_overlay_set_child((gpointer)(uintptr_t)to, (gpointer)(uintptr_t)child);
}

void blood_adw_toast_overlay_show(uint64_t to, const uint8_t *ptr, size_t len, uint32_t timeout_sec) {
    if (!to) return;
    BLOOD_CSTR_ENTER(ptr, len, title);
    gpointer toast = adw_toast_new(title);
    if (timeout_sec > 0) adw_toast_set_timeout(toast, timeout_sec);
    adw_toast_overlay_add_toast((gpointer)(uintptr_t)to, toast);
    BLOOD_CSTR_EXIT(title);
}

// Preferences Page, Group, ActionRow, SwitchRow, EntryRow
uint64_t blood_adw_prefs_page_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_preferences_page_new());
}

void blood_adw_prefs_page_add(uint64_t page, uint64_t group) {
    if (page && group) adw_preferences_page_add((gpointer)(uintptr_t)page, (gpointer)(uintptr_t)group);
}

uint64_t blood_adw_prefs_group_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_preferences_group_new());
}

void blood_adw_prefs_group_set_title(uint64_t g, const uint8_t *ptr, size_t len) {
    if (!g) return;
    BLOOD_CSTR_ENTER(ptr, len, t);
    char *esc = blood_escape_markup_if_needed(t, strlen(t));
    adw_preferences_group_set_title((gpointer)(uintptr_t)g, esc ? esc : t);
    g_free(esc);
    BLOOD_CSTR_EXIT(t);
}

void blood_adw_prefs_group_set_desc(uint64_t g, const uint8_t *ptr, size_t len) {
    if (!g) return;
    BLOOD_CSTR_ENTER(ptr, len, d);
    char *esc = len > 0 ? blood_escape_markup_if_needed(d, strlen(d)) : NULL;
    adw_preferences_group_set_description((gpointer)(uintptr_t)g, len > 0 ? (esc ? esc : d) : NULL);
    g_free(esc);
    BLOOD_CSTR_EXIT(d);
}

void blood_adw_prefs_group_add(uint64_t g, uint64_t row) {
    if (g && row) adw_preferences_group_add((gpointer)(uintptr_t)g, (gpointer)(uintptr_t)row);
}

void blood_adw_prefs_group_remove(uint64_t g, uint64_t row) {
    if (g && row) adw_preferences_group_remove((gpointer)(uintptr_t)g, (gpointer)(uintptr_t)row);
}

void blood_adw_prefs_row_set_title(uint64_t row, const uint8_t *ptr, size_t len) {
    if (!row) return;
    BLOOD_CSTR_ENTER(ptr, len, t);
    char *esc = blood_escape_markup_if_needed(t, strlen(t));
    adw_preferences_row_set_title((gpointer)(uintptr_t)row, esc ? esc : t);
    g_free(esc);
    BLOOD_CSTR_EXIT(t);
}

uint64_t blood_adw_action_row_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_action_row_new());
}

void blood_adw_action_row_set_subtitle(uint64_t row, const uint8_t *ptr, size_t len) {
    if (!row) return;
    BLOOD_CSTR_ENTER(ptr, len, s);
    char *esc = len > 0 ? blood_escape_markup_if_needed(s, strlen(s)) : NULL;
    adw_action_row_set_subtitle((gpointer)(uintptr_t)row, len > 0 ? (esc ? esc : s) : NULL);
    g_free(esc);
    BLOOD_CSTR_EXIT(s);
}

void blood_adw_action_row_add_prefix(uint64_t row, uint64_t child) {
    if (row && child) adw_action_row_add_prefix((gpointer)(uintptr_t)row, (gpointer)(uintptr_t)child);
}

void blood_adw_action_row_add_suffix(uint64_t row, uint64_t child) {
    if (row && child) adw_action_row_add_suffix((gpointer)(uintptr_t)row, (gpointer)(uintptr_t)child);
}

void blood_adw_action_row_set_activatable(uint64_t row, uint64_t widget) {
    if (row) adw_action_row_set_activatable_widget((gpointer)(uintptr_t)row, (gpointer)(uintptr_t)widget);
}

uint64_t blood_adw_action_row_connect_activated(uint64_t row, uint32_t slot) {
    if (!row) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)row, "activated",
        (GCallback)on_action_row_activated, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_adw_switch_row_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_switch_row_new());
}

void blood_adw_switch_row_set_active(uint64_t row, int32_t active) {
    if (row) adw_switch_row_set_active((gpointer)(uintptr_t)row, active ? 1 : 0);
}

uint64_t blood_adw_switch_row_connect_active(uint64_t row, uint32_t slot) {
    if (!row) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)row, "notify::active",
        (GCallback)on_switch_row_active, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_adw_entry_row_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_entry_row_new());
}

void blood_adw_entry_row_set_text(uint64_t row, const uint8_t *ptr, size_t len) {
    if (!row) return;
    BLOOD_CSTR_ENTER(ptr, len, text);
    const char *cur = gtk_editable_get_text((gpointer)(uintptr_t)row);
    if (cur == NULL || strcmp(cur, text) != 0) {
        gtk_editable_set_text((gpointer)(uintptr_t)row, text);
    }
    BLOOD_CSTR_EXIT(text);
}

void blood_adw_entry_row_set_show_apply(uint64_t row, int32_t show) {
    if (row) adw_entry_row_set_show_apply_button((gpointer)(uintptr_t)row, show ? 1 : 0);
}

uint64_t blood_adw_entry_row_connect_changed(uint64_t row, uint32_t slot) {
    if (!row) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)row, "changed",
        (GCallback)on_entry_row_changed, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// StatusPage
uint64_t blood_adw_status_page_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_status_page_new());
}

void blood_adw_status_page_set_title(uint64_t sp, const uint8_t *ptr, size_t len) {
    if (!sp) return;
    BLOOD_CSTR_ENTER(ptr, len, t);
    adw_status_page_set_title((gpointer)(uintptr_t)sp, t);
    BLOOD_CSTR_EXIT(t);
}

void blood_adw_status_page_set_desc(uint64_t sp, const uint8_t *ptr, size_t len) {
    if (!sp) return;
    BLOOD_CSTR_ENTER(ptr, len, d);
    adw_status_page_set_description((gpointer)(uintptr_t)sp, len > 0 ? d : NULL);
    BLOOD_CSTR_EXIT(d);
}

void blood_adw_status_page_set_icon(uint64_t sp, const uint8_t *ptr, size_t len) {
    if (!sp) return;
    BLOOD_CSTR_ENTER(ptr, len, i);
    adw_status_page_set_icon_name((gpointer)(uintptr_t)sp, len > 0 ? i : NULL);
    BLOOD_CSTR_EXIT(i);
}

void blood_adw_status_page_set_child(uint64_t sp, uint64_t child) {
    if (sp) adw_status_page_set_child((gpointer)(uintptr_t)sp, (gpointer)(uintptr_t)child);
}

// NavigationSplitView & NavigationPage
uint64_t blood_adw_split_view_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_navigation_split_view_new());
}

void blood_adw_split_view_set_sidebar(uint64_t sv, uint64_t page) {
    if (sv) adw_navigation_split_view_set_sidebar((gpointer)(uintptr_t)sv, (gpointer)(uintptr_t)page);
}

void blood_adw_split_view_set_content(uint64_t sv, uint64_t page) {
    if (sv) adw_navigation_split_view_set_content((gpointer)(uintptr_t)sv, (gpointer)(uintptr_t)page);
}

void blood_adw_split_view_set_collapsed(uint64_t sv, int32_t collapsed) {
    if (sv) adw_navigation_split_view_set_collapsed((gpointer)(uintptr_t)sv, collapsed ? 1 : 0);
}

void blood_adw_split_view_set_show_content(uint64_t sv, int32_t show) {
    if (sv) adw_navigation_split_view_set_show_content((gpointer)(uintptr_t)sv, show ? 1 : 0);
}

void blood_adw_split_view_set_sidebar_bounds(uint64_t sv, double min_w, double max_w) {
    if (!sv) return;
    adw_navigation_split_view_set_min_sidebar_width((gpointer)(uintptr_t)sv, min_w);
    adw_navigation_split_view_set_max_sidebar_width((gpointer)(uintptr_t)sv, max_w);
}

uint64_t blood_adw_nav_page_new(uint64_t child, const uint8_t *ptr, size_t len) {
    BLOOD_CSTR_ENTER(ptr, len, t);
    gpointer p = adw_navigation_page_new((gpointer)(uintptr_t)child, t);
    BLOOD_CSTR_EXIT(t);
    return (uint64_t)(uintptr_t)g_object_ref_sink(p);
}

void blood_adw_nav_page_set_title(uint64_t page, const uint8_t *ptr, size_t len) {
    if (!page) return;
    BLOOD_CSTR_ENTER(ptr, len, t);
    adw_navigation_page_set_title((gpointer)(uintptr_t)page, t);
    BLOOD_CSTR_EXIT(t);
}

// Banner
uint64_t blood_adw_banner_new(const uint8_t *ptr, size_t len) {
    BLOOD_CSTR_ENTER(ptr, len, t);
    gpointer b = adw_banner_new(t);
    BLOOD_CSTR_EXIT(t);
    return (uint64_t)(uintptr_t)g_object_ref_sink(b);
}

void blood_adw_banner_set_title(uint64_t b, const uint8_t *ptr, size_t len) {
    if (!b) return;
    BLOOD_CSTR_ENTER(ptr, len, t);
    adw_banner_set_title((gpointer)(uintptr_t)b, t);
    BLOOD_CSTR_EXIT(t);
}

void blood_adw_banner_set_button_label(uint64_t b, const uint8_t *ptr, size_t len) {
    if (!b) return;
    BLOOD_CSTR_ENTER(ptr, len, l);
    adw_banner_set_button_label((gpointer)(uintptr_t)b, len > 0 ? l : NULL);
    BLOOD_CSTR_EXIT(l);
}

void blood_adw_banner_set_revealed(uint64_t b, int32_t rev) {
    if (b) adw_banner_set_revealed((gpointer)(uintptr_t)b, rev ? 1 : 0);
}

uint64_t blood_adw_banner_connect_clicked(uint64_t b, uint32_t slot) {
    if (!b) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)b, "button-clicked",
        (GCallback)on_banner_clicked, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

// AlertDialog (modern AdwDialog non-blocking sheet)
void blood_adw_present_alert(
    uint64_t parent_win,
    const uint8_t *heading_ptr, size_t heading_len,
    const uint8_t *body_ptr, size_t body_len,
    const uint8_t *cancel_ptr, size_t cancel_len,
    const uint8_t *confirm_ptr, size_t confirm_len,
    int32_t appearance,
    uint32_t slot
) {
    if (!parent_win) return;
    BLOOD_CSTR_ENTER(heading_ptr, heading_len, heading);
    BLOOD_CSTR_ENTER(body_ptr, body_len, body);
    BLOOD_CSTR_ENTER(cancel_ptr, cancel_len, cancel_lbl);
    BLOOD_CSTR_ENTER(confirm_ptr, confirm_len, confirm_lbl);

    gpointer dlg = adw_alert_dialog_new(heading, body);
    adw_alert_dialog_add_response(dlg, "cancel", cancel_len > 0 ? cancel_lbl : "Cancel");
    if (confirm_len > 0) {
        adw_alert_dialog_add_response(dlg, "confirm", confirm_lbl);
        adw_alert_dialog_set_response_appearance(dlg, "confirm", appearance);
        adw_alert_dialog_set_default_response(dlg, "confirm");
    }
    adw_alert_dialog_set_close_response(dlg, "cancel");
    g_signal_connect_data(dlg, "response", (GCallback)on_alert_response, (gpointer)(uintptr_t)slot, NULL, 0);
    adw_dialog_present(dlg, (gpointer)(uintptr_t)parent_win);

    BLOOD_CSTR_EXIT(confirm_lbl);
    BLOOD_CSTR_EXIT(cancel_lbl);
    BLOOD_CSTR_EXIT(body);
    BLOOD_CSTR_EXIT(heading);
}

// ---- v2 Signal trampolines ----
static void on_combo_row_selected(gpointer row, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t sel = (int64_t)adw_combo_row_get_selected(row);
    blood_gobj_push_event(5u, slot, sel, 0, NULL, 0);
}

static void on_spin_row_value(gpointer row, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    double val = adw_spin_row_get_value(row);
    int64_t bits = 0;
    memcpy(&bits, &val, sizeof(double));
    blood_gobj_push_event(4u, slot, bits, 0, NULL, 0);
}

static void on_expander_row_expanded(gpointer row, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t exp = adw_expander_row_get_expanded(row) ? 1 : 0;
    blood_gobj_push_event(15u, slot, exp, 0, NULL, 0);
}

static void on_bottom_sheet_open(gpointer bs, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    int64_t open = adw_bottom_sheet_get_open(bs) ? 1 : 0;
    blood_gobj_push_event(15u, slot, open, 0, NULL, 0);
}

static void on_view_stack_visible(gpointer stack, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    const char *name = adw_view_stack_get_visible_child_name(stack);
    blood_gobj_push_event_cstr(16u, slot, 0, 0, name ? name : "");
}

// ---- v2 Libadwaita widget FFI ----
uint64_t blood_adw_combo_row_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_combo_row_new());
}

void blood_adw_combo_row_set_items(uint64_t row, const uint8_t *ptr, size_t len) {
    if (!row) return;
    if (len == 0 || !ptr) {
        gpointer empty = gtk_string_list_new(NULL);
        adw_combo_row_set_model((gpointer)(uintptr_t)row, empty);
        g_object_unref(empty);
        return;
    }
    char *copy = (char *)malloc(len + 1);
    if (!copy) return;
    memcpy(copy, ptr, len);
    copy[len] = '\0';
    size_t count = 1;
    for (size_t k = 0; k < len; ++k) {
        if (copy[k] == '\n') count++;
    }
    if (copy[len - 1] == '\n') count--;
    const char **ptrs = (const char **)malloc((count + 1) * sizeof(const char *));
    if (!ptrs) {
        free(copy);
        return;
    }
    size_t idx = 0;
    char *cur = copy;
    for (size_t k = 0; k <= len && idx < count; ++k) {
        if (k == len || copy[k] == '\n') {
            copy[k] = '\0';
            ptrs[idx++] = cur;
            cur = copy + k + 1;
        }
    }
    ptrs[idx] = NULL;
    gpointer sl = gtk_string_list_new(ptrs);
    adw_combo_row_set_model((gpointer)(uintptr_t)row, sl);
    g_object_unref(sl);
    free(ptrs);
    free(copy);
}

void blood_adw_combo_row_set_selected(uint64_t row, uint32_t pos) {
    if (row) adw_combo_row_set_selected((gpointer)(uintptr_t)row, pos);
}

uint64_t blood_adw_combo_row_connect_selected(uint64_t row, uint32_t slot) {
    if (!row) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)row, "notify::selected",
        (GCallback)on_combo_row_selected, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_adw_spin_row_new(double min_val, double max_val, double step) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_spin_row_new_with_range(min_val, max_val, step));
}

void blood_adw_spin_row_set_value(uint64_t row, double val) {
    if (row) adw_spin_row_set_value((gpointer)(uintptr_t)row, val);
}

uint64_t blood_adw_spin_row_connect_changed(uint64_t row, uint32_t slot) {
    if (!row) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)row, "notify::value",
        (GCallback)on_spin_row_value, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_adw_expander_row_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_expander_row_new());
}

void blood_adw_expander_row_set_subtitle(uint64_t row, const uint8_t *ptr, size_t len) {
    if (!row) return;
    BLOOD_CSTR_ENTER(ptr, len, s);
    char *esc = len > 0 ? blood_escape_markup_if_needed(s, strlen(s)) : NULL;
    adw_expander_row_set_subtitle((gpointer)(uintptr_t)row, len > 0 ? (esc ? esc : s) : NULL);
    g_free(esc);
    BLOOD_CSTR_EXIT(s);
}

void blood_adw_expander_row_add_row(uint64_t row, uint64_t child) {
    if (row && child) adw_expander_row_add_row((gpointer)(uintptr_t)row, (gpointer)(uintptr_t)child);
}

void blood_adw_expander_row_remove(uint64_t row, uint64_t child) {
    if (row && child) adw_expander_row_remove((gpointer)(uintptr_t)row, (gpointer)(uintptr_t)child);
}

void blood_adw_expander_row_set_expanded(uint64_t row, int32_t expanded) {
    if (row) adw_expander_row_set_expanded((gpointer)(uintptr_t)row, expanded ? 1 : 0);
}

uint64_t blood_adw_expander_row_connect_expanded(uint64_t row, uint32_t slot) {
    if (!row) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)row, "notify::expanded",
        (GCallback)on_expander_row_expanded, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_adw_view_stack_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_view_stack_new());
}

void blood_adw_view_stack_add_page(
    uint64_t stack,
    uint64_t child,
    const uint8_t *n_ptr, size_t n_len,
    const uint8_t *t_ptr, size_t t_len,
    const uint8_t *i_ptr, size_t i_len
) {
    if (!stack || !child) return;
    BLOOD_CSTR_ENTER(n_ptr, n_len, name);
    BLOOD_CSTR_ENTER(t_ptr, t_len, title);
    BLOOD_CSTR_ENTER(i_ptr, i_len, icon);
    adw_view_stack_add_titled_with_icon(
        (gpointer)(uintptr_t)stack,
        (gpointer)(uintptr_t)child,
        name,
        title,
        i_len > 0 ? icon : NULL
    );
    BLOOD_CSTR_EXIT(icon);
    BLOOD_CSTR_EXIT(title);
    BLOOD_CSTR_EXIT(name);
}

void blood_adw_view_stack_set_visible(uint64_t stack, const uint8_t *ptr, size_t len) {
    if (!stack || len == 0) return;
    BLOOD_CSTR_ENTER(ptr, len, name);
    adw_view_stack_set_visible_child_name((gpointer)(uintptr_t)stack, name);
    BLOOD_CSTR_EXIT(name);
}

uint64_t blood_adw_view_stack_connect_visible(uint64_t stack, uint32_t slot) {
    if (!stack) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)stack, "notify::visible-child-name",
        (GCallback)on_view_stack_visible, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_adw_view_switcher_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_view_switcher_new());
}

void blood_adw_view_switcher_set_stack(uint64_t sw, uint64_t stack) {
    if (sw) adw_view_switcher_set_stack((gpointer)(uintptr_t)sw, (gpointer)(uintptr_t)stack);
}

void blood_adw_view_switcher_set_policy(uint64_t sw, int32_t policy) {
    if (sw) adw_view_switcher_set_policy((gpointer)(uintptr_t)sw, policy);
}

uint64_t blood_adw_bottom_sheet_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_bottom_sheet_new());
}

void blood_adw_bottom_sheet_set_content(uint64_t bs, uint64_t content) {
    if (bs) adw_bottom_sheet_set_content((gpointer)(uintptr_t)bs, (gpointer)(uintptr_t)content);
}

void blood_adw_bottom_sheet_set_sheet(uint64_t bs, uint64_t sheet) {
    if (bs) adw_bottom_sheet_set_sheet((gpointer)(uintptr_t)bs, (gpointer)(uintptr_t)sheet);
}

void blood_adw_bottom_sheet_set_open(uint64_t bs, int32_t open) {
    if (bs) adw_bottom_sheet_set_open((gpointer)(uintptr_t)bs, open ? 1 : 0);
}

uint64_t blood_adw_bottom_sheet_connect_open(uint64_t bs, uint32_t slot) {
    if (!bs) return 0;
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)bs, "notify::open",
        (GCallback)on_bottom_sheet_open, (gpointer)(uintptr_t)slot, NULL, 0
    );
}

uint64_t blood_adw_prefs_dialog_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_preferences_dialog_new());
}

void blood_adw_prefs_dialog_add(uint64_t dlg, uint64_t page) {
    if (dlg && page) adw_preferences_dialog_add((gpointer)(uintptr_t)dlg, (gpointer)(uintptr_t)page);
}

void blood_adw_dialog_present(uint64_t dlg, uint64_t parent_win) {
    if (dlg && parent_win) adw_dialog_present((gpointer)(uintptr_t)dlg, (gpointer)(uintptr_t)parent_win);
}
