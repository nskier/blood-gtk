/* ASan + UBSan native harness testing the headerless C23 shims directly against live
 * GLib, GTK4, and Libadwaita under G_DEBUG=fatal-criticals,fatal-warnings. */
#include <assert.h>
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
}

static void test_live_gtk_builder_vlist_and_widgets(void) {
    if (!gtk_init_check()) {
        fprintf(stderr, "native_shim_asan: skipped live GTK checks (no display)\n");
        return;
    }
    adw_init();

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
    size_t big_sz = 32000 * 96;
    char *big_tsv = (char *)malloc(big_sz + 64);
    assert(big_tsv != NULL);
    size_t boff = 0;
    for (int i = 0; i < 32000; ++i) {
        int n = snprintf(big_tsv + boff, 128, "INFO\tRow #%05d [blood.vlist] repetitive compressed row\tsub-%d\n", i, i);
        boff += (size_t)n;
    }
    blood_gtk_vlist_set_rows(lv, (const uint8_t *)big_tsv, boff);
    free(big_tsv);
    assert(g_list_model_get_n_items(model) == 32000);
    void *m0 = g_list_model_get_item(model, 0);
    void *m0b = g_list_model_get_item(model, 0);
    void *m_last = g_list_model_get_item(model, 31999);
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
}

int main(void) {
    test_event_queue_atomic_drain();
    test_utf8_clamp_never_splits();
    test_close_request_survives_flood_and_tick_coalesces();
    test_live_gtk_builder_vlist_and_widgets();
    printf("native_shim_asan: ALL CHECKS PASSED\n");
    return 0;
}
