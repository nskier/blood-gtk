// Headerless C23 shim for generic template-and-slot virtualized GtkListView & GtkGridView (gtk.VirtualView).
// Lets pure-Blood apps build arbitrarily rich recycled cards/rows (posters, labels, progress bars,
// icons, badges, hover classes, per-cell action buttons) from standard .ui XML with zero app-side C,
// zero scroll flicker, O(1) incremental live updates, and zero allow_callbacks.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#if defined(__GLIBC__)
#include <malloc.h>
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
typedef uint64_t GType;
typedef void *gpointer;
typedef void (*GCallback)(void);
typedef void (*GClosureNotify)(gpointer data, void *closure);
typedef void (*GDestroyNotify)(gpointer data);
typedef void (*GWeakNotify)(gpointer data, gpointer where_the_object_was);
typedef void (*GClassInitFunc)(gpointer g_class, gpointer class_data);
typedef void (*GInstanceInitFunc)(gpointer instance, gpointer g_class);
typedef void (*GInterfaceInitFunc)(gpointer g_iface, gpointer iface_data);
typedef void (*GObjectFinalizeFunc)(gpointer object);
typedef guint (*GHashFunc)(const void *key);
typedef gboolean (*GEqualFunc)(const void *a, const void *b);
typedef void (*GHFunc)(gpointer key, gpointer value, gpointer user_data);

typedef struct {
    uint32_t domain;
    int32_t code;
    char *message;
} BloodVViewGError;

typedef struct {
    GType g_type;
    GType g_instance_type;
} BloodVViewTypeIface;

typedef struct {
    BloodVViewTypeIface g_iface;
    GType (*get_item_type)(gpointer list);
    guint (*get_n_items)(gpointer list);
    gpointer (*get_item)(gpointer list, guint position);
} BloodVViewListModelIface;

typedef struct {
    GInterfaceInitFunc interface_init;
    void (*interface_finalize)(gpointer g_iface, gpointer iface_data);
    gpointer interface_data;
} BloodVViewIfaceInfo;

extern gpointer g_object_new(GType object_type, const char *first_property_name, ...);
extern gpointer g_object_ref(gpointer obj);
extern gpointer g_object_ref_sink(gpointer obj);
extern void g_object_unref(gpointer obj);
extern void g_object_weak_ref(gpointer obj, GWeakNotify notify, gpointer data);
extern void g_object_weak_unref(gpointer obj, GWeakNotify notify, gpointer data);
extern gpointer g_hash_table_new(GHashFunc hash, GEqualFunc equal);
extern void g_hash_table_unref(gpointer table);
extern guint g_hash_table_size(gpointer table);
extern void g_hash_table_foreach(gpointer table, GHFunc func, gpointer user_data);
extern gpointer g_hash_table_lookup(gpointer table, const void *key);
extern gboolean g_hash_table_insert(gpointer table, gpointer key, gpointer value);
extern gboolean g_hash_table_remove(gpointer table, const void *key);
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
extern void g_error_free(BloodVViewGError *err);
extern GType g_list_model_get_type(void);
extern void g_list_model_items_changed(gpointer list, guint position, guint removed, guint added);
extern GType g_type_register_static_simple(
    GType parent_type,
    const char *type_name,
    guint class_size,
    GClassInitFunc class_init,
    guint instance_size,
    GInstanceInitFunc instance_init,
    int flags
);
extern void g_type_add_interface_static(GType instance_type, GType interface_type, const BloodVViewIfaceInfo *info);

extern gpointer gtk_builder_new(void);
extern gboolean gtk_builder_add_from_string(gpointer builder, const char *buf, ptrdiff_t len, BloodVViewGError **err);
extern gpointer gtk_builder_get_object(gpointer builder, const char *name);
extern gpointer gtk_no_selection_new(gpointer model);
extern gpointer gtk_single_selection_new(gpointer model);
extern gpointer gtk_signal_list_item_factory_new(void);
extern gpointer gtk_list_view_new(gpointer model, gpointer factory);
extern gpointer gtk_grid_view_new(gpointer model, gpointer factory);
extern void gtk_grid_view_set_min_columns(gpointer gv, guint min_columns);
extern void gtk_grid_view_set_max_columns(gpointer gv, guint max_columns);
extern void gtk_list_item_set_child(gpointer item, gpointer child);
extern guint gtk_list_item_get_position(gpointer item);
extern void gtk_list_item_set_activatable(gpointer item, gboolean activatable);
extern void gtk_list_item_set_selectable(gpointer item, gboolean selectable);

extern void gtk_label_set_text(gpointer lbl, const char *str);
extern void gtk_widget_set_tooltip_text(gpointer w, const char *text);
extern void gtk_picture_set_paintable(gpointer pic, gpointer paintable);
extern void gtk_image_set_from_icon_name(gpointer img, const char *icon_name);
extern void gtk_progress_bar_set_fraction(gpointer pbar, double fraction);
extern void gtk_widget_set_visible(gpointer w, gboolean visible);
extern void gtk_widget_add_css_class(gpointer w, const char *cls);
extern void gtk_widget_remove_css_class(gpointer w, const char *cls);
extern guint gtk_widget_get_state_flags(gpointer w);

enum {
    BLOOD_VVIEW_MAX_TEXTS = 8,
    BLOOD_VVIEW_MAX_TEXTURES = 4,
    BLOOD_VVIEW_MAX_FLOATS = 4,

    BLOOD_BIND_TEXT = 1u,
    BLOOD_BIND_TOOLTIP = 2u,
    BLOOD_BIND_TEXTURE = 3u,
    BLOOD_BIND_ICON = 4u,
    BLOOD_BIND_FRACTION = 5u,
    BLOOD_BIND_VISIBLE = 6u,
    BLOOD_BIND_CSS_CLASS = 7u,
    BLOOD_BIND_CLICK_ACTION = 8u,
    BLOOD_BIND_HOVER_CLASS = 9u,

    BLOOD_VVIEW_TEXT_BIND_MASK =
        (1u << BLOOD_BIND_TEXT) | (1u << BLOOD_BIND_TOOLTIP) | (1u << BLOOD_BIND_ICON),
    BLOOD_VVIEW_FLAG_BIND_MASK =
        (1u << BLOOD_BIND_VISIBLE) | (1u << BLOOD_BIND_CSS_CLASS),

    BLOOD_VVIEW_LIVE_EMPTY = 0xFFFFFFFFu,
    BLOOD_VVIEW_LIVE_TOMB  = 0xFFFFFFFEu,

    COL_TEXT = 0,
    COL_TEXTURE = COL_TEXT + BLOOD_VVIEW_MAX_TEXTS,
    COL_FLOAT = COL_TEXTURE + BLOOD_VVIEW_MAX_TEXTURES,
    COL_FLAGS = COL_FLOAT + BLOOD_VVIEW_MAX_FLOATS,
    COL_COUNT,

