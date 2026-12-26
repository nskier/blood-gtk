// Headerless C23 shim for high-speed zero-GObject virtualized GtkListView (BloodVListModel).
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

extern int32_t blood_gobj_is_suppressed(void);
extern void blood_gobj_push_event(
    uint32_t kind,
    uint32_t slot,
    int64_t a,
    int64_t b,
    const char *text_ptr,
    size_t text_len
);

typedef int gboolean;
typedef int gint;
typedef unsigned int guint;
typedef uint32_t GQuark;
typedef void *gpointer;
typedef void (*GCallback)(void);
typedef void (*GClosureNotify)(gpointer data, void *closure);
typedef void (*GDestroyNotify)(gpointer data);

extern gpointer g_object_ref_sink(gpointer obj);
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

extern void gtk_widget_set_visible(gpointer w, gboolean vis);
extern void gtk_widget_add_css_class(gpointer w, const char *cls);
extern void gtk_widget_set_margin_top(gpointer w, gint margin);
extern void gtk_widget_set_margin_bottom(gpointer w, gint margin);
extern void gtk_widget_set_margin_start(gpointer w, gint margin);
extern void gtk_widget_set_margin_end(gpointer w, gint margin);
extern void gtk_widget_set_hexpand(gpointer w, gboolean expand);
extern void gtk_widget_set_valign(gpointer w, gint align);
extern gpointer gtk_box_new(gint orientation, gint spacing);
extern void gtk_box_append(gpointer box, gpointer child);
extern gpointer gtk_label_new(const char *str);
extern void gtk_label_set_text(gpointer lbl, const char *str);
extern const char *gtk_label_get_text(gpointer lbl);
extern void gtk_label_set_xalign(gpointer lbl, float xalign);
extern void gtk_label_set_ellipsize(gpointer lbl, gint mode);
extern gpointer gtk_single_selection_new(gpointer model);
extern gpointer gtk_signal_list_item_factory_new(void);
extern gpointer gtk_list_view_new(gpointer model, gpointer factory);
extern void gtk_list_view_set_single_click_activate(gpointer lv, gboolean single);
extern void gtk_list_item_set_child(gpointer item, gpointer child);
extern gpointer gtk_list_item_get_child(gpointer item);
extern guint gtk_list_item_get_position(gpointer item);

// ---- High-Speed Zero-GObject Virtualized GtkListView (custom GListModel + flat/LZ4 arena) ----
// Implements GListModel directly (GType registered once) with O(1) g_list_model_items_changed,
// fused AVX2 copy+newline indexing for <=2.5 MB inputs, transparent 256-row LZ4 block compression
// with a 4-slot lazy LRU decode cache for >2.5 MB inputs, and per-bound-row widget/text caching.
#define BLOOD_VLIST_COMPRESS_THRESHOLD (2560u * 1024u)
#define BLOOD_VLIST_BLOCK_SHIFT        8u
#define BLOOD_VLIST_BLOCK_ROWS         (1u << BLOOD_VLIST_BLOCK_SHIFT)
#define BLOOD_VLIST_BLOCK_MASK         (BLOOD_VLIST_BLOCK_ROWS - 1u)
#define BLOOD_VLIST_CACHE_SLOTS        4u
#define BLOOD_VLIST_LZ4_HASH_LOG       9u
#define BLOOD_VLIST_LZ4_HASH_WAYS      8u
#define BLOOD_VLIST_LZ4_HASH_BUCKETS   (1u << BLOOD_VLIST_LZ4_HASH_LOG)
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

typedef void (*BloodGWeakNotify)(gpointer data, gpointer where_the_object_was);
typedef void (*BloodGObjectFinalizeFunc)(gpointer object);

enum {
    BLOOD_VLIST_LIVE_EMPTY = 0xFFFFFFFFu,
    BLOOD_VLIST_LIVE_TOMB  = 0xFFFFFFFEu
};

typedef struct {
    uint32_t pos;
    gpointer obj;
} BloodVListLiveEntry;

