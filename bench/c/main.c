#define _GNU_SOURCE
#include <adwaita.h>
#include <gtk/gtk.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

// Prevent constant-folding of benchmark query strings across the 100k loop
__attribute__((noinline)) static const char *opaque_str(const char *s) {
    __asm__ volatile("" : "+r"(s) : : "memory");
    return s;
}

// ============================================================================
// Shared deterministic 100,000-row synthetic log corpus
// ============================================================================
static const uint64_t CORPUS_ROWS = 100000ULL;

static inline const char *synthetic_level(uint64_t i, size_t *out_len) {
    uint64_t m = i % 20ULL;
    if (m == 0ULL) { *out_len = 3; return "ERR"; }
    if (m == 3ULL || m == 11ULL) { *out_len = 4; return "WARN"; }
    if (m == 7ULL || m == 15ULL) { *out_len = 4; return "PERF"; }
    *out_len = 4;
    return "INFO";
}

static const char *const SUBS[6] = {
    "blood.reconciler",
    "gtk.gsk.vulkan",
    "adw.breakpoint",
    "blood.gir",
    "glib.mainctx",
    "blood.vlist",
};
static const size_t SUB_LENS[6] = { 16, 14, 14, 9, 12, 11 };

static const char *const MSGS[5] = {
    "Committed SoA slab diff with 0 heap allocations",
    "Presented Adwaita frame via GSK Vulkan pipeline",
    "Skipped memoized subtree in O(1) on unchanged rev",
    "Recycled visible GtkListItem row from flat arena",
    "Drained batched GLib event ring without re-entrancy",
};
static const size_t MSG_LENS[5] = { 47, 47, 49, 48, 51 };

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} ByteBuf;

static void buf_reserve(ByteBuf *b, size_t extra) {
    if (b->len + extra <= b->cap) return;
    size_t new_cap = b->cap ? b->cap * 2 : 262144;
    while (new_cap < b->len + extra) new_cap *= 2;
    b->data = (char *)realloc(b->data, new_cap);
    b->cap = new_cap;
}

static inline void buf_push(ByteBuf *b, const char *s, size_t n) {
    buf_reserve(b, n);
    memcpy(b->data + b->len, s, n);
    b->len += n;
}

static inline void buf_push_u64(ByteBuf *b, uint64_t v) {
    char tmp[24];
    int pos = 24;
    do {
        tmp[--pos] = (char)('0' + (v % 10ULL));
        v /= 10ULL;
    } while (v != 0ULL);
    buf_push(b, tmp + pos, (size_t)(24 - pos));
}

static uint64_t filter_corpus(const char *query, ByteBuf *out) {
    out->len = 0;
    size_t qlen = strlen(query);
    bool has_query = qlen > 0;
    uint64_t matched = 0;

    static const char sep1[] = "\t#";
    static const char sep2[] = "  [";
    static const char sep3[] = "]  ";
    static const char sep4[] = "\tframe_latency=";
    static const char sep5[] = "\xc2\xb5s  \xc2\xb7  zero-unsafe SoA row\n";

    for (uint64_t i = 0; i < CORPUS_ROWS; ++i) {
        size_t lvl_len = 0;
        const char *lvl = synthetic_level(i, &lvl_len);
        uint64_t sidx = i % 6ULL;
        const char *sub = SUBS[sidx];
        size_t sub_len = SUB_LENS[sidx];
        uint64_t midx = i % 5ULL;
        const char *msg = MSGS[midx];
        size_t msg_len = MSG_LENS[midx];

        bool q_ok = true;
        if (has_query) {
            q_ok = (memmem(sub, sub_len, query, qlen) != NULL) ||
                   (memmem(msg, msg_len, query, qlen) != NULL) ||
                   (memmem(lvl, lvl_len, query, qlen) != NULL);
        }
        if (q_ok) {
            matched++;
            uint64_t us = 12ULL + ((i * 37ULL) % 480ULL);
            buf_reserve(out, lvl_len + sub_len + msg_len + 96);
            memcpy(out->data + out->len, lvl, lvl_len); out->len += lvl_len;
            memcpy(out->data + out->len, sep1, sizeof(sep1) - 1); out->len += sizeof(sep1) - 1;
            buf_push_u64(out, i);
            memcpy(out->data + out->len, sep2, sizeof(sep2) - 1); out->len += sizeof(sep2) - 1;
            memcpy(out->data + out->len, sub, sub_len); out->len += sub_len;
            memcpy(out->data + out->len, sep3, sizeof(sep3) - 1); out->len += sizeof(sep3) - 1;
            memcpy(out->data + out->len, msg, msg_len); out->len += msg_len;
            memcpy(out->data + out->len, sep4, sizeof(sep4) - 1); out->len += sizeof(sep4) - 1;
            buf_push_u64(out, us);
            memcpy(out->data + out->len, sep5, sizeof(sep5) - 1); out->len += sizeof(sep5) - 1;
        }
    }
    return matched;
}