    TEXT_PAGE_SHIFT = 8,
    TEXT_PAGE_ROWS = 1u << TEXT_PAGE_SHIFT, // 256
    TEXT_PAGE_MASK = TEXT_PAGE_ROWS - 1u,
    VAL_PAGE_SHIFT = 10,
    VAL_PAGE_ROWS = 1u << VAL_PAGE_SHIFT,   // 1024
    VAL_PAGE_MASK = VAL_PAGE_ROWS - 1u,
};

typedef struct {
    uint32_t kind;
    uint32_t slot_or_bit;
    uint32_t param;
    char *widget_id;
    char *target_id;
    char *extra_str;
} BloodVViewBind;

// Sparse per-column value slot: missing pages read as empty/zero so unused slots
// and untouched rows allocate zero memory.
typedef union {
    gpointer texture;
    double number;
    uint64_t flags;
} BloodVViewValue;

// Refcounted immutable NUL-terminated string shared across rows.
typedef struct {
    uint32_t refs;
    uint32_t len;
    char data[];
} BloodSharedStr;

typedef struct {
    BloodSharedStr *rows[TEXT_PAGE_ROWS];
} BloodTextPage;

typedef struct {
    void **pages;
    size_t cap;
} BloodVViewColumn;

typedef struct BloodVViewState BloodVViewState;

typedef struct BloodVViewCell {
    BloodVViewState *st;
    struct BloodVViewCell *next;
    size_t bind_count;
    int64_t bound_idx;
    int32_t refs;
    gpointer widgets[];
} BloodVViewCell;

typedef struct {
    uint32_t pos;
    gpointer obj;
} BloodSlotLiveEntry;

typedef struct {
    uint8_t parent_instance[24];
    BloodVViewState *st;
    uint32_t live_count;
    uint32_t live_used;
    uint32_t live_cap;
    BloodSlotLiveEntry *live_table;
} BloodSlotModel;

struct BloodVViewState {
    int32_t refs;
    uint32_t event_slot;
    int32_t single_select;
    char *ui_xml;
    size_t ui_xml_len;
    char *root_id;
    BloodSlotModel *model;

    BloodVViewBind *binds;
    size_t bind_count;
    size_t bind_cap;

    BloodVViewColumn columns[COL_COUNT];
    uint32_t len;

    BloodSharedStr *last_str;

    bool batching;
    uint32_t batch_old_len;
    uint32_t dirty_begin;
    uint32_t dirty_end;

    gpointer cells; // Direct GHashTable mapping row index -> BloodVViewCell* chain.
};

static GQuark g_vview_state_q = 0;
static GQuark g_vview_cell_q = 0;
static GObjectFinalizeFunc g_slot_model_parent_finalize = NULL;

static inline size_t vview_str_unref(BloodSharedStr *s) {
    if (s && --s->refs == 0u) {
        size_t bytes = sizeof(BloodSharedStr) + (size_t)s->len + 1u;
        free(s);
        return bytes;
    }
    return 0;
}

static void vview_sanitize_nul(char *s, size_t len) {
    for (char *p = (char *)memchr(s, '\0', len); p;
         p = (char *)memchr(p + 1, '\0', (size_t)(s + len - (p + 1)))) {
        *p = ' ';
    }
}

static BloodSharedStr *vview_intern_str(BloodVViewState *st, const uint8_t *ptr, size_t len) {
    if (len >= (size_t)UINT32_MAX || len > SIZE_MAX - sizeof(BloodSharedStr) - 1u) return NULL;
    BloodSharedStr *cached = st->last_str;
    // Cached strings never contain embedded NULs, so an exact memcmp match is already sanitized.
    if (cached && cached->len == len && cached->refs < UINT32_MAX &&
        memcmp(cached->data, ptr, len) == 0) {
        cached->refs++;
        return cached;
    }

    char sanitized[256];
    const void *src = ptr;
    bool already_sanitized = false;
    if (len <= sizeof(sanitized)) {
        if (memchr(ptr, '\0', len) != NULL) {
            memcpy(sanitized, ptr, len);
            vview_sanitize_nul(sanitized, len);
            if (cached && cached->len == len && cached->refs < UINT32_MAX &&
                memcmp(cached->data, sanitized, len) == 0) {
                cached->refs++;
                return cached;
            }
            src = sanitized;
        }
        already_sanitized = true;
    }

    BloodSharedStr *s = (BloodSharedStr *)malloc(sizeof(BloodSharedStr) + len + 1u);
    if (!s) return NULL;
    s->refs = 1u;
    s->len = (uint32_t)len;
    if (len > 0 && src != NULL) {
        memcpy(s->data, src, len);
        if (!already_sanitized) {
            vview_sanitize_nul(s->data, len);
        }
    }
    s->data[len] = '\0';

    if (len <= sizeof(sanitized)) {
        vview_str_unref(st->last_str);
        s->refs++;
        st->last_str = s;
    }
    return s;
}

BLOOD_COLD
static char *vview_dup_bytes(const uint8_t *ptr, size_t len) {
    if (len == SIZE_MAX) return NULL;
    char *s = (char *)malloc(len + 1u);
    if (!s) return NULL;
    if (len > 0 && ptr != NULL) {
        memcpy(s, ptr, len);
        vview_sanitize_nul(s, len);
    }
    s[len] = '\0';
    return s;
}

BLOOD_COLD
static bool vview_grow_pages(BloodVViewColumn *col, size_t page) {
    if (page >= SIZE_MAX / sizeof(void *)) return false;
    size_t cap = col->cap ? col->cap : 4u;
    while (cap <= page) {
        if (cap > SIZE_MAX / 2u / sizeof(void *)) {
            cap = page + 1u;
            break;
        }
        cap *= 2u;
    }
    void **pages = (void **)realloc(col->pages, cap * sizeof(*pages));
    if (!pages) return false;
    memset(pages + col->cap, 0, (cap - col->cap) * sizeof(*pages));
    col->pages = pages;
    col->cap = cap;
    return true;
}

BLOOD_COLD
static void *vview_new_page(BloodVViewColumn *col, size_t page, size_t size) {
    if (page >= col->cap && !vview_grow_pages(col, page)) return NULL;
    void *p = calloc(1, size);
    col->pages[page] = p;
    return p;
}

static inline BloodVViewValue *vview_slot(BloodVViewState *st, uint32_t idx, unsigned col_idx, bool create) {
    BloodVViewColumn *col = &st->columns[col_idx];
    size_t page = (size_t)(idx >> VAL_PAGE_SHIFT);
    BloodVViewValue *values = page < col->cap ? (BloodVViewValue *)col->pages[page] : NULL;
    if (!values) {
        if (!create) return NULL;
        values = (BloodVViewValue *)vview_new_page(col, page, VAL_PAGE_ROWS * sizeof(*values));
        if (!values) return NULL;
    }
    return &values[idx & VAL_PAGE_MASK];
}

