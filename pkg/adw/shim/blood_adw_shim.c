// Headerless C23 shim for Libadwaita 1.x callbacks, GValue breakpoints, alert dialogs,
// GtkStringList combo rows, and direct-API compatibility.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__clang__)
#define BLOOD_COLD __attribute__((cold, minsize))
#elif defined(__GNUC__)
#define BLOOD_COLD __attribute__((cold, optimize("Os")))
#else
#define BLOOD_COLD
#endif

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

// Cross-shim shared helpers exported by pkg/gtk/shim/blood_gtk_shim.c
extern const char *blood_gtk_cstr_make_cold(
    const uint8_t *ptr, size_t len, char *stack_buf, size_t stack_cap, char **heap_out
);
extern uint64_t blood_gtk_app_finish(void *app);

#define BLOOD_CSTR_ENTER(ptr, len, name)                                     \
    char name##_stack[256];                                                  \
    char *name##_heap = NULL;                                                \
    const char *name = blood_gtk_cstr_make_cold((ptr), (len), name##_stack, sizeof(name##_stack), &name##_heap)

#define BLOOD_CSTR_EXIT(name) \
    do {                      \
        if (__builtin_expect(name##_heap != NULL, 0)) free(name##_heap); \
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

extern uint64_t blood_gtk_connect_slot(uint64_t obj, const char *sig, GCallback cb, uint32_t slot);
extern gpointer g_object_ref_sink(gpointer obj);
extern BloodGValue *g_value_init(BloodGValue *value, GType g_type);
extern void g_value_set_boolean(BloodGValue *value, gboolean v_boolean);
extern void g_value_unset(BloodGValue *value);
extern void g_application_release(gpointer app);

// Minimal Libadwaita symbols needed by C helpers & signal callbacks
extern gboolean gtk_init_check(void);
extern void adw_init(void);
extern gpointer adw_application_new(const char *app_id, gint flags);
extern gpointer adw_application_window_new(gpointer app);
extern void adw_application_window_add_breakpoint(gpointer win, gpointer breakpoint);
extern gpointer adw_toolbar_view_new(void);
extern gpointer adw_header_bar_new(void);
extern gpointer adw_window_title_new(const char *title, const char *subtitle);
extern gpointer adw_breakpoint_condition_new_length(gint type, double value, gint unit);
extern gpointer adw_breakpoint_new(gpointer condition);
extern void adw_breakpoint_add_setter(gpointer bp, gpointer obj, const char *prop, const BloodGValue *val);
extern gpointer adw_alert_dialog_new(const char *heading, const char *body);
extern void adw_alert_dialog_add_response(gpointer dlg, const char *id, const char *label);
extern void adw_alert_dialog_set_response_appearance(gpointer dlg, const char *id, gint appearance);
extern void adw_alert_dialog_set_default_response(gpointer dlg, const char *id);
extern void adw_alert_dialog_set_close_response(gpointer dlg, const char *id);
extern void adw_dialog_present(gpointer dlg, gpointer parent);
extern gboolean adw_switch_row_get_active(gpointer row);
extern guint adw_combo_row_get_selected(gpointer row);
extern double adw_spin_row_get_value(gpointer row);
extern gboolean adw_expander_row_get_expanded(gpointer row);
extern const char *adw_view_stack_get_visible_child_name(gpointer stack);
extern gboolean adw_bottom_sheet_get_open(gpointer bs);
extern void blood_gobj_begin_batch(void);
extern void blood_gobj_end_batch(void);
extern gpointer g_object_ref(gpointer obj);
extern void g_object_unref(gpointer obj);
extern gpointer adw_view_stack_get_page(gpointer stack, gpointer child);
extern gpointer adw_view_stack_get_visible_child(gpointer stack);
extern void adw_view_stack_set_visible_child(gpointer stack, gpointer child);
extern void adw_view_stack_remove(gpointer stack, gpointer child);
extern gpointer adw_view_stack_add_named(gpointer stack, gpointer child, const char *name);
extern gpointer adw_view_stack_add_titled_with_icon(
    gpointer stack, gpointer child, const char *name, const char *title, const char *icon_name
);
extern const char *adw_view_stack_page_get_name(gpointer page);
extern const char *adw_view_stack_page_get_title(gpointer page);
extern const char *adw_view_stack_page_get_icon_name(gpointer page);
extern gboolean adw_view_stack_page_get_use_underline(gpointer page);
extern void adw_view_stack_page_set_use_underline(gpointer page, gboolean use_underline);
extern guint adw_view_stack_page_get_badge_number(gpointer page);
extern void adw_view_stack_page_set_badge_number(gpointer page, guint badge_number);
extern gboolean adw_view_stack_page_get_needs_attention(gpointer page);
extern void adw_view_stack_page_set_needs_attention(gpointer page, gboolean needs_attention);

extern const char *adw_navigation_page_get_title(gpointer page);
extern const char *adw_navigation_page_get_tag(gpointer page);
extern gint adw_view_switcher_get_policy(gpointer switcher);
extern void adw_breakpoint_bin_add_breakpoint(gpointer bin, gpointer breakpoint);
extern const char *gtk_editable_get_text(gpointer editable);

// ---- Signal trampolines ----
BLOOD_COLD
static void on_switch_row_active(gpointer row, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(2u, (uint32_t)(uintptr_t)user_data, adw_switch_row_get_active(row) ? 1 : 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_alert_response(gpointer dlg, const char *response, gpointer user_data) {
    (void)dlg;
    blood_gobj_push_event_cstr(6u, (uint32_t)(uintptr_t)user_data, 0, 0, response != NULL ? response : "");
}

BLOOD_COLD
static void on_banner_clicked(gpointer banner, gpointer user_data) {
    (void)banner;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(12u, (uint32_t)(uintptr_t)user_data, 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_combo_row_selected(gpointer row, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(5u, (uint32_t)(uintptr_t)user_data, (int64_t)adw_combo_row_get_selected(row), 0, NULL, 0);
}

BLOOD_COLD
static void on_spin_row_value(gpointer row, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    double val = adw_spin_row_get_value(row);
    int64_t bits = 0;
    memcpy(&bits, &val, sizeof(double));
    blood_gobj_push_event(4u, (uint32_t)(uintptr_t)user_data, bits, 0, NULL, 0);
}

BLOOD_COLD
static void on_expander_row_expanded(gpointer row, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(15u, (uint32_t)(uintptr_t)user_data, adw_expander_row_get_expanded(row) ? 1 : 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_bottom_sheet_open(gpointer bs, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(15u, (uint32_t)(uintptr_t)user_data, adw_bottom_sheet_get_open(bs) ? 1 : 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_view_stack_visible(gpointer stack, gpointer pspec, gpointer user_data) {
    (void)pspec;
    if (blood_gobj_is_suppressed()) return;
    const char *name = adw_view_stack_get_visible_child_name(stack);
    blood_gobj_push_event_cstr(16u, (uint32_t)(uintptr_t)user_data, 0, 0, name ? name : "");
}

BLOOD_COLD
static void on_nav_view_popped(gpointer nv, gpointer page, gpointer user_data) {
    (void)nv;
    if (blood_gobj_is_suppressed()) return;
    const char *label = NULL;
    if (page != NULL) {
        label = adw_navigation_page_get_tag(page);
        if (label == NULL || label[0] == '\0') {
            label = adw_navigation_page_get_title(page);
        }
    }
    blood_gobj_push_event_cstr(
        20u, (uint32_t)(uintptr_t)user_data, (int64_t)(uintptr_t)page, 0, label ? label : ""
    );
}

BLOOD_COLD
static void on_dialog_closed(gpointer dlg, gpointer user_data) {
    (void)dlg;
    blood_gobj_push_event(21u, (uint32_t)(uintptr_t)user_data, 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_action_row_activated(gpointer row, gpointer user_data) {
    (void)row;
    if (blood_gobj_is_suppressed()) return;
    blood_gobj_push_event(18u, (uint32_t)(uintptr_t)user_data, 0, 0, NULL, 0);
}

BLOOD_COLD
static void on_entry_row_activated(gpointer row, gpointer user_data) {
    if (blood_gobj_is_suppressed()) return;
    const char *txt = gtk_editable_get_text(row);
    blood_gobj_push_event_cstr(18u, (uint32_t)(uintptr_t)user_data, 0, 0, txt ? txt : "");
}

BLOOD_COLD
static void on_view_switcher_policy(gpointer sw, gpointer pspec, gpointer user_data) {
    (void)pspec;
    blood_gobj_push_event(28u, (uint32_t)(uintptr_t)user_data, (int64_t)adw_view_switcher_get_policy(sw), 0, NULL, 0);
}

BLOOD_COLD
static void on_breakpoint_apply(gpointer bp, gpointer user_data) {
    (void)bp;
    blood_gobj_push_event(22u, (uint32_t)(uintptr_t)user_data, 1, 0, NULL, 0);
}

BLOOD_COLD
static void on_breakpoint_unapply(gpointer bp, gpointer user_data) {
    (void)bp;
    blood_gobj_push_event(22u, (uint32_t)(uintptr_t)user_data, 0, 0, NULL, 0);
}

// ---- Minimal direct-API compatibility constructors & lifecycle ----
BLOOD_COLD
uint64_t blood_adw_app_new(const uint8_t *id_ptr, size_t id_len, int32_t flags) {
    if (!gtk_init_check()) return 0;
    adw_init();
    BLOOD_CSTR_ENTER(id_ptr, id_len, app_id);
    gpointer app = adw_application_new(id_len > 0 ? app_id : NULL, flags);
    BLOOD_CSTR_EXIT(app_id);
    return blood_gtk_app_finish(app);
}

BLOOD_COLD
void blood_adw_app_release(uint64_t app) {
    if (app) g_application_release((gpointer)(uintptr_t)app);
}

BLOOD_COLD
uint64_t blood_adw_app_window_new(uint64_t app) {
    if (!app) return 0;
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_application_window_new((gpointer)(uintptr_t)app));
}

BLOOD_COLD
uint64_t blood_adw_toolbar_view_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_toolbar_view_new());
}

BLOOD_COLD
uint64_t blood_adw_header_bar_new(void) {
    return (uint64_t)(uintptr_t)g_object_ref_sink(adw_header_bar_new());
}

BLOOD_COLD
uint64_t blood_adw_window_title_new(const uint8_t *t_ptr, size_t t_len, const uint8_t *s_ptr, size_t s_len) {
    BLOOD_CSTR_ENTER(t_ptr, t_len, t);
    BLOOD_CSTR_ENTER(s_ptr, s_len, s);
    gpointer wt = adw_window_title_new(t, s);
    BLOOD_CSTR_EXIT(s);
    BLOOD_CSTR_EXIT(t);
    return (uint64_t)(uintptr_t)g_object_ref_sink(wt);
}

// ---- Genuine GValue / callback helpers ----
BLOOD_COLD
void blood_adw_app_window_add_max_width_breakpoint(uint64_t win, int32_t max_width_sp, uint64_t target) {
    if (!win || !target || max_width_sp <= 0) return;
    // ADW_BREAKPOINT_CONDITION_MAX_WIDTH = 1, ADW_LENGTH_UNIT_SP = 2
    gpointer cond = adw_breakpoint_condition_new_length(1, (double)max_width_sp, 2);
    if (cond) {
        gpointer bp = adw_breakpoint_new(cond);
        BloodGValue gv = {0};
        g_value_init(&gv, 20UL); // G_TYPE_BOOLEAN
        g_value_set_boolean(&gv, 1);
        adw_breakpoint_add_setter(bp, (gpointer)(uintptr_t)target, "collapsed", &gv);
        g_value_unset(&gv);
        adw_application_window_add_breakpoint((gpointer)(uintptr_t)win, bp);
    }
}

BLOOD_COLD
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
    (void)blood_gtk_connect_slot((uint64_t)(uintptr_t)dlg, "response", (GCallback)on_alert_response, slot);
    adw_dialog_present(dlg, (gpointer)(uintptr_t)parent_win);

    BLOOD_CSTR_EXIT(confirm_lbl);
    BLOOD_CSTR_EXIT(cancel_lbl);
    BLOOD_CSTR_EXIT(body);
    BLOOD_CSTR_EXIT(heading);
}

BLOOD_COLD
uint64_t blood_adw_connect_widget(uint64_t obj, uint32_t kind, uint32_t slot) {
    static const struct { const char *sig; GCallback cb; } tbl[12] = {
        { "notify::active",             (GCallback)on_switch_row_active },
        { "button-clicked",             (GCallback)on_banner_clicked },
        { "notify::selected",           (GCallback)on_combo_row_selected },
        { "notify::value",              (GCallback)on_spin_row_value },
        { "notify::expanded",           (GCallback)on_expander_row_expanded },
        { "notify::visible-child-name", (GCallback)on_view_stack_visible },
        { "notify::open",               (GCallback)on_bottom_sheet_open },
        { "popped",                     (GCallback)on_nav_view_popped },
        { "closed",                     (GCallback)on_dialog_closed },
        { "activated",                  (GCallback)on_action_row_activated },
        { "entry-activated",            (GCallback)on_entry_row_activated },
        { "notify::policy",             (GCallback)on_view_switcher_policy },
    };
    if (kind < 1u || kind > 12u) return 0;
    return blood_gtk_connect_slot(obj, tbl[kind - 1u].sig, tbl[kind - 1u].cb, slot);
}

BLOOD_COLD
void blood_adw_breakpoint_bin_add_max_width(uint64_t bin, int32_t max_width_px, uint32_t slot) {
    if (!bin || max_width_px <= 0) return;
    // ADW_BREAKPOINT_CONDITION_MAX_WIDTH = 1, ADW_LENGTH_UNIT_PX = 0
    gpointer cond = adw_breakpoint_condition_new_length(1, (double)max_width_px, 0);
    if (!cond) return;
    gpointer bp = adw_breakpoint_new(cond);
    if (!bp) return;
    if (slot != 0u) {
        (void)blood_gtk_connect_slot((uint64_t)(uintptr_t)bp, "apply", (GCallback)on_breakpoint_apply, slot);
        (void)blood_gtk_connect_slot((uint64_t)(uintptr_t)bp, "unapply", (GCallback)on_breakpoint_unapply, slot);
    }
    adw_breakpoint_bin_add_breakpoint((gpointer)(uintptr_t)bin, bp);
}

BLOOD_COLD
static size_t blood_adw_copy_cstr(const char *s, uint8_t *dst, size_t cap) {
    if (!s || !dst || cap == 0) return 0;
    size_t n = strlen(s);
    if (n > cap) n = cap;
    if (n > 0) memcpy(dst, s, n);
    return n;
}

BLOOD_COLD
size_t blood_adw_nav_page_get_title(uint64_t page, uint8_t *dst, size_t cap) {
    if (!page) return 0;
    return blood_adw_copy_cstr(adw_navigation_page_get_title((gpointer)(uintptr_t)page), dst, cap);
}

BLOOD_COLD
size_t blood_adw_nav_page_get_tag(uint64_t page, uint8_t *dst, size_t cap) {
    if (!page) return 0;
    return blood_adw_copy_cstr(adw_navigation_page_get_tag((gpointer)(uintptr_t)page), dst, cap);
}

BLOOD_COLD
size_t blood_adw_view_stack_get_visible_name(uint64_t stack, uint8_t *dst, size_t cap) {
    if (!stack) return 0;
    return blood_adw_copy_cstr(adw_view_stack_get_visible_child_name((gpointer)(uintptr_t)stack), dst, cap);
}

typedef struct {
    gpointer child;
    char *name;
    char *title;
    char *icon;
    gboolean use_underline;
    guint badge_number;
    gboolean needs_attention;
} BloodSavedStackPage;

BLOOD_COLD
static char *blood_adw_strdup_opt(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    char *out = (char *)malloc(n + 1u);
    if (!out) return NULL;
    memcpy(out, s, n + 1u);
    return out;
}

BLOOD_COLD
void blood_adw_view_stack_reorder_pages(uint64_t stack_h, const uint64_t *children, size_t len) {
    if (!stack_h || !children || len < 2u) return;
    gpointer stack = (gpointer)(uintptr_t)stack_h;

    BloodSavedStackPage *saved = (BloodSavedStackPage *)calloc(len, sizeof(BloodSavedStackPage));
    if (!saved) return;

    size_t count = 0;
    for (size_t i = 0; i < len; i++) {
        if (children[i] == 0u) continue;
        gpointer child = (gpointer)(uintptr_t)children[i];
        // Skip duplicate handles in the input slice.
        bool dup = false;
        for (size_t j = 0; j < count; j++) {
            if (saved[j].child == child) { dup = true; break; }
        }
        if (dup) continue;
        gpointer page = adw_view_stack_get_page(stack, child);
        if (!page) continue;
        saved[count].child = g_object_ref(child);
        saved[count].name = blood_adw_strdup_opt(adw_view_stack_page_get_name(page));
        saved[count].title = blood_adw_strdup_opt(adw_view_stack_page_get_title(page));
        saved[count].icon = blood_adw_strdup_opt(adw_view_stack_page_get_icon_name(page));
        saved[count].use_underline = adw_view_stack_page_get_use_underline(page);
        saved[count].badge_number = adw_view_stack_page_get_badge_number(page);
        saved[count].needs_attention = adw_view_stack_page_get_needs_attention(page);
        count++;
    }

    if (count >= 2u) {
        gpointer active = adw_view_stack_get_visible_child(stack);
        blood_gobj_begin_batch();
        for (size_t i = 0; i < count; i++) {
            adw_view_stack_remove(stack, saved[i].child);
        }
        for (size_t i = 0; i < count; i++) {
            gpointer new_page = NULL;
            if (saved[i].title != NULL && saved[i].title[0] != '\0') {
                new_page = adw_view_stack_add_titled_with_icon(
                    stack, saved[i].child, saved[i].name, saved[i].title, saved[i].icon
                );
            } else {
                new_page = adw_view_stack_add_named(stack, saved[i].child, saved[i].name);
            }
            if (new_page) {
                if (saved[i].use_underline) adw_view_stack_page_set_use_underline(new_page, 1);
                if (saved[i].badge_number != 0u) adw_view_stack_page_set_badge_number(new_page, saved[i].badge_number);
                if (saved[i].needs_attention) adw_view_stack_page_set_needs_attention(new_page, 1);
            }
        }
        if (active != NULL && adw_view_stack_get_page(stack, active) != NULL) {
            adw_view_stack_set_visible_child(stack, active);
        }
        blood_gobj_end_batch();
    }

    for (size_t i = 0; i < count; i++) {
        g_object_unref(saved[i].child);
        free(saved[i].name);
        free(saved[i].title);
        free(saved[i].icon);
    }
    free(saved);
}