// ============================================================================
// Virtualized GtkListView (zero GObject-per-row flat arena + recycled items)
// ============================================================================
typedef struct {
    GtkStringList *string_list;
    uint32_t row_count;
    uint32_t *offsets;
    uint32_t *lengths;
    char *arena;
    size_t arena_len;
} VListState;

static void vlist_state_free(gpointer data) {
    VListState *st = (VListState *)data;
    if (!st) return;
    free(st->offsets);
    free(st->lengths);
    free(st->arena);
    free(st);
}

static void on_vlist_setup(GtkSignalListItemFactory *factory, GtkListItem *item, gpointer user_data) {
    (void)factory;
    (void)user_data;
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_top(row, 6);
    gtk_widget_set_margin_bottom(row, 6);
    gtk_widget_set_margin_start(row, 12);
    gtk_widget_set_margin_end(row, 12);

    GtkWidget *badge = gtk_label_new("");
    gtk_widget_set_valign(badge, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(row), badge);

    GtkWidget *text_col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_hexpand(text_col, TRUE);
    GtkWidget *title = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(title, "heading");
    GtkWidget *sub = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(sub), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(sub), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(sub, "dim-label");
    gtk_widget_add_css_class(sub, "caption");
    gtk_box_append(GTK_BOX(text_col), title);
    gtk_box_append(GTK_BOX(text_col), sub);
    gtk_box_append(GTK_BOX(row), text_col);

    g_object_set_data(G_OBJECT(row), "b_badge", badge);
    g_object_set_data(G_OBJECT(row), "b_title", title);
    g_object_set_data(G_OBJECT(row), "b_sub", sub);

    gtk_list_item_set_child(item, row);
}

static void on_vlist_bind(GtkSignalListItemFactory *factory, GtkListItem *item, gpointer user_data) {
    (void)factory;
    VListState *st = (VListState *)user_data;
    GtkWidget *row = gtk_list_item_get_child(item);
    if (!st || !row) return;
    guint pos = gtk_list_item_get_position(item);
    if (pos >= st->row_count) return;

    const char *base = st->arena + st->offsets[pos];
    uint32_t total = st->lengths[pos];
    char tmp[512];
    size_t n = total < sizeof(tmp) - 1 ? (size_t)total : sizeof(tmp) - 1;
    memcpy(tmp, base, n);
    tmp[n] = '\0';

    char *p1 = strchr(tmp, '\t');
    const char *s_badge = "";
    const char *s_title = tmp;
    const char *s_sub = "";
    if (p1 != NULL) {
        *p1 = '\0';
        s_badge = tmp;
        s_title = p1 + 1;
        char *p2 = strchr((char *)s_title, '\t');
        if (p2 != NULL) {
            *p2 = '\0';
            s_sub = p2 + 1;
        }
    }

    GtkLabel *badge = GTK_LABEL(g_object_get_data(G_OBJECT(row), "b_badge"));
    GtkLabel *title = GTK_LABEL(g_object_get_data(G_OBJECT(row), "b_title"));
    GtkLabel *sub = GTK_LABEL(g_object_get_data(G_OBJECT(row), "b_sub"));
    if (badge) gtk_label_set_text(badge, s_badge);
    if (title) gtk_label_set_text(title, s_title);
    if (sub) gtk_label_set_text(sub, s_sub);
}