static BloodVViewValue vview_read(BloodVViewCell *c, unsigned col_idx) {
    BloodVViewValue *v = vview_slot(c->st, (uint32_t)c->bound_idx, col_idx, false);
    return v ? *v : (BloodVViewValue){0};
}

static const char *vview_read_text(BloodVViewCell *c, uint32_t slot) {
    uint32_t idx = (uint32_t)c->bound_idx;
    BloodVViewColumn *col = &c->st->columns[COL_TEXT + slot];
    size_t page = (size_t)(idx >> TEXT_PAGE_SHIFT);
    BloodTextPage *tp = page < col->cap ? (BloodTextPage *)col->pages[page] : NULL;
    if (!tp) return NULL;
    BloodSharedStr *s = tp->rows[idx & TEXT_PAGE_MASK];
    return s ? s->data : NULL;
}

BLOOD_COLD
static void vview_truncate(BloodVViewState *st, uint32_t len) {
    size_t freed_bytes = 0;
    for (unsigned k = 0; k < COL_COUNT; ++k) {
        BloodVViewColumn *col = &st->columns[k];
        if (!col->pages) continue;
        size_t page_rows = k < COL_TEXTURE ? TEXT_PAGE_ROWS : VAL_PAGE_ROWS;
        size_t first = (size_t)len / page_rows;
        size_t limit = ((size_t)st->len / page_rows) + (((size_t)st->len % page_rows) != 0u ? 1u : 0u);
        size_t end = limit < col->cap ? limit : col->cap;
        unsigned first_begin = (unsigned)((size_t)len % page_rows);
        size_t whole_start = first + (first_begin ? 1u : 0u);

        for (size_t p = whole_start; p < end; ++p) {
            void *entry = col->pages[p];
            if (!entry) continue;
            col->pages[p] = NULL;
            if (k < COL_TEXTURE) {
                BloodTextPage *tp = (BloodTextPage *)entry;
                for (unsigned j = 0; j < TEXT_PAGE_ROWS; ++j) {
                    if (tp->rows[j]) {
                        freed_bytes += vview_str_unref(tp->rows[j]);
                    }
                }
                free(tp);
                freed_bytes += sizeof(BloodTextPage);
            } else {
                BloodVViewValue *values = (BloodVViewValue *)entry;
                if (k < COL_FLOAT) {
                    for (unsigned j = 0; j < VAL_PAGE_ROWS; ++j) {
                        if (values[j].texture) g_object_unref(values[j].texture);
                    }
                }
                free(values);
                freed_bytes += VAL_PAGE_ROWS * sizeof(*values);
            }
        }

        if (first_begin && first < end && col->pages[first]) {
            if (k < COL_TEXTURE) {
                BloodTextPage *tp = (BloodTextPage *)col->pages[first];
                for (unsigned j = first_begin; j < TEXT_PAGE_ROWS; ++j) {
                    if (tp->rows[j]) {
                        freed_bytes += vview_str_unref(tp->rows[j]);
                        tp->rows[j] = NULL;
                    }
                }
            } else {
                BloodVViewValue *values = (BloodVViewValue *)col->pages[first];
                if (k < COL_FLOAT) {
                    for (unsigned j = first_begin; j < VAL_PAGE_ROWS; ++j) {
                        if (values[j].texture) g_object_unref(values[j].texture);
                    }
                }
                memset(values + first_begin, 0, (VAL_PAGE_ROWS - first_begin) * sizeof(*values));
            }
        }

        if (len == 0u) {
            freed_bytes += col->cap * sizeof(*col->pages);
            free(col->pages);
            *col = (BloodVViewColumn){0};
        }
    }

    if (len == 0u) {
        freed_bytes += vview_str_unref(st->last_str);
        st->last_str = NULL;
    }

#if defined(__GLIBC__)
    if (freed_bytes >= (256u * 1024u)) {
        malloc_trim(0);
    }
#else
    (void)freed_bytes;
#endif
}

static BloodVViewState *vview_state_ref(BloodVViewState *st) {
    if (st) st->refs++;
    return st;
}

static void vview_state_unref(gpointer data) {
    BloodVViewState *st = (BloodVViewState *)data;
    if (!st) return;
    st->refs--;
    if (st->refs > 0) return;

    vview_truncate(st, 0);
    for (size_t i = 0; i < st->bind_count; i++) {
        free(st->binds[i].widget_id);
        free(st->binds[i].target_id);
        free(st->binds[i].extra_str);
    }
    free(st->binds);
    if (st->cells) g_hash_table_unref(st->cells);
    free(st->ui_xml);
    free(st->root_id);
    free(st);
}

// ---- Weak-ref live-item identity table for GListModel compliance ----
static inline uint32_t slot_pos_hash(uint32_t pos) {
    uint32_t h = pos * 2654435761u;
    return h ^ (h >> 16);
}

static void on_slot_item_disposed(gpointer data, gpointer where_the_object_was) {
    BloodSlotModel *self = (BloodSlotModel *)data;
    if (!self || !self->live_table || self->live_cap == 0u) return;
    for (uint32_t i = 0; i < self->live_cap; i++) {
        if (self->live_table[i].obj == where_the_object_was) {
            self->live_table[i].pos = BLOOD_VVIEW_LIVE_TOMB;
            self->live_table[i].obj = NULL;
            if (self->live_count > 0u) self->live_count--;
            return;
        }
    }
}