typedef struct {
    uint8_t parent_instance[24]; // sizeof(GObject) == 24 on LP64
    uint32_t row_count;
    uint32_t live_count;
    uint32_t live_used;
    uint32_t live_cap;
    BloodVListLiveEntry *live_table;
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
extern gpointer g_object_ref(gpointer obj);
extern void g_object_unref(gpointer obj);
extern void g_object_weak_ref(gpointer obj, BloodGWeakNotify notify, gpointer data);
extern void g_object_weak_unref(gpointer obj, BloodGWeakNotify notify, gpointer data);

static BloodGObjectFinalizeFunc s_vlist_parent_finalize = NULL;

static inline uint32_t blood_vlist_pos_hash(uint32_t pos) {
    uint32_t h = pos * 2654435761u;
    return h ^ (h >> 16);
}

static void on_vlist_item_disposed(gpointer data, gpointer where_the_object_was) {
    BloodVListModel *self = (BloodVListModel *)data;
    if (!self || !self->live_table || self->live_cap == 0u) return;
    for (uint32_t i = 0; i < self->live_cap; ++i) {
        if (self->live_table[i].obj == where_the_object_was) {
            self->live_table[i].pos = BLOOD_VLIST_LIVE_TOMB;
            self->live_table[i].obj = NULL;
            if (self->live_count > 0u) self->live_count -= 1u;
            return;
        }
    }
}

__attribute__((noinline)) BLOOD_COLD
static bool blood_vlist_live_rehash(BloodVListModel *self, uint32_t new_cap) {
    BloodVListLiveEntry *nt = (BloodVListLiveEntry *)malloc((size_t)new_cap * sizeof(BloodVListLiveEntry));
    if (!nt) return false;
    for (uint32_t i = 0; i < new_cap; ++i) {
        nt[i].pos = BLOOD_VLIST_LIVE_EMPTY;
        nt[i].obj = NULL;
    }
    uint32_t mask = new_cap - 1u;
    uint32_t used = 0;
    for (uint32_t i = 0; i < self->live_cap; ++i) {
        BloodVListLiveEntry e = self->live_table[i];
        if (e.obj != NULL && e.pos < BLOOD_VLIST_LIVE_TOMB) {
            uint32_t idx = blood_vlist_pos_hash(e.pos) & mask;
            while (nt[idx].pos != BLOOD_VLIST_LIVE_EMPTY) {
                idx = (idx + 1u) & mask;
            }
            nt[idx] = e;
            used++;
        }
    }
    free(self->live_table);
    self->live_table = nt;
    self->live_cap = new_cap;
    self->live_count = used;
    self->live_used = used;
    return true;
}

static void blood_vlist_model_drop_tail_items(BloodVListModel *self, uint32_t new_count) {
    if (!self || !self->live_table || self->live_count == 0u) return;
    for (uint32_t i = 0; i < self->live_cap; ++i) {
        BloodVListLiveEntry *e = &self->live_table[i];
        if (e->obj != NULL && e->pos >= new_count && e->pos < BLOOD_VLIST_LIVE_TOMB) {
            gpointer obj = e->obj;
            e->pos = BLOOD_VLIST_LIVE_TOMB;
            e->obj = NULL;
            if (self->live_count > 0u) self->live_count -= 1u;
            g_object_weak_unref(obj, on_vlist_item_disposed, self);
        }
    }
}

BLOOD_COLD
static void blood_vlist_model_finalize(gpointer object) {
    BloodVListModel *self = (BloodVListModel *)object;
    if (self && self->live_table) {
        for (uint32_t i = 0; i < self->live_cap; ++i) {
            if (self->live_table[i].obj != NULL) {
                g_object_weak_unref(self->live_table[i].obj, on_vlist_item_disposed, self);
                self->live_table[i].obj = NULL;
            }
        }
        free(self->live_table);
        self->live_table = NULL;
        self->live_cap = 0;
        self->live_count = 0;
        self->live_used = 0;
    }
    if (s_vlist_parent_finalize != NULL) {
        s_vlist_parent_finalize(object);
    }
}

BLOOD_COLD
static void blood_vlist_model_class_init(gpointer g_class, gpointer class_data) {
    (void)class_data;
    // Verified LP64 ABI: offsetof(GObjectClass, finalize) == 48
    BloodGObjectFinalizeFunc *slot = (BloodGObjectFinalizeFunc *)((uint8_t *)g_class + 48u);
    s_vlist_parent_finalize = *slot;
    *slot = blood_vlist_model_finalize;
}

static BloodGType blood_vlist_model_get_item_type(gpointer list) {
    (void)list;
    return (BloodGType)80UL; // G_TYPE_OBJECT
}

static guint blood_vlist_model_get_n_items(gpointer list) {
    BloodVListModel *self = (BloodVListModel *)list;
    return self ? (guint)self->row_count : 0u;
}

// Preserves GListModel object-identity contract: repeated get_item(pos) calls return
// a ref to the exact same live GObject while outstanding references exist.
static gpointer blood_vlist_model_get_item(gpointer list, guint position) {
    BloodVListModel *self = (BloodVListModel *)list;
    if (!self || position >= self->row_count) return NULL;
    uint32_t pos = (uint32_t)position;

    if (self->live_cap > 0u && self->live_table != NULL) {
        uint32_t mask = self->live_cap - 1u;
        uint32_t idx = blood_vlist_pos_hash(pos) & mask;
        for (uint32_t probe = 0; probe < self->live_cap; ++probe) {
            BloodVListLiveEntry *e = &self->live_table[idx];
            if (e->pos == BLOOD_VLIST_LIVE_EMPTY) break;
            if (e->pos == pos && e->obj != NULL) {
                return g_object_ref(e->obj);
            }
            idx = (idx + 1u) & mask;
        }
    }

    gpointer obj = g_object_new((BloodGType)80UL, NULL);
    if (!obj) return NULL;

    if (self->live_cap == 0u) {
        if (!blood_vlist_live_rehash(self, 64u)) return obj;
    } else if ((self->live_used + 1u) * 4u >= self->live_cap * 3u) {
        uint32_t next_cap = (self->live_count * 2u >= self->live_cap) ? (self->live_cap * 2u) : self->live_cap;
        if (!blood_vlist_live_rehash(self, next_cap)) return obj;
    }

    uint32_t mask = self->live_cap - 1u;
    uint32_t idx = blood_vlist_pos_hash(pos) & mask;
    uint32_t first_tomb = BLOOD_VLIST_LIVE_EMPTY;
    for (uint32_t probe = 0; probe < self->live_cap; ++probe) {
        BloodVListLiveEntry *e = &self->live_table[idx];
        if (e->pos == BLOOD_VLIST_LIVE_EMPTY) {
            uint32_t dst = (first_tomb != BLOOD_VLIST_LIVE_EMPTY) ? first_tomb : idx;
            if (dst == idx) self->live_used += 1u;
            self->live_table[dst].pos = pos;
            self->live_table[dst].obj = obj;
            self->live_count += 1u;
            g_object_weak_ref(obj, on_vlist_item_disposed, self);
            return obj;
        }
        if (e->pos == BLOOD_VLIST_LIVE_TOMB && first_tomb == BLOOD_VLIST_LIVE_EMPTY) {
            first_tomb = idx;
        }
        idx = (idx + 1u) & mask;
    }
    if (first_tomb != BLOOD_VLIST_LIVE_EMPTY) {
        self->live_table[first_tomb].pos = pos;
        self->live_table[first_tomb].obj = obj;
        self->live_count += 1u;
        g_object_weak_ref(obj, on_vlist_item_disposed, self);
    }
    return obj;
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
            blood_vlist_model_class_init,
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
    uint32_t comp_off;    // byte offset in BloodVListState.comp_buf
    uint32_t comp_len;    // stored byte length (LZ4 compressed or raw)
    uint32_t raw_len;     // uncompressed byte length of this block
    uint16_t row_count;   // rows in this block (1..BLOOD_VLIST_BLOCK_ROWS)
    uint8_t compressed;   // 1 = LZ4 block compressed, 0 = raw payload
    uint8_t pad;
} BloodVListBlock;

_Static_assert(sizeof(BloodVListBlock) == 16, "BloodVListBlock must be 16 bytes");

typedef struct {
    uint64_t lru_tick;
    char *data;           // lazily allocated decompressed UTF-8 bytes (+1 NUL)
    size_t cap;
    uint32_t blk_idx;     // UINT32_MAX = invalid/empty
    uint32_t raw_len;
    uint16_t row_count;
    uint32_t offsets[BLOOD_VLIST_BLOCK_ROWS + 1u]; // local row i spans [offsets[i], offsets[i+1] - 1)
} BloodVListCacheSlot;

typedef struct {
    BloodVListModel *model;
    gpointer selection;
    uint64_t generation;
    uint64_t cache_tick;
    uint32_t row_count;
    uint32_t row_cap;   // capacity in uint32_t elements of offsets (needs row_count + 1)
    uint32_t *offsets;  // uncompressed mode: row i spans [offsets[i], offsets[i + 1] - 1)
    char *arena;        // uncompressed mode: flat UTF-8 bytes
    size_t arena_len;
    size_t arena_cap;
    uint8_t *comp_buf;  // compressed mode: packed LZ4/raw block payloads
    size_t comp_len;
    size_t comp_cap;
    BloodVListBlock *blocks;
    uint32_t block_count;
    uint32_t block_cap;
    BloodVListCacheSlot *cache; // 4-slot LRU, lazily allocated in compressed mode
    BloodVListBound *bound_items;
    uint32_t bound_count;
    uint32_t bound_cap;
    uint32_t slot;
    uint8_t compressed;
} BloodVListState;

static GQuark s_vlist_state_quark = 0;
static GQuark s_vlist_row_quark = 0;

BLOOD_COLD
static void blood_vlist_free_compressed(BloodVListState *st) {
    free(st->comp_buf);
    st->comp_buf = NULL;
    st->comp_len = 0;
    st->comp_cap = 0;
    free(st->blocks);
    st->blocks = NULL;
    st->block_count = 0;
    st->block_cap = 0;
    if (st->cache) {
        for (uint32_t i = 0; i < BLOOD_VLIST_CACHE_SLOTS; ++i) {
            free(st->cache[i].data);
        }
        free(st->cache);
        st->cache = NULL;
    }
    st->cache_tick = 0;
    st->compressed = 0;
}

BLOOD_COLD
static void vlist_state_free(gpointer data) {
    BloodVListState *st = (BloodVListState *)data;
    if (!st) return;
    blood_vlist_free_compressed(st);
    if (st->model) {
        g_object_unref((gpointer)st->model);
        st->model = NULL;
    }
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
    gpointer lbl, const char *src, size_t len, uint64_t *cached_fp, char *tmp_buf, size_t tmp_cap
) {
    uint64_t fp = blood_str_fp(src, len);
    if (fp == *cached_fp) {
        if (len == 0) return;
        const char *cur = gtk_label_get_text(lbl);
        // Safe NUL-bounded compare: never reads past NUL of `cur` if `strlen(cur) < len`.
        if (cur != NULL && strncmp(cur, src, len) == 0 && cur[len] == '\0') {
            return;
        }
    }
    *cached_fp = fp;
    if (len == 0) {
        gtk_label_set_text(lbl, "");
        return;
    }
    if (__builtin_expect(len < tmp_cap, 1)) {
        memcpy(tmp_buf, src, len);
        tmp_buf[len] = '\0';
        gtk_label_set_text(lbl, tmp_buf);
    } else {
        char *heap = (char *)malloc(len + 1u);
        if (heap != NULL) {
            memcpy(heap, src, len);
            heap[len] = '\0';
            gtk_label_set_text(lbl, heap);
            free(heap);
        }
    }
}

// ---- Self-contained standard LZ4 block codec + 4-slot lazy LRU block cache ----

static inline uint32_t blood_lz4_hash4(uint32_t v) {
    return (v * 2654435761u) >> (32u - BLOOD_VLIST_LZ4_HASH_LOG);
}

static inline size_t blood_lz4_match_len(const uint8_t *p1, const uint8_t *p2, const uint8_t *limit) {
    const uint8_t *start = p1;
    while (p1 + 8u <= limit) {
        uint64_t a, b;
        memcpy(&a, p1, 8);
        memcpy(&b, p2, 8);
        uint64_t diff = a ^ b;
        if (diff != 0ULL) {
#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
            return (size_t)(p1 - start) + ((size_t)__builtin_ctzll(diff) >> 3);
#else
            break;
#endif
        }
        p1 += 8u;
        p2 += 8u;
    }
    while (p1 < limit && *p1 == *p2) {
        p1++;
        p2++;
    }
    return (size_t)(p1 - start);
}

static inline void blood_lz4_ht_push(uint32_t *bucket, uint32_t val) {
    memmove(bucket + 1u, bucket, (BLOOD_VLIST_LZ4_HASH_WAYS - 1u) * sizeof(uint32_t));
    bucket[0] = val;
}

__attribute__((noinline)) BLOOD_COLD
static uint8_t *blood_lz4_write_ext(uint8_t *op, uint8_t *oend, size_t len) {
    if (len < 15u) return op;
    size_t rem = len - 15u;
    while (rem >= 255u) {
        if (op >= oend) return NULL;
        *op++ = 255u;
        rem -= 255u;
    }
    if (op >= oend) return NULL;
    *op++ = (uint8_t)rem;
    return op;
}

// Standard LZ4 block compressor with a compact 8-way associative hash table (16 KB stack).
// Uses monotonic base_off in ht[] (zeroed once per set_rows call) to avoid per-block memset
// while safely supporting arbitrary block sizes (> 64 KB).
// Returns compressed byte length (> 0) if <= max_dst_len, or 0 if incompressible / too small.
__attribute__((noinline)) BLOOD_COLD
static size_t blood_lz4_compress_block(
    const uint8_t *src,
    size_t src_len,
    uint8_t *dst,
    size_t max_dst_len,
    uint32_t *ht,
    uint32_t base_off
) {
    if (src_len < 16u || max_dst_len < 12u) return 0u;

    const size_t mflimit = src_len - 12u;
    const size_t matchlimit = src_len - 5u;
    uint8_t *op = dst;
    uint8_t *const oend = dst + max_dst_len;

    size_t pos = 0u;
    size_t anchor = 0u;

    for (;;) {
        size_t best_ref = 0u;
        size_t best_ext = 0u;
        bool found = false;
        size_t forward_pos = pos;
        size_t step = 1u;
        size_t search_nb = 64u;

        for (;;) {
            pos = forward_pos;
            if (pos > mflimit) goto emit_last_literals;
            forward_pos = pos + step;
            step = search_nb++ >> 6;

            uint32_t v;
            memcpy(&v, src + pos, 4);
            uint32_t *bucket = ht + (blood_lz4_hash4(v) * BLOOD_VLIST_LZ4_HASH_WAYS);
            uint32_t abs_pos = base_off + (uint32_t)pos;

            for (uint32_t w = 0; w < BLOOD_VLIST_LZ4_HASH_WAYS; ++w) {
                uint32_t prev = bucket[w];
                if (prev < base_off || prev >= abs_pos) break;
                if ((abs_pos - prev) > 65535u) break;
                size_t cand_ref = (size_t)(prev - base_off);
                uint32_t rv;
                memcpy(&rv, src + cand_ref, 4);
                if (rv == v) {
                    size_t ext = blood_lz4_match_len(
                        src + pos + 4u, src + cand_ref + 4u, src + matchlimit
                    );
                    if (!found || ext > best_ext) {
                        found = true;
                        best_ref = cand_ref;
                        best_ext = ext;
                        if (ext >= 80u) break;
                    }
                }
            }
            blood_lz4_ht_push(bucket, abs_pos);
            if (found) break;
        }

        // Back-extend the chosen match as far as possible into pending literals.
        while (pos > anchor && best_ref > 0u && src[pos - 1u] == src[best_ref - 1u]) {
            pos--;
            best_ref--;
            best_ext++;
        }

        size_t lit_len = pos - anchor;
        if (op >= oend) return 0u;
        *op++ = (uint8_t)(((lit_len >= 15u ? 15u : lit_len) << 4)
                         | (best_ext >= 15u ? 15u : best_ext));
        op = blood_lz4_write_ext(op, oend, lit_len);
        if (!op || lit_len > (size_t)(oend - op) || (size_t)(oend - op) - lit_len < 2u) {
            return 0u;
        }
        if (lit_len > 0u) {
            memcpy(op, src + anchor, lit_len);
            op += lit_len;
        }

        uint16_t offset = (uint16_t)(pos - best_ref);
        *op++ = (uint8_t)(offset & 0xFFu);
        *op++ = (uint8_t)(offset >> 8);
        op = blood_lz4_write_ext(op, oend, best_ext);
        if (!op) return 0u;

        pos += 4u + best_ext;
        anchor = pos;
        if (pos > mflimit) goto emit_last_literals;

        uint32_t v2;
        memcpy(&v2, src + pos - 2u, 4);
        blood_lz4_ht_push(
            ht + (blood_lz4_hash4(v2) * BLOOD_VLIST_LZ4_HASH_WAYS),
            base_off + (uint32_t)(pos - 2u)
        );
    }

emit_last_literals:;
    size_t last_lit = src_len - anchor;
    if (op >= oend) return 0u;
    *op++ = (uint8_t)((last_lit >= 15u ? 15u : last_lit) << 4);
    op = blood_lz4_write_ext(op, oend, last_lit);
    if (!op || last_lit > (size_t)(oend - op)) return 0u;
    if (last_lit > 0u) {
        memcpy(op, src + anchor, last_lit);
        op += last_lit;
    }
    return (size_t)(op - dst);
}

// Standard LZ4 block decompressor. Bounds-checked with zero overlap UB.
BLOOD_COLD
static size_t blood_lz4_decompress_block(
    const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_len
) {
    const uint8_t *ip = src;
    const uint8_t *const iend = src + src_len;
    uint8_t *op = dst;
    uint8_t *const oend = dst + dst_len;

    while (ip < iend) {
        uint8_t token = *ip++;
        size_t lit_len = (size_t)(token >> 4);
        if (lit_len == 15u) {
            uint8_t s;
            do {
                if (__builtin_expect(ip >= iend, 0)) return 0u;
                s = *ip++;
                lit_len += s;
            } while (s == 255u);
        }

        if (__builtin_expect(lit_len > (size_t)(iend - ip) || lit_len > (size_t)(oend - op), 0)) {
            return 0u;
        }
        if (lit_len > 0u) {
            memcpy(op, ip, lit_len);
            ip += lit_len;
            op += lit_len;
        }

        if (ip >= iend) break;
        if (__builtin_expect((size_t)(iend - ip) < 2u, 0)) return 0u;

        size_t offset = (size_t)ip[0] | ((size_t)ip[1] << 8);
        ip += 2u;
        if (__builtin_expect(offset == 0u || offset > (size_t)(op - dst), 0)) return 0u;

        size_t match_len = (size_t)(token & 0x0Fu) + 4u;
        if ((token & 0x0Fu) == 15u) {
            uint8_t s;
            do {
                if (__builtin_expect(ip >= iend, 0)) return 0u;
                s = *ip++;
                match_len += s;
            } while (s == 255u);
        }
        if (__builtin_expect(match_len > (size_t)(oend - op), 0)) return 0u;

        const uint8_t *match = op - offset;
        if (offset >= match_len) {
            memcpy(op, match, match_len);
            op += match_len;
        } else {
            while (match_len > 0u) {
                *op++ = *match++;
                match_len--;
            }
        }
    }
    return (op == oend) ? dst_len : 0u;
}

__attribute__((noinline)) BLOOD_COLD
static BloodVListCacheSlot *blood_vlist_load_block_slow(BloodVListState *st, uint32_t blk_idx) {
    if (__builtin_expect(!st->cache, 0)) {
        st->cache = (BloodVListCacheSlot *)calloc(BLOOD_VLIST_CACHE_SLOTS, sizeof(BloodVListCacheSlot));
        if (!st->cache) return NULL;
        for (uint32_t i = 0; i < BLOOD_VLIST_CACHE_SLOTS; ++i) {
            st->cache[i].blk_idx = UINT32_MAX;
        }
    }

    BloodVListCacheSlot *victim = &st->cache[0];
    for (uint32_t i = 0; i < BLOOD_VLIST_CACHE_SLOTS; ++i) {
        if (st->cache[i].blk_idx == UINT32_MAX) {
            victim = &st->cache[i];
            break;
        }
        if (st->cache[i].lru_tick < victim->lru_tick) {
            victim = &st->cache[i];
        }
    }

    const BloodVListBlock *blk = &st->blocks[blk_idx];
    size_t raw_len = blk->raw_len;
    size_t need_cap = raw_len + 1u;
    if (victim->cap < need_cap || (victim->cap > 131072u && need_cap <= 36864u)) {
        size_t alloc_cap = need_cap < 36864u ? 36864u : need_cap + (need_cap >> 3);
        free(victim->data);
        victim->data = NULL;
        victim->cap = 0;
        victim->blk_idx = UINT32_MAX;
        char *buf = (char *)malloc(alloc_cap);
        if (!buf) return NULL;
        victim->data = buf;
        victim->cap = alloc_cap;
    }

    const uint8_t *payload = st->comp_buf + blk->comp_off;
    if (blk->compressed) {
        size_t got = blood_lz4_decompress_block(
            payload, blk->comp_len, (uint8_t *)victim->data, raw_len
        );
        if (__builtin_expect(got != raw_len, 0)) {
            victim->blk_idx = UINT32_MAX;
            return NULL;
        }
    } else if (raw_len > 0u) {
        memcpy(victim->data, payload, raw_len);
    }
    victim->data[raw_len] = '\0';
    victim->raw_len = (uint32_t)raw_len;

    uint32_t *offs = victim->offsets;
    offs[0] = 0u;
    uint32_t count = 0u;
    const char *base = victim->data;
    const char *p = base;
    const char *end = base + raw_len;
    while (p < end && count < BLOOD_VLIST_BLOCK_ROWS) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        if (nl != NULL) {
            offs[++count] = (uint32_t)((nl - base) + 1);
            p = nl + 1;
        } else {
            offs[++count] = (uint32_t)(raw_len + 1u);
            break;
        }
    }
    victim->row_count = (uint16_t)count;
    victim->blk_idx = blk_idx;
    victim->lru_tick = ++st->cache_tick;
    return victim;
}