static GtkWidget *vlist_new(void) {
    GtkStringList *sl = gtk_string_list_new(NULL);
    GtkSingleSelection *sel = gtk_single_selection_new(G_LIST_MODEL(sl));
    GtkListItemFactory *fac = gtk_signal_list_item_factory_new();
    VListState *st = (VListState *)calloc(1, sizeof(VListState));
    st->string_list = sl;

    g_signal_connect(fac, "setup", G_CALLBACK(on_vlist_setup), st);
    g_signal_connect(fac, "bind", G_CALLBACK(on_vlist_bind), st);

    GtkWidget *lv = gtk_list_view_new(GTK_SELECTION_MODEL(sel), fac);
    gtk_list_view_set_single_click_activate(GTK_LIST_VIEW(lv), TRUE);
    gtk_widget_set_hexpand(lv, TRUE);
    gtk_widget_set_vexpand(lv, TRUE);
    g_object_set_data_full(G_OBJECT(lv), "vlist_state", st, vlist_state_free);
    return lv;
}

static void vlist_set_rows(GtkWidget *lv, const char *bytes, size_t bytes_len) {
    VListState *st = (VListState *)g_object_get_data(G_OBJECT(lv), "vlist_state");
    if (!st) return;

    uint32_t old_count = st->row_count;
    uint32_t count = 0;
    if (bytes && bytes_len > 0) {
        count = 1;
        for (size_t i = 0; i < bytes_len; ++i) {
            if (bytes[i] == '\n') count++;
        }
        if (bytes[bytes_len - 1] == '\n') count--;
    }

    free(st->offsets);
    free(st->lengths);
    free(st->arena);
    st->offsets = NULL;
    st->lengths = NULL;
    st->arena = NULL;
    st->arena_len = 0;
    st->row_count = count;

    if (count > 0) {
        st->offsets = (uint32_t *)malloc((size_t)count * sizeof(uint32_t));
        st->lengths = (uint32_t *)malloc((size_t)count * sizeof(uint32_t));
        st->arena = (char *)malloc(bytes_len + 1);
        memcpy(st->arena, bytes, bytes_len);
        st->arena[bytes_len] = '\0';
        st->arena_len = bytes_len;

        uint32_t row = 0;
        size_t start = 0;
        for (size_t i = 0; i <= bytes_len && row < count; ++i) {
            if (i == bytes_len || bytes[i] == '\n') {
                st->offsets[row] = (uint32_t)start;
                st->lengths[row] = (uint32_t)(i - start);
                row++;
                start = i + 1;
            }
        }
    }

    const char **ptrs = (const char **)malloc(((size_t)count + 1) * sizeof(const char *));
    for (uint32_t i = 0; i < count; ++i) ptrs[i] = "";
    ptrs[count] = NULL;
    gtk_string_list_splice(st->string_list, 0, old_count, ptrs);
    free(ptrs);
}

// ============================================================================
// Frame tick wait helper
// ============================================================================
typedef struct {
    int ticks;
} TickCounter;

static gboolean on_tick(GtkWidget *w, GdkFrameClock *clock, gpointer user_data) {
    (void)w;
    (void)clock;
    TickCounter *tc = (TickCounter *)user_data;
    tc->ticks++;
    return G_SOURCE_CONTINUE;
}