BLOOD_COLD
static bool slot_live_rehash(BloodSlotModel *self, uint32_t new_cap) {
    BloodSlotLiveEntry *nt = (BloodSlotLiveEntry *)malloc((size_t)new_cap * sizeof(BloodSlotLiveEntry));
    if (!nt) return false;
    for (uint32_t i = 0; i < new_cap; i++) {
        nt[i].pos = BLOOD_VVIEW_LIVE_EMPTY;
        nt[i].obj = NULL;
    }
    uint32_t mask = new_cap - 1u;
    uint32_t used = 0;
    for (uint32_t i = 0; i < self->live_cap; i++) {
        BloodSlotLiveEntry e = self->live_table[i];
        if (e.obj != NULL && e.pos < BLOOD_VVIEW_LIVE_TOMB) {
            uint32_t idx = slot_pos_hash(e.pos) & mask;
            while (nt[idx].pos != BLOOD_VVIEW_LIVE_EMPTY) {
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

static void slot_model_drop_tail(BloodSlotModel *self, uint32_t new_len) {
    if (!self || !self->live_table || self->live_count == 0u) return;
    for (uint32_t i = 0; i < self->live_cap; i++) {
        BloodSlotLiveEntry *e = &self->live_table[i];
        if (e->obj != NULL && e->pos >= new_len && e->pos < BLOOD_VVIEW_LIVE_TOMB) {
            gpointer obj = e->obj;
            e->pos = BLOOD_VVIEW_LIVE_TOMB;
            e->obj = NULL;
            if (self->live_count > 0u) self->live_count--;
            g_object_weak_unref(obj, on_slot_item_disposed, self);
        }
    }
}

static GType slot_model_get_item_type(gpointer list) { (void)list; return 80UL; }

static guint slot_model_get_n_items(gpointer list) {
    BloodSlotModel *self = (BloodSlotModel *)list;
    return (self && self->st) ? (guint)self->st->len : 0u;
}

static gpointer slot_model_get_item(gpointer list, guint position) {
    BloodSlotModel *self = (BloodSlotModel *)list;
    if (!self || !self->st || position >= self->st->len) return NULL;
    if (self->live_table != NULL && self->live_cap > 0u) {
        uint32_t mask = self->live_cap - 1u;
        uint32_t idx = slot_pos_hash(position) & mask;
        for (;;) {
            BloodSlotLiveEntry *e = &self->live_table[idx];
            if (e->pos == position && e->obj != NULL) {
                return g_object_ref(e->obj);
            }
            if (e->pos == BLOOD_VVIEW_LIVE_EMPTY) break;
            idx = (idx + 1u) & mask;
        }
    }
    gpointer obj = g_object_new(80UL, NULL);
    if (!obj) return NULL;
    if (self->live_cap == 0u) {
        if (!slot_live_rehash(self, 64u)) return obj;
    } else if ((self->live_used + 1u) * 10u >= self->live_cap * 7u) {
        uint32_t target = (self->live_count * 2u >= self->live_cap) ? (self->live_cap * 2u) : self->live_cap;
        if (!slot_live_rehash(self, target)) return obj;
    }
    uint32_t mask = self->live_cap - 1u;
    uint32_t idx = slot_pos_hash(position) & mask;
    uint32_t first_tomb = UINT32_MAX;
    for (;;) {
        uint32_t p = self->live_table[idx].pos;
        if (p == BLOOD_VVIEW_LIVE_EMPTY) {
            uint32_t ins = (first_tomb != UINT32_MAX) ? first_tomb : idx;
            if (ins == idx) self->live_used++;
            self->live_table[ins].pos = position;
            self->live_table[ins].obj = obj;
            self->live_count++;
            g_object_weak_ref(obj, on_slot_item_disposed, self);
            return obj;
        }
        if (p == BLOOD_VVIEW_LIVE_TOMB && first_tomb == UINT32_MAX) {
            first_tomb = idx;
        }
        idx = (idx + 1u) & mask;
    }
}

BLOOD_COLD
static void slot_model_finalize(gpointer obj) {
    BloodSlotModel *self = (BloodSlotModel *)obj;
    if (self->live_table) {
        for (uint32_t i = 0; i < self->live_cap; i++) {
            if (self->live_table[i].obj != NULL) {
                g_object_weak_unref(self->live_table[i].obj, on_slot_item_disposed, self);
                self->live_table[i].obj = NULL;
            }
        }
        free(self->live_table);
        self->live_table = NULL;
        self->live_cap = 0;
        self->live_count = 0;
        self->live_used = 0;
    }
    if (self->st) {
        if (self->st->model == self) self->st->model = NULL;
        vview_state_unref(self->st);
        self->st = NULL;
    }
    if (g_slot_model_parent_finalize) {
        g_slot_model_parent_finalize(obj);
    }
}

BLOOD_COLD
static void slot_model_class_init(gpointer g_class, gpointer class_data) {
    (void)class_data;
    GObjectFinalizeFunc *slot = (GObjectFinalizeFunc *)((uint8_t *)g_class + 48u);
    g_slot_model_parent_finalize = *slot;
    *slot = slot_model_finalize;
}

BLOOD_COLD
static void slot_model_iface_init(gpointer iface, gpointer data) {
    (void)data;
    BloodVViewListModelIface *mi = (BloodVViewListModelIface *)iface;
    mi->get_item_type = slot_model_get_item_type;
    mi->get_n_items = slot_model_get_n_items;
    mi->get_item = slot_model_get_item;
}

BLOOD_COLD
static GType blood_slot_model_get_type(void) {
    static GType t = 0UL;
    if (!t) {
        t = g_type_register_static_simple(
            80UL,
            "BloodSlotModel",
            136u,
            slot_model_class_init,
            (guint)sizeof(BloodSlotModel),
            NULL,
            0
        );
        BloodVViewIfaceInfo info = { slot_model_iface_init, NULL, NULL };
        g_type_add_interface_static(t, g_list_model_get_type(), &info);
    }
    return t;
}

// ---- Recycled cell callbacks & binding application ----
typedef struct {
    BloodVViewCell *cell;
    uint32_t action_id;
} BloodVViewActionCtx;

typedef struct {
    gpointer target;
    char *css_class;
} BloodVViewHoverCtx;

static void free_action_ctx(gpointer data, void *closure) {
    (void)closure;
    free(data);
}

static void free_hover_ctx(gpointer data, void *closure) {
    (void)closure;
    BloodVViewHoverCtx *ctx = (BloodVViewHoverCtx *)data;
    if (ctx) {
        free(ctx->css_class);
        free(ctx);
    }
}

static void on_vview_cell_action(gpointer btn, gpointer user_data) {
    (void)btn;
    if (blood_gobj_is_suppressed()) return;
    BloodVViewActionCtx *ctx = (BloodVViewActionCtx *)user_data;
    if (!ctx || !ctx->cell || !ctx->cell->st) return;
    if (ctx->cell->bound_idx < 0) return;
    uint32_t slot = ctx->cell->st->event_slot;
    if (slot != 0u) {
        blood_gobj_push_event(31u, slot, ctx->cell->bound_idx, (int64_t)ctx->action_id, NULL, 0);
    }
}

static void on_vview_hover_state(gpointer trigger, guint prev_flags, gpointer user_data) {
    (void)prev_flags;
    BloodVViewHoverCtx *ctx = (BloodVViewHoverCtx *)user_data;
    if (!ctx || !ctx->target || !ctx->css_class) return;
    guint cur = gtk_widget_get_state_flags(trigger);
    if ((cur & 2u) != 0u) { // GTK_STATE_FLAG_PRELIGHT
        gtk_widget_add_css_class(ctx->target, ctx->css_class);
    } else {
        gtk_widget_remove_css_class(ctx->target, ctx->css_class);
    }
}

static void vview_apply_one_bind(BloodVViewCell *c, size_t k, const BloodVViewBind *b) {
    gpointer w = c->widgets[k];
    if (!w) return;
    switch (b->kind) {
        case BLOOD_BIND_TEXT: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_TEXTS) break;
            const char *txt = vview_read_text(c, b->slot_or_bit);
            if (txt && txt[0] != '\0') {
                gtk_label_set_text(w, txt);
                if (b->param != 0u) gtk_widget_set_visible(w, 1);
            } else {
                gtk_label_set_text(w, "");
                if (b->param != 0u) gtk_widget_set_visible(w, 0);
            }
            break;
        }
        case BLOOD_BIND_TOOLTIP: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_TEXTS) break;
            const char *txt = vview_read_text(c, b->slot_or_bit);
            gtk_widget_set_tooltip_text(w, (txt && txt[0] != '\0') ? txt : NULL);
            break;
        }
        case BLOOD_BIND_TEXTURE: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_TEXTURES) break;
            gtk_picture_set_paintable(w, vview_read(c, COL_TEXTURE + b->slot_or_bit).texture);
            break;
        }
        case BLOOD_BIND_ICON: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_TEXTS) break;
            const char *icon = vview_read_text(c, b->slot_or_bit);
            gtk_image_set_from_icon_name(w, (icon && icon[0] != '\0') ? icon : NULL);
            break;
        }
        case BLOOD_BIND_FRACTION: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_FLOATS) break;
            double v = vview_read(c, COL_FLOAT + b->slot_or_bit).number;
            if (v < 0.0) v = 0.0;
            if (v > 1.0) v = 1.0;
            gtk_progress_bar_set_fraction(w, v);
            if (b->param != 0u) gtk_widget_set_visible(w, v > 0.0 ? 1 : 0);
            break;
        }
        case BLOOD_BIND_VISIBLE: {
            if (b->slot_or_bit >= 64u) break;
            bool on = ((vview_read(c, COL_FLAGS).flags >> b->slot_or_bit) & 1ULL) != 0ULL;
            if (b->param != 0u) on = !on;
            gtk_widget_set_visible(w, on ? 1 : 0);
            break;
        }
        case BLOOD_BIND_CSS_CLASS: {
            if (b->slot_or_bit >= 64u || !b->extra_str) break;
            bool on = ((vview_read(c, COL_FLAGS).flags >> b->slot_or_bit) & 1ULL) != 0ULL;
            if (on) {
                gtk_widget_add_css_class(w, b->extra_str);
            } else {
                gtk_widget_remove_css_class(w, b->extra_str);
            }
            break;
        }
        default:
            break;
    }
}

