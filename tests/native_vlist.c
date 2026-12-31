// Headless checks of real GListModel indices, payloads and decode cache contents.
// Include the shim to exercise private storage without constructing a GTK window.
#include <assert.h>
#include <stdio.h>
#include "../pkg/gtk/shim/blood_gtk_vlist.c"

extern gpointer g_list_model_get_item(gpointer model, guint position);
extern guint g_list_model_get_n_items(gpointer model);

static void check_rows(gpointer view, BloodVListState *st, const uint8_t *input, size_t len) {
    blood_gtk_vlist_set_rows((uintptr_t)view, input, len);
    if (len > BLOOD_VLIST_COMPRESS_THRESHOLD) assert(st->compressed);
    uint32_t rows = 0;
    for (size_t pos = 0; pos < len; rows++) {
        const uint8_t *nl = memchr(input + pos, '\n', len - pos);
        size_t end = nl ? (size_t)(nl - input) : len;
        const char *row;
        uint32_t n;
        if (st->compressed) {
            row = blood_vlist_get_compressed_row(st, rows, &n);
        } else {
            row = st->arena + st->offsets[rows];
            n = st->offsets[rows + 1] - st->offsets[rows] - 1;
        }
        assert(row && n == end - pos && memcmp(row, input + pos, n) == 0);
        pos = end + 1;
    }
    if (st->compressed) {
        uint32_t ignored = 0;
        assert(!blood_vlist_get_compressed_row(st, rows, &ignored));
    }
    assert(g_list_model_get_n_items(st->model) == rows);
    assert(!g_list_model_get_item(st->model, rows));
}

static void check_identity(gpointer view, BloodVListState *st, uint8_t *buf) {
    enum { COUNT = 8192 };
    gpointer items[COUNT];
    memset(buf, '\n', COUNT);
    check_rows(view, st, buf, COUNT);
    for (unsigned i = 0; i < COUNT; i++) {
        items[i] = g_list_model_get_item(st->model, i);
        assert(items[i]);
    }
    // Exercise collision chains and resizing in a different order than insertion.
    for (unsigned i = 0; i < COUNT; i++) {
        unsigned index = i * 769u % COUNT;
        gpointer again = g_list_model_get_item(st->model, index);
        assert(again == items[index]);
        g_object_unref(again);
        if (index % 2) g_object_unref(items[index]);
    }
    check_rows(view, st, buf, 3);
    check_rows(view, st, buf, COUNT);
    for (unsigned i = 0; i < COUNT; i += 2) {
        gpointer current = g_list_model_get_item(st->model, i);
        assert(current && (current == items[i]) == (i < 3));
        g_object_unref(items[i]);
        gpointer again = g_list_model_get_item(st->model, i);
        assert(again == current);
        g_object_unref(again);
        g_object_unref(current);
    }
}

int main(void) {
    BloodVListState *st = calloc(1, sizeof(*st));
    assert(st);
    st->model = g_object_new(blood_vlist_model_get_type(), NULL);
    gpointer view = g_object_new(80UL, NULL);
    s_vlist_state_quark = g_quark_from_static_string("blood_vlist_state");
    g_object_set_qdata_full(view, s_vlist_state_quark, st, vlist_state_free);

    size_t threshold = BLOOD_VLIST_COMPRESS_THRESHOLD;
    uint8_t *buf = malloc(threshold + 4096);
    assert(buf);
    check_identity(view, st, buf);
    for (size_t n = 0; n <= 130; n++) {
        memset(buf, 'v', n);
        for (size_t p = n % 17; p < n; p += 17) buf[p] = '\n';
        check_rows(view, st, buf, n);
    }

    // One long row spans many LZ4 windows. Decode an overlapping match, both
    // with an unterminated tail and with the newline exactly on the threshold.
    memset(buf, 'x', threshold + 4096);
    buf[threshold - 1] = '\n';
    check_rows(view, st, buf, threshold);
    assert(!st->compressed);
    check_rows(view, st, buf, threshold + 1);
    assert(st->compressed && st->blocks[0].compressed);
    memset(buf, '\n', threshold + 1);
    check_rows(view, st, buf, threshold + 1);
    assert(st->block_count > BLOOD_VLIST_CACHE_SLOTS);

    // Non-repeating printable data forces raw storage. Include long rows,
    // boundaries between compressed and raw blocks, and a final partial row.
    uint32_t seed = 43;
    for (size_t i = 0; i < threshold + 4096; i++) {
        seed = seed * 1664525u + 1013904223u;
        buf[i] = i % 127 == 126 ? '\n' : (uint8_t)(32 + (seed >> 26));
    }
    memset(buf, 'w', 90000);
    check_rows(view, st, buf, threshold + 4095);
    assert(st->blocks[0].compressed && !st->blocks[1].compressed);
    for (unsigned i = 0; i < 50; i++) {
        uint32_t n;
        const char *first = blood_vlist_get_compressed_row(st, 0, &n);
        assert(first && n > 90000 && !memcmp(first, buf, n));
        const char *distant = blood_vlist_get_compressed_row(st, 2048 + i * 256, &n);
        assert(distant && n == 126);
    }
    check_rows(view, st, NULL, 0);
    assert(!st->compressed && !st->cache && !st->comp_buf && !st->blocks);
    check_rows(view, st, (const uint8_t *)"\nabc\n\n✓", 9);
    gpointer survivor = g_list_model_get_item(st->model, 1);
    assert(survivor);
    free(buf);
    g_object_unref(view);
    g_object_unref(survivor);
    puts("native_vlist: OK");
}