static int wait_for_frames(GtkWidget *win, int target_frames) {
    TickCounter tc = { .ticks = 0 };
    guint id = gtk_widget_add_tick_callback(win, on_tick, &tc, NULL);
    gtk_window_present(GTK_WINDOW(win));

    uint64_t deadline = now_ns() + 5000000000ULL;
    while (now_ns() < deadline) {
        while (g_main_context_pending(NULL)) {
            g_main_context_iteration(NULL, FALSE);
        }
        if (gtk_widget_get_mapped(win) && gtk_widget_get_width(win) > 0 && tc.ticks >= target_frames) {
            break;
        }
        g_main_context_iteration(NULL, TRUE);
    }
    gtk_widget_remove_tick_callback(win, id);
    return tc.ticks;
}

static void drain_main_context(void) {
    while (g_main_context_pending(NULL)) {
        g_main_context_iteration(NULL, FALSE);
    }
}

// ============================================================================
// Common 50-label window builder
// ============================================================================
typedef struct {
    AdwApplication *app;
    GtkWidget *win;
    GtkWidget *labels[50];
    GtkWidget *vlist;
} BenchWin;

static BenchWin create_bench_window(bool include_vlist) {
    adw_init();
    setlocale(LC_NUMERIC, "C");
    AdwApplication *app = adw_application_new("org.bench.c23", G_APPLICATION_NON_UNIQUE);
    GError *err = NULL;
    if (!g_application_register(G_APPLICATION(app), NULL, &err)) {
        fprintf(stderr, "g_application_register failed: %s\n", err ? err->message : "unknown");
        exit(1);
    }
    g_application_hold(G_APPLICATION(app));

    GtkWidget *win = adw_application_window_new(GTK_APPLICATION(app));
    gtk_window_set_title(GTK_WINDOW(win), "Benchmark C23");
    gtk_window_set_default_size(GTK_WINDOW(win), 800, 600);
    gtk_window_set_resizable(GTK_WINDOW(win), FALSE);
    gtk_widget_set_size_request(win, 800, 600);

    GtkWidget *tv = adw_toolbar_view_new();
    GtkWidget *hb = adw_header_bar_new();
    GtkWidget *wt = adw_window_title_new("Benchmark C23", "GTK4 + Libadwaita");
    adw_header_bar_set_title_widget(ADW_HEADER_BAR(hb), wt);
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(tv), hb);

    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_hexpand(scrolled, TRUE);
    gtk_widget_set_vexpand(scrolled, !include_vlist);
    if (include_vlist) {
        gtk_widget_set_size_request(scrolled, -1, 180);
    }

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    BenchWin bw = { .app = app, .win = win, .vlist = NULL };
    char buf[32];
    for (int i = 0; i < 50; ++i) {
        snprintf(buf, sizeof(buf), "Row %d", i);
        GtkWidget *lbl = gtk_label_new(buf);
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
        gtk_box_append(GTK_BOX(vbox), lbl);
        bw.labels[i] = lbl;
    }
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), vbox);

    if (include_vlist) {
        GtkWidget *outer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_box_append(GTK_BOX(outer), scrolled);
        GtkWidget *vl_scroll = gtk_scrolled_window_new();
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(vl_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
        gtk_widget_set_hexpand(vl_scroll, TRUE);
        gtk_widget_set_vexpand(vl_scroll, TRUE);
        GtkWidget *lv = vlist_new();
        gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(vl_scroll), lv);
        gtk_box_append(GTK_BOX(outer), vl_scroll);
        adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(tv), outer);
        bw.vlist = lv;
    } else {
        adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(tv), scrolled);
    }

    adw_application_window_set_content(ADW_APPLICATION_WINDOW(win), tv);
    return bw;
}

static void destroy_bench_window(BenchWin *bw) {
    gtk_window_close(GTK_WINDOW(bw->win));
    drain_main_context();
    g_application_release(G_APPLICATION(bw->app));
    g_object_unref(bw->app);
}