static void vview_cell_unref(BloodVViewCell *c) {
    if (!c) return;
    c->refs--;
    if (c->refs > 0) return;
    vview_state_unref(c->st);
    free(c);
}

// Rebinding can transiently expose more than one cell for the same row.
static void vview_unlink_cell(BloodVViewCell *c) {
    if (!c || c->bound_idx < 0) return;
    gpointer cells = c->st ? c->st->cells : NULL;
    if (cells) {
        gpointer key = (gpointer)(uintptr_t)c->bound_idx;
        BloodVViewCell *head = (BloodVViewCell *)g_hash_table_lookup(cells, key);
        if (head == c) {
            if (c->next) g_hash_table_insert(cells, key, c->next);
            else g_hash_table_remove(cells, key);
        } else {
            while (head && head->next != c) head = head->next;
            if (head) head->next = c->next;
        }
    }
    c->bound_idx = -1;
    c->next = NULL;
}

static void vview_cell_destroy(gpointer data) {
    BloodVViewCell *c = (BloodVViewCell *)data;
    if (!c) return;
    vview_unlink_cell(c);
    vview_cell_unref(c);
}

static void vview_apply_matching(BloodVViewCell *c, int64_t expected_idx, uint32_t kinds, uint32_t slot_filter) {
    BloodVViewState *st = c->st;
    size_t n = c->bind_count < st->bind_count ? c->bind_count : st->bind_count;
    for (size_t k = 0; k < n; k++) {
        // Guard against GTK signal re-entrancy unbinding, tearing down, or shrinking the model mid-update.
        if (c->bound_idx != expected_idx || expected_idx < 0 || (uint32_t)expected_idx >= st->len) {
            break;
        }
        const BloodVViewBind *b = &st->binds[k];
        if (kinds == UINT32_MAX ||
            (b->kind < 32u && (kinds & (1u << b->kind)) != 0u &&
             (slot_filter == UINT32_MAX || b->slot_or_bit == slot_filter))) {
            vview_apply_one_bind(c, k, b);
        }
    }
}

typedef struct {
    BloodVViewCell *cell;
    int64_t idx;
} BloodVViewCellSnap;

typedef struct {
    uint32_t begin;
    uint32_t end;
    uint32_t model_len;
    BloodVViewCellSnap *items;
    size_t count;
    size_t cap;
    bool heap;
    BloodVViewCellSnap inline_buf[64];
} BloodVViewCellCollect;

static void vview_collect_push(BloodVViewCellCollect *col, BloodVViewCell *c, int64_t idx) {
    if (col->count >= col->cap) {
        size_t ncap = col->cap * 2u;
        BloodVViewCellSnap *grown;
        if (col->heap) {
            grown = (BloodVViewCellSnap *)realloc(col->items, ncap * sizeof(*grown));
        } else {
            grown = (BloodVViewCellSnap *)malloc(ncap * sizeof(*grown));
            if (grown) memcpy(grown, col->items, col->count * sizeof(*grown));
        }
        if (!grown) return;
        col->items = grown;
        col->cap = ncap;
        col->heap = true;
    }
    c->refs++;
    col->items[col->count].cell = c;
    col->items[col->count].idx = idx;
    col->count++;
}

static void vview_collect_in_range(gpointer key, gpointer cells, gpointer data) {
    BloodVViewCellCollect *col = (BloodVViewCellCollect *)data;
    uint32_t idx = (uint32_t)(uintptr_t)key;
    if (idx >= col->begin && idx < col->end && idx < col->model_len) {
        for (BloodVViewCell *c = (BloodVViewCell *)cells; c; c = c->next) {
            vview_collect_push(col, c, (int64_t)idx);
        }
    }
}

// Snapshot matching bound cells before invoking any GTK setters so re-entrant
// bind/unbind/teardown callbacks can never mutate st->cells during iteration.
static void vview_flush_range(BloodVViewState *st, uint32_t begin, uint32_t end,
                              uint32_t kinds, uint32_t slot_filter) {
    if (!st->cells || begin >= end) return;
    BloodVViewCellCollect col;
    col.begin = begin;
    col.end = end;
    col.model_len = st->len;
    col.items = col.inline_buf;
    col.count = 0;
    col.cap = sizeof(col.inline_buf) / sizeof(col.inline_buf[0]);
    col.heap = false;

    uint32_t span = end - begin;
    if (span > g_hash_table_size(st->cells)) {
        g_hash_table_foreach(st->cells, vview_collect_in_range, &col);
    } else {
        uint32_t lim = end < st->len ? end : st->len;
        for (uint32_t idx = begin; idx < lim; ++idx) {
            BloodVViewCell *head = (BloodVViewCell *)g_hash_table_lookup(st->cells, (gpointer)(uintptr_t)idx);
            for (BloodVViewCell *c = head; c; c = c->next) {
                vview_collect_push(&col, c, (int64_t)idx);
            }
        }
    }

    if (col.count == 0) return;
    vview_state_ref(st);
    for (size_t i = 0; i < col.count; ++i) {
        BloodVViewCell *c = col.items[i].cell;
        vview_apply_matching(c, col.items[i].idx, kinds, slot_filter);
        vview_cell_unref(c);
    }
    if (col.heap) free(col.items);
    vview_state_unref(st);
}