static inline const char *blood_vlist_get_compressed_row(
    BloodVListState *st, uint32_t pos, uint32_t *out_len
) {
    uint32_t blk_idx = pos >> BLOOD_VLIST_BLOCK_SHIFT;
    uint32_t local_row = pos & BLOOD_VLIST_BLOCK_MASK;
    if (__builtin_expect(blk_idx >= st->block_count, 0)) return NULL;

    BloodVListCacheSlot *cache = st->cache;
    BloodVListCacheSlot *slot = NULL;
    if (__builtin_expect(cache != NULL, 1)) {
        for (uint32_t i = 0; i < BLOOD_VLIST_CACHE_SLOTS; ++i) {
            if (cache[i].blk_idx == blk_idx) {
                slot = &cache[i];
                slot->lru_tick = ++st->cache_tick;
                break;
            }
        }
    }
    if (__builtin_expect(!slot, 0)) {
        slot = blood_vlist_load_block_slow(st, blk_idx);
        if (!slot) return NULL;
    }
    if (__builtin_expect(local_row >= slot->row_count, 0)) return NULL;
    uint32_t start = slot->offsets[local_row];
    *out_len = slot->offsets[local_row + 1u] - start - 1u;
    return slot->data + start;
}

static void blood_vlist_update_item(BloodVListState *st, gpointer item, BloodVListRow *rw) {
    if (__builtin_expect(!st || !rw, 0)) return;
    guint pos = gtk_list_item_get_position(item);
    if (__builtin_expect(pos >= st->row_count, 0)) return;
    rw->last_gen = st->generation;

    const char *base;
    uint32_t total;
    if (__builtin_expect(!st->compressed, 1)) {
        uint32_t start = st->offsets[pos];
        total = st->offsets[pos + 1u] - start - 1u;
        base = st->arena + start;
    } else {
        base = blood_vlist_get_compressed_row(st, (uint32_t)pos, &total);
        if (__builtin_expect(!base, 0)) return;
    }
    size_t n = (size_t)total;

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
    blood_vlist_set_fp_label(rw->title, s_title, l_title, &rw->title_fp, tmp, sizeof(tmp));

    uint8_t want_sub_vis = (l_sub > 0 && s_sub[0] != '\0') ? 1u : 0u;
    blood_vlist_set_fp_label(rw->sub, s_sub, l_sub, &rw->sub_fp, tmp, sizeof(tmp));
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
    // Retain our own strong ref on `model` so replacing the ListView's model can never dangle `st->model`.
    g_object_ref((gpointer)model);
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

__attribute__((noinline)) BLOOD_COLD
static size_t blood_vlist_find_nth_nl(
    const uint8_t *src, size_t start, size_t len, uint32_t max_rows, uint32_t *out_rows
) {
    size_t pos = start;
    uint32_t rows = 0u;
    while (pos < len && rows < max_rows) {
        const uint8_t *nl = (const uint8_t *)memchr(src + pos, '\n', len - pos);
        if (nl != NULL) {
            rows++;
            pos = (size_t)(nl - src) + 1u;
        } else {
            rows++;
            pos = len;
            break;
        }
    }
    *out_rows = rows;
    return pos;
}

__attribute__((noinline)) BLOOD_COLD
static bool blood_vlist_set_rows_compressed(
    BloodVListState *st, const uint8_t *bytes, size_t bytes_len, uint32_t *out_count
) {
    // Release uncompressed arena + global offsets before allocating compressed storage.
    free(st->arena);
    st->arena = NULL;
    st->arena_len = 0;
    st->arena_cap = 0;
    free(st->offsets);
    st->offsets = NULL;
    st->row_cap = 0;

    // Release previous compressed buffer and invalidate cached blocks.
    free(st->comp_buf);
    st->comp_buf = NULL;
    st->comp_len = 0;
    st->comp_cap = 0;
    if (st->cache) {
        for (uint32_t i = 0; i < BLOOD_VLIST_CACHE_SLOTS; ++i) {
            st->cache[i].blk_idx = UINT32_MAX;
            if (st->cache[i].cap > 131072u) {
                free(st->cache[i].data);
                st->cache[i].data = NULL;
                st->cache[i].cap = 0;
            }
        }
    }

    size_t comp_cap = bytes_len / 6u;
    if (comp_cap < 65536u) comp_cap = 65536u;
    if (comp_cap > bytes_len) comp_cap = bytes_len;
    uint8_t *comp_buf = (uint8_t *)malloc(comp_cap);
    if (!comp_buf) goto oom;

    uint32_t est_blocks = (uint32_t)(bytes_len / 24576u + 16u);
    if (est_blocks > st->block_cap || (st->block_cap > 2048u && est_blocks * 4u < st->block_cap)) {
        free(st->blocks);
        st->blocks = NULL;
        st->block_cap = 0;
        BloodVListBlock *fresh_blks = (BloodVListBlock *)malloc((size_t)est_blocks * sizeof(BloodVListBlock));
        if (!fresh_blks) goto oom;
        st->blocks = fresh_blks;
        st->block_cap = est_blocks;
    }

    uint32_t ht[BLOOD_VLIST_LZ4_HASH_BUCKETS * BLOOD_VLIST_LZ4_HASH_WAYS];
    memset(ht, 0, sizeof(ht));

    size_t pos = 0;
    size_t comp_used = 0;
    uint32_t block_count = 0;
    uint32_t total_rows = 0;

    while (pos < bytes_len) {
        uint32_t chunk_rows = 0;
        size_t chunk_end = blood_vlist_find_nth_nl(
            bytes, pos, bytes_len, BLOOD_VLIST_BLOCK_ROWS, &chunk_rows
        );
        size_t raw_len = chunk_end - pos;
        if (raw_len == 0u) break;

        if (__builtin_expect(block_count >= st->block_cap, 0)) {
            uint32_t next_bcap = st->block_cap ? st->block_cap * 2u : 64u;
            BloodVListBlock *grown_blks = (BloodVListBlock *)realloc(
                st->blocks, (size_t)next_bcap * sizeof(BloodVListBlock)
            );
            if (!grown_blks) goto oom;
            st->blocks = grown_blks;
            st->block_cap = next_bcap;
        }

        size_t need = comp_used + raw_len;
        if (need > comp_cap) {
            size_t next_cap = comp_cap;
            while (next_cap < need) {
                if (next_cap > (SIZE_MAX / 2u)) {
                    next_cap = need;
                    break;
                }
                next_cap *= 2u;
            }
            if (next_cap > bytes_len) next_cap = bytes_len;
            if (next_cap < need) next_cap = need;
            uint8_t *grown = (uint8_t *)realloc(comp_buf, next_cap);
            if (!grown) goto oom;
            comp_buf = grown;
            comp_cap = next_cap;
        }

        size_t max_comp = raw_len >= 16u ? (raw_len - (raw_len / 5u) - 1u) : 0u;
        size_t clen = blood_lz4_compress_block(
            bytes + pos, raw_len, comp_buf + comp_used, max_comp, ht, (uint32_t)pos
        );

        BloodVListBlock *blk = &st->blocks[block_count++];
        blk->comp_off = (uint32_t)comp_used;
        blk->raw_len = (uint32_t)raw_len;
        blk->row_count = (uint16_t)chunk_rows;
        blk->pad = 0u;
        if (clen > 0u) {
            blk->comp_len = (uint32_t)clen;
            blk->compressed = 1u;
            comp_used += clen;
        } else {
            memcpy(comp_buf + comp_used, bytes + pos, raw_len);
            blk->comp_len = (uint32_t)raw_len;
            blk->compressed = 0u;
            comp_used += raw_len;
        }

        total_rows += chunk_rows;
        pos = chunk_end;
    }

    if (comp_used > 0u && comp_used < comp_cap) {
        uint8_t *shrunk = (uint8_t *)realloc(comp_buf, comp_used);
        if (shrunk) {
            comp_buf = shrunk;
            comp_cap = comp_used;
        }
    }
    if (block_count > 0u && st->block_cap > block_count + 64u) {
        BloodVListBlock *shrunk_blks = (BloodVListBlock *)realloc(
            st->blocks, (size_t)block_count * sizeof(BloodVListBlock)
        );
        if (shrunk_blks) {
            st->blocks = shrunk_blks;
            st->block_cap = block_count;
        }
    }

    st->comp_buf = comp_buf;
    st->comp_len = comp_used;
    st->comp_cap = comp_cap;
    st->block_count = block_count;
    st->compressed = 1u;
    *out_count = total_rows;
    return true;

oom:
    free(comp_buf);
    blood_vlist_free_compressed(st);
    return false;
}

// Replace all virtualized rows from a single newline-delimited UTF-8 buffer in Blood.
// Uses fused AVX2 copy+indexing for <=2.5 MB inputs and transparent 256-row LZ4 block compression
// for >2.5 MB inputs, plus O(1) tail-delta items_changed and in-place cached visible-item rebind.
void blood_gtk_vlist_set_rows(uint64_t lv_u64, const uint8_t *bytes, size_t bytes_len) {
    if (!lv_u64) return;
    gpointer lv = (gpointer)(uintptr_t)lv_u64;
    BloodVListState *st = (BloodVListState *)g_object_get_qdata(lv, s_vlist_state_quark);
    if (!st) return;

    uint32_t old_count = st->row_count;
    if (bytes == NULL || bytes_len == 0) {
        blood_vlist_model_drop_tail_items(st->model, 0);
        st->row_count = 0;
        st->arena_len = 0;
        st->model->row_count = 0;
        if (st->compressed) {
            blood_vlist_free_compressed(st);
        }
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

    uint32_t count;
    if (__builtin_expect(bytes_len > BLOOD_VLIST_COMPRESS_THRESHOLD, 0)) {
        if (!blood_vlist_set_rows_compressed(st, bytes, bytes_len, &count)) {
            st->row_count = 0;
            st->model->row_count = 0;
            if (old_count > 0) g_list_model_items_changed(st->model, 0, old_count, 0);
            return;
        }
    } else {
        if (__builtin_expect(st->compressed != 0u, 0)) {
            blood_vlist_free_compressed(st);
        }

        // Free-before-malloc avoids copying dead arena bytes and prevents temporary double-RAM.
        // Also reclaim huge (>4 MB) arenas when shrinking by >4x.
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

#if defined(__x86_64__) || defined(_M_X64)
        if (__builtin_expect(__builtin_cpu_supports("avx2"), 1)) {
            count = blood_vlist_copy_index_avx2(st, bytes, bytes_len);
        } else {
            count = blood_vlist_copy_index_portable(st, bytes, bytes_len);
        }
#else
        count = blood_vlist_copy_index_portable(st, bytes, bytes_len);
#endif
    }

    if (count < old_count) {
        blood_vlist_model_drop_tail_items(st->model, count);
    }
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