int main(int argc, char **argv) {
    uint64_t t_entry = now_ns();
    const char *mode = "startup";
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
            mode = argv[++i];
        }
    }

    if (strcmp(mode, "startup") == 0) {
        BenchWin bw = create_bench_window(false);
        int frames = wait_for_frames(bw.win, 1);
        uint64_t elapsed_ns = now_ns() - t_entry;
        int w = gtk_widget_get_width(bw.win);
        int h = gtk_widget_get_height(bw.win);
        printf("BENCH_JSON:{\"impl\":\"c23\",\"mode\":\"startup\",\"elapsed_ms\":%.3f,\"width\":%d,\"height\":%d,\"frames\":%d}\n",
               (double)elapsed_ns / 1e6, w, h, frames);
        fflush(stdout);
        destroy_bench_window(&bw);
        return 0;
    }

    if (strcmp(mode, "rss-hold") == 0 || strcmp(mode, "rss-base") == 0) {
        bool is_hold = strcmp(mode, "rss-hold") == 0;
        BenchWin bw = create_bench_window(is_hold);
        uint64_t matched = 0;
        if (is_hold) {
            ByteBuf buf = {0};
            matched = filter_corpus(opaque_str(""), &buf);
            vlist_set_rows(bw.vlist, buf.data, buf.len);
            free(buf.data);
        }

        int frames = wait_for_frames(bw.win, 5);
        pid_t pid = getpid();
        printf("PID:%d READY\n", (int)pid);
        fflush(stdout);

        uint64_t hold_end = now_ns() + 1500000000ULL;
        while (now_ns() < hold_end) {
            drain_main_context();
            usleep(20000);
        }
        printf("BENCH_JSON:{\"impl\":\"c23\",\"mode\":\"%s\",\"pid\":%d,\"rows\":%llu,\"frames\":%d}\n",
               mode, (int)pid, (unsigned long long)matched, frames);
        fflush(stdout);
        destroy_bench_window(&bw);
        return 0;
    }

    if (strcmp(mode, "update-single") == 0) {
        BenchWin bw = create_bench_window(false);
        wait_for_frames(bw.win, 1);

        char tmp[64];
        for (int it = 0; it < 50; ++it) {
            snprintf(tmp, sizeof(tmp), "Warm %d", it);
            gtk_label_set_text(GTK_LABEL(bw.labels[25]), tmp);
        }
        uint64_t t0 = now_ns();
        for (int it = 0; it < 1000; ++it) {
            snprintf(tmp, sizeof(tmp), "Tick %d", it);
            gtk_label_set_text(GTK_LABEL(bw.labels[25]), tmp);
        }
        uint64_t dt_ns = now_ns() - t0;
        const char *final_txt = gtk_label_get_text(GTK_LABEL(bw.labels[25]));
        if (strcmp(final_txt, "Tick 999") != 0) {
            fprintf(stderr, "Verification failed: got '%s'\n", final_txt);
            return 2;
        }
        printf("BENCH_JSON:{\"impl\":\"c23\",\"mode\":\"update-single\",\"iters\":1000,\"total_ms\":%.4f,\"mean_us\":%.4f,\"final_text\":\"%s\"}\n",
               (double)dt_ns / 1e6, (double)dt_ns / 1e6, final_txt);
        fflush(stdout);
        destroy_bench_window(&bw);
        return 0;
    }

    if (strcmp(mode, "update-batch50") == 0) {
        BenchWin bw = create_bench_window(false);
        wait_for_frames(bw.win, 1);

        char tmp[64];
        for (int it = 0; it < 50; ++it) {
            for (int j = 0; j < 50; ++j) {
                snprintf(tmp, sizeof(tmp), "Warm %d iter %d", j, it);
                gtk_label_set_text(GTK_LABEL(bw.labels[j]), tmp);
            }
        }
        uint64_t t0 = now_ns();
        for (int it = 0; it < 1000; ++it) {
            for (int j = 0; j < 50; ++j) {
                snprintf(tmp, sizeof(tmp), "Row %d iter %d", j, it);
                gtk_label_set_text(GTK_LABEL(bw.labels[j]), tmp);
            }
        }
        uint64_t dt_ns = now_ns() - t0;
        const char *final_txt = gtk_label_get_text(GTK_LABEL(bw.labels[49]));
        if (strcmp(final_txt, "Row 49 iter 999") != 0) {
            fprintf(stderr, "Verification failed: got '%s'\n", final_txt);
            return 2;
        }
        printf("BENCH_JSON:{\"impl\":\"c23\",\"mode\":\"update-batch50\",\"iters\":1000,\"total_ms\":%.4f,\"mean_us\":%.4f,\"final_text\":\"%s\"}\n",
               (double)dt_ns / 1e6, (double)dt_ns / 1e6, final_txt);
        fflush(stdout);
        destroy_bench_window(&bw);
        return 0;
    }

    if (strcmp(mode, "vlist-100k") == 0) {
        BenchWin bw = create_bench_window(true);
        wait_for_frames(bw.win, 1);

        ByteBuf buf = {0};
        const char *q_err = opaque_str("ERR");
        const char *q_vulk = opaque_str("vulkan");

        // Warmup compute
        uint64_t m_err = filter_corpus(q_err, &buf);
        size_t len_err = buf.len;
        uint64_t m_vulk = filter_corpus(q_vulk, &buf);
        size_t len_vulk = buf.len;
        if (m_err != 5000ULL || m_vulk != 16667ULL) {
            fprintf(stderr, "Count mismatch: err=%llu vulk=%llu\n",
                    (unsigned long long)m_err, (unsigned long long)m_vulk);
            return 3;
        }

        // Timed pure compute (5 runs each)
        uint64_t err_compute_ns = 0;
        uint64_t vulk_compute_ns = 0;
        for (int r = 0; r < 5; ++r) {
            uint64_t t0 = now_ns();
            m_err = filter_corpus(opaque_str("ERR"), &buf);
            err_compute_ns += now_ns() - t0;
            if (m_err != 5000ULL) return 3;

            t0 = now_ns();
            m_vulk = filter_corpus(opaque_str("vulkan"), &buf);
            vulk_compute_ns += now_ns() - t0;
            if (m_vulk != 16667ULL) return 3;
        }

        // Warmup full filter + GtkListView refresh
        filter_corpus(opaque_str("ERR"), &buf);
        vlist_set_rows(bw.vlist, buf.data, buf.len);
        drain_main_context();
        filter_corpus(opaque_str("vulkan"), &buf);
        vlist_set_rows(bw.vlist, buf.data, buf.len);
        drain_main_context();

        // Timed full filter + GtkListView refresh (5 runs each)
        uint64_t err_full_ns = 0;
        uint64_t vulk_full_ns = 0;
        for (int r = 0; r < 5; ++r) {
            uint64_t t0 = now_ns();
            m_err = filter_corpus(opaque_str("ERR"), &buf);
            vlist_set_rows(bw.vlist, buf.data, buf.len);
            drain_main_context();
            err_full_ns += now_ns() - t0;
            if (m_err != 5000ULL) return 3;

            t0 = now_ns();
            m_vulk = filter_corpus(opaque_str("vulkan"), &buf);
            vlist_set_rows(bw.vlist, buf.data, buf.len);
            drain_main_context();
            vulk_full_ns += now_ns() - t0;
            if (m_vulk != 16667ULL) return 3;
        }

        free(buf.data);
        printf("BENCH_JSON:{\"impl\":\"c23\",\"mode\":\"vlist-100k\",\"matched_err\":%llu,\"matched_vulkan\":%llu,\"bytes_err\":%zu,\"bytes_vulkan\":%zu,\"compute_err_ms\":%.4f,\"compute_vulkan_ms\":%.4f,\"full_err_ms\":%.4f,\"full_vulkan_ms\":%.4f}\n",
               (unsigned long long)m_err, (unsigned long long)m_vulk,
               len_err, len_vulk,
               (double)err_compute_ns / 5e6, (double)vulk_compute_ns / 5e6,
               (double)err_full_ns / 5e6, (double)vulk_full_ns / 5e6);
        fflush(stdout);
        destroy_bench_window(&bw);
        return 0;
    }

    fprintf(stderr, "Unknown mode: %s\n", mode);
    return 1;
}