BLOOD_COLD
static void vview_setup_cb(gpointer factory, gpointer list_item, gpointer user_data) {
    (void)factory;
    BloodVViewState *st = (BloodVViewState *)user_data;
    if (!st || !st->ui_xml) return;

    if (!st->single_select) {
        gtk_list_item_set_activatable(list_item, 0);
        gtk_list_item_set_selectable(list_item, 0);
    }

    gpointer builder = gtk_builder_new();
    if (!builder) return;
    BloodVViewGError *err = NULL;
    if (!gtk_builder_add_from_string(builder, st->ui_xml, (ptrdiff_t)st->ui_xml_len, &err)) {
        if (err) g_error_free(err);
        g_object_unref(builder);
        return;
    }
    if (err) g_error_free(err);

    gpointer root = gtk_builder_get_object(builder, st->root_id);
    if (!root) {
        g_object_unref(builder);
        return;
    }

    BloodVViewCell *c = (BloodVViewCell *)calloc(1, sizeof(*c) + st->bind_count * sizeof(gpointer));
    if (!c) {
        g_object_unref(builder);
        return;
    }
    c->st = vview_state_ref(st);
    c->bound_idx = -1;
    c->bind_count = st->bind_count;
    c->refs = 1;
    if (st->bind_count > 0) {
        for (size_t k = 0; k < st->bind_count; k++) {
            const BloodVViewBind *b = &st->binds[k];
            gpointer w = b->widget_id ? gtk_builder_get_object(builder, b->widget_id) : NULL;
            c->widgets[k] = w;
            if (b->kind == BLOOD_BIND_CLICK_ACTION && w != NULL) {
                BloodVViewActionCtx *actx = (BloodVViewActionCtx *)malloc(sizeof(BloodVViewActionCtx));
                if (actx) {
                    actx->cell = c;
                    actx->action_id = b->slot_or_bit;
                    (void)g_signal_connect_data(w, "clicked", (GCallback)on_vview_cell_action, actx, free_action_ctx, 0);
                }
            } else if (b->kind == BLOOD_BIND_HOVER_CLASS && w != NULL && b->extra_str != NULL) {
                gpointer tgt = b->target_id ? gtk_builder_get_object(builder, b->target_id) : w;
                if (tgt != NULL) {
                    BloodVViewHoverCtx *hctx = (BloodVViewHoverCtx *)malloc(sizeof(BloodVViewHoverCtx));
                    if (hctx) {
                        hctx->target = tgt;
                        hctx->css_class = vview_dup_bytes((const uint8_t *)b->extra_str, strlen(b->extra_str));
                        (void)g_signal_connect_data(w, "state-flags-changed", (GCallback)on_vview_hover_state, hctx, free_hover_ctx, 0);
                    }
                }
            }
        }
    }

    g_object_set_qdata_full(list_item, g_vview_cell_q, c, vview_cell_destroy);
    gtk_list_item_set_child(list_item, root);
    g_object_unref(builder);
}

static void vview_bind_cb(gpointer factory, gpointer list_item, gpointer user_data) {
    (void)factory;
    BloodVViewState *st = (BloodVViewState *)user_data;
    BloodVViewCell *c = (BloodVViewCell *)g_object_get_qdata(list_item, g_vview_cell_q);
    if (!st || !c) return;
    guint pos = gtk_list_item_get_position(list_item);
    if (pos >= st->len) return;
    vview_unlink_cell(c);
    if (!st->cells) {
        st->cells = g_hash_table_new(NULL, NULL);
        if (!st->cells) return;
    }
    gpointer key = (gpointer)(uintptr_t)pos;
    c->bound_idx = (int64_t)pos;
    c->next = (BloodVViewCell *)g_hash_table_lookup(st->cells, key);
    g_hash_table_insert(st->cells, key, c);
    vview_state_ref(st);
    c->refs++;
    vview_apply_matching(c, (int64_t)pos, UINT32_MAX, UINT32_MAX);
    vview_cell_unref(c);
    if (st->event_slot != 0u) {
        blood_gobj_push_event(29u, st->event_slot, (int64_t)pos, 0, NULL, 0);
    }
    vview_state_unref(st);
}

static void vview_unbind_cb(gpointer factory, gpointer list_item, gpointer user_data) {
    (void)factory;
    BloodVViewState *st = (BloodVViewState *)user_data;
    BloodVViewCell *c = (BloodVViewCell *)g_object_get_qdata(list_item, g_vview_cell_q);
    if (!st || !c) return;
    int64_t prev = c->bound_idx;
    vview_unlink_cell(c);
    vview_state_ref(st);
    c->refs++;
    // Clear texture paintables immediately so scrolled-off cells don't pin GPU textures.
    size_t n = c->bind_count < st->bind_count ? c->bind_count : st->bind_count;
    for (size_t k = 0; k < n; k++) {
        if (st->binds[k].kind == BLOOD_BIND_TEXTURE && c->widgets[k] != NULL) {
            gtk_picture_set_paintable(c->widgets[k], NULL);
        }
    }
    vview_cell_unref(c);
    if (prev >= 0 && st->event_slot != 0u) {
        blood_gobj_push_event(30u, st->event_slot, prev, 0, NULL, 0);
    }
    vview_state_unref(st);
}

static void vview_teardown_cb(gpointer factory, gpointer list_item, gpointer user_data) {
    (void)factory;
    (void)user_data;
    BloodVViewCell *c = (BloodVViewCell *)g_object_get_qdata(list_item, g_vview_cell_q);
    if (c) vview_unlink_cell(c);
    // Destroy child widgets & disconnect their signals BEFORE freeing BloodVViewCell.
    gtk_list_item_set_child(list_item, NULL);
    g_object_set_qdata_full(list_item, g_vview_cell_q, NULL, NULL);
}

static BloodVViewState *vview_get_state(uint64_t view_h) {
    if (!view_h || !g_vview_state_q) return NULL;
    return (BloodVViewState *)g_object_get_qdata((gpointer)(uintptr_t)view_h, g_vview_state_q);
}

// ---- Public FFI entrypoints ----
BLOOD_COLD
uint64_t blood_gtk_vview_new(
    int32_t is_grid,
    const uint8_t *ui_xml_ptr, size_t ui_xml_len,
    const uint8_t *root_id_ptr, size_t root_id_len,
    uint32_t event_slot,
    uint32_t min_cols,
    uint32_t max_cols,
    int32_t single_select
) {
    if (!ui_xml_ptr || ui_xml_len == 0 || !root_id_ptr || root_id_len == 0) return 0;

    char *xml = vview_dup_bytes(ui_xml_ptr, ui_xml_len);
    char *root_id = vview_dup_bytes(root_id_ptr, root_id_len);
    if (!xml || !root_id) {
        free(xml);
        free(root_id);
        return 0;
    }

    // Validate template upfront so bad XML or missing root_id returns 0 (GError) cleanly.
    gpointer probe = gtk_builder_new();
    if (!probe) {
        free(xml);
        free(root_id);
        return 0;
    }
    BloodVViewGError *err = NULL;
    gboolean ok = gtk_builder_add_from_string(probe, xml, (ptrdiff_t)ui_xml_len, &err);
    if (err) g_error_free(err);
    gpointer probe_root = ok ? gtk_builder_get_object(probe, root_id) : NULL;
    g_object_unref(probe);
    if (!ok || !probe_root) {
        free(xml);
        free(root_id);
        return 0;
    }

    if (!g_vview_state_q) g_vview_state_q = g_quark_from_static_string("blood-vview-state");
    if (!g_vview_cell_q) g_vview_cell_q = g_quark_from_static_string("blood-vview-cell");

    BloodVViewState *st = (BloodVViewState *)calloc(1, sizeof(BloodVViewState));
    if (!st) {
        free(xml);
        free(root_id);
        return 0;
    }
    st->refs = 1;
    st->event_slot = event_slot;
    st->single_select = single_select ? 1 : 0;
    st->ui_xml = xml;
    st->ui_xml_len = ui_xml_len;
    st->root_id = root_id;

    BloodSlotModel *model = (BloodSlotModel *)g_object_new(blood_slot_model_get_type(), NULL);
    if (!model) {
        vview_state_unref(st);
        return 0;
    }
    model->st = vview_state_ref(st);
    st->model = model;

    gpointer sel = single_select ? gtk_single_selection_new(model) : gtk_no_selection_new(model);
    gpointer factory = gtk_signal_list_item_factory_new();
    g_object_set_qdata_full(factory, g_vview_state_q, vview_state_ref(st), vview_state_unref);
    (void)g_signal_connect_data(factory, "setup", (GCallback)vview_setup_cb, st, NULL, 0);
    (void)g_signal_connect_data(factory, "bind", (GCallback)vview_bind_cb, st, NULL, 0);
    (void)g_signal_connect_data(factory, "unbind", (GCallback)vview_unbind_cb, st, NULL, 0);
    (void)g_signal_connect_data(factory, "teardown", (GCallback)vview_teardown_cb, st, NULL, 0);

    gpointer view = is_grid ? gtk_grid_view_new(sel, factory) : gtk_list_view_new(sel, factory);
    if (!view) {
        vview_state_unref(st);
        return 0;
    }
    if (is_grid) {
        if (min_cols > 0u) gtk_grid_view_set_min_columns(view, min_cols);
        if (max_cols > 0u) gtk_grid_view_set_max_columns(view, max_cols);
    }
    g_object_set_qdata_full(view, g_vview_state_q, st, vview_state_unref);
    return (uint64_t)(uintptr_t)view;
}

BLOOD_COLD
void blood_gtk_vview_add_bind(
    uint64_t view_h,
    uint32_t kind,
    const uint8_t *wid_ptr, size_t wid_len,
    const uint8_t *tid_ptr, size_t tid_len,
    const uint8_t *extra_ptr, size_t extra_len,
    uint32_t slot_or_bit,
    uint32_t param
) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || !wid_ptr || wid_len == 0) return;
    if (st->bind_count >= st->bind_cap) {
        size_t ncap = st->bind_cap ? st->bind_cap * 2u : 16u;
        BloodVViewBind *grown = (BloodVViewBind *)realloc(st->binds, ncap * sizeof(BloodVViewBind));
        if (!grown) return;
        st->binds = grown;
        st->bind_cap = ncap;
    }
    BloodVViewBind *b = &st->binds[st->bind_count++];
    b->kind = kind;
    b->slot_or_bit = slot_or_bit;
    b->param = param;
    b->widget_id = vview_dup_bytes(wid_ptr, wid_len);
    b->target_id = (tid_ptr && tid_len > 0) ? vview_dup_bytes(tid_ptr, tid_len) : NULL;
    b->extra_str = (extra_ptr && extra_len > 0) ? vview_dup_bytes(extra_ptr, extra_len) : NULL;
}

static inline void vview_mark_dirty(BloodVViewState *st, uint32_t begin, uint32_t end) {
    if (begin < st->dirty_begin) st->dirty_begin = begin;
    if (end > st->dirty_end) st->dirty_end = end;
}

void blood_gtk_vview_begin_batch(uint64_t view_h) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || st->batching) return;
    st->batching = true;
    st->batch_old_len = st->len;
    st->dirty_begin = UINT32_MAX;
    st->dirty_end = 0;
}

void blood_gtk_vview_end_batch(uint64_t view_h) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || !st->batching) return;
    vview_state_ref(st);
    st->batching = false;
    uint32_t old_len = st->batch_old_len;
    uint32_t dirty_begin = st->dirty_begin;
    uint32_t dirty_end = st->dirty_end;
    st->dirty_begin = UINT32_MAX;
    st->dirty_end = 0;
    // GTK may retain the same list item through items-changed, with no
    // bind callback. Refresh surviving cells before it binds any new ones.
    if (st->cells && dirty_begin < dirty_end) {
        vview_flush_range(st, dirty_begin, dirty_end, UINT32_MAX, UINT32_MAX);
    }
    if (st->model) {
        if (st->len < old_len) slot_model_drop_tail(st->model, st->len);
        if (old_len > 0u || st->len > 0u) {
            g_list_model_items_changed(st->model, 0u, old_len, st->len);
        }
    }
    vview_state_unref(st);
}

void blood_gtk_vview_set_len(uint64_t view_h, uint32_t new_len) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st) return;
    uint32_t old_len = st->len;
    if (new_len < old_len) {
        vview_truncate(st, new_len);
        if (st->batching) vview_mark_dirty(st, new_len, old_len);
    }
    st->len = new_len;
    if (!st->batching && st->model) {
        if (new_len < old_len) {
            slot_model_drop_tail(st->model, new_len);
            g_list_model_items_changed(st->model, new_len, old_len - new_len, 0u);
        } else if (new_len > old_len) {
            g_list_model_items_changed(st->model, old_len, 0u, new_len - old_len);
        }
    }
}

uint32_t blood_gtk_vview_len(uint64_t view_h) {
    BloodVViewState *st = vview_get_state(view_h);
    return st ? st->len : 0u;
}

static void vview_refresh_visible(BloodVViewState *st, uint32_t idx, uint32_t kinds, uint32_t slot_filter) {
    if (!st->cells) return;
    if (st->batching) {
        vview_mark_dirty(st, idx, idx + 1u);
        return;
    }
    BloodVViewCell *head = (BloodVViewCell *)g_hash_table_lookup(st->cells, (gpointer)(uintptr_t)idx);
    if (!head) return;
    if (!head->next) {
        vview_state_ref(st);
        head->refs++;
        vview_apply_matching(head, (int64_t)idx, kinds, slot_filter);
        vview_cell_unref(head);
        vview_state_unref(st);
        return;
    }
    vview_flush_range(st, idx, idx + 1u, kinds, slot_filter);
}

void blood_gtk_vview_set_text(uint64_t view_h, uint32_t idx, uint32_t slot, const uint8_t *ptr, size_t len) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len || slot >= BLOOD_VVIEW_MAX_TEXTS) return;
    BloodVViewColumn *col = &st->columns[COL_TEXT + slot];
    size_t page = (size_t)(idx >> TEXT_PAGE_SHIFT);
    unsigned row = idx & TEXT_PAGE_MASK;
    bool present = (ptr != NULL && len > 0u);
    BloodTextPage *tp = page < col->cap ? (BloodTextPage *)col->pages[page] : NULL;

    if (!present) {
        if (tp && tp->rows[row]) {
            vview_str_unref(tp->rows[row]);
            tp->rows[row] = NULL;
        }
        vview_refresh_visible(st, idx, BLOOD_VVIEW_TEXT_BIND_MASK, slot);
        return;
    }

    if (!tp) {
        tp = (BloodTextPage *)vview_new_page(col, page, sizeof(BloodTextPage));
        if (!tp) return;
    }

    BloodSharedStr *cur = tp->rows[row];
    if (cur && cur->len == len && memcmp(cur->data, ptr, len) == 0) {
        vview_refresh_visible(st, idx, BLOOD_VVIEW_TEXT_BIND_MASK, slot);
        return;
    }

    BloodSharedStr *next = vview_intern_str(st, ptr, len);
    if (!next) return;
    vview_str_unref(cur);
    tp->rows[row] = next;
    vview_refresh_visible(st, idx, BLOOD_VVIEW_TEXT_BIND_MASK, slot);
}

void blood_gtk_vview_set_texture(uint64_t view_h, uint32_t idx, uint32_t slot, uint64_t tex_h) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len || slot >= BLOOD_VVIEW_MAX_TEXTURES) return;
    gpointer next = (gpointer)(uintptr_t)tex_h;
    BloodVViewValue *v = vview_slot(st, idx, COL_TEXTURE + slot, next != NULL);
    if (v && v->texture != next) {
        gpointer old = v->texture;
        v->texture = next ? g_object_ref(next) : NULL;
        if (old) g_object_unref(old);
    }
    vview_refresh_visible(st, idx, 1u << BLOOD_BIND_TEXTURE, slot);
}

void blood_gtk_vview_set_float(uint64_t view_h, uint32_t idx, uint32_t slot, double value) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len || slot >= BLOOD_VVIEW_MAX_FLOATS) return;
    BloodVViewValue *v = vview_slot(st, idx, COL_FLOAT + slot, value != 0.0);
    if (v) v->number = value;
    vview_refresh_visible(st, idx, 1u << BLOOD_BIND_FRACTION, slot);
}

void blood_gtk_vview_set_flags(uint64_t view_h, uint32_t idx, uint64_t flags) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len) return;
    BloodVViewValue *v = vview_slot(st, idx, COL_FLAGS, flags != 0u);
    if (v) v->flags = flags;
    vview_refresh_visible(st, idx, BLOOD_VVIEW_FLAG_BIND_MASK, UINT32_MAX);
}

void blood_gtk_vview_set_flag_bit(uint64_t view_h, uint32_t idx, uint32_t bit, int32_t on) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len || bit >= 64u) return;
    BloodVViewValue *v = vview_slot(st, idx, COL_FLAGS, on != 0);
    if (v) {
        if (on) v->flags |= (1ULL << bit);
        else v->flags &= ~(1ULL << bit);
    }
    vview_refresh_visible(st, idx, BLOOD_VVIEW_FLAG_BIND_MASK, bit);
}

static bool vview_chunk_is_zero(const void *src, uint32_t n, uint32_t col) {
    if (col == COL_FLAGS) {
        const uint64_t *p = (const uint64_t *)src;
        for (uint32_t i = 0; i < n; ++i) {
            if (p[i] != 0u) return false;
        }
    } else {
        const double *p = (const double *)src;
        for (uint32_t i = 0; i < n; ++i) {
            if (p[i] != 0.0) return false;
        }
    }
    return true;
}

// Copy a numeric or flag slice one page at a time, preserving sparse semantics
// by skipping page allocation for all-zero slices on unallocated pages.
_Static_assert(sizeof(BloodVViewValue) == sizeof(double) && sizeof(double) == sizeof(uint64_t),
               "numeric column ABI mismatch");
static uint32_t vview_write_range(uint64_t view_h, uint32_t start, uint32_t col,
                                  const void *values, size_t count) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || !values || start >= st->len || count == 0u) return 0;
    uint32_t limit = st->len - start;
    if (count < (size_t)limit) limit = (uint32_t)count;
    uint32_t done = 0;
    while (done < limit) {
        uint32_t idx = start + done;
        uint32_t n = VAL_PAGE_ROWS - (idx & VAL_PAGE_MASK);
        if (n > limit - done) n = limit - done;
        const uint8_t *src = (const uint8_t *)values + (size_t)done * sizeof(BloodVViewValue);
        BloodVViewValue *out = vview_slot(st, idx, col, false);
        if (!out) {
            if (vview_chunk_is_zero(src, n, col)) {
                done += n;
                continue;
            }
            out = vview_slot(st, idx, col, true);
            if (!out) break;
        }
        memcpy(out, src, (size_t)n * sizeof(BloodVViewValue));
        done += n;
    }
    if (done > 0u) {
        if (st->batching) {
            vview_mark_dirty(st, start, start + done);
        } else if (st->cells) {
            uint32_t kinds = col == COL_FLAGS ? BLOOD_VVIEW_FLAG_BIND_MASK : (1u << BLOOD_BIND_FRACTION);
            uint32_t slot = col == COL_FLAGS ? UINT32_MAX : (col - COL_FLOAT);
            vview_flush_range(st, start, start + done, kinds, slot);
        }
    }
    return done;
}

uint32_t blood_gtk_vview_set_floats(uint64_t view_h, uint32_t start, uint32_t slot,
                                    const double *values, size_t count) {
    if (slot >= BLOOD_VVIEW_MAX_FLOATS) return 0;
    return vview_write_range(view_h, start, COL_FLOAT + slot, values, count);
}

uint32_t blood_gtk_vview_set_flags_range(uint64_t view_h, uint32_t start,
                                         const uint64_t *flags, size_t count) {
    return vview_write_range(view_h, start, COL_FLAGS, flags, count);
}
