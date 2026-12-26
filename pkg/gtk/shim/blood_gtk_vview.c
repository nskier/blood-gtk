// Headerless C23 shim for generic template-and-slot virtualized GtkListView & GtkGridView (gtk.VirtualView).
// Lets pure-Blood apps build arbitrarily rich recycled cards/rows (posters, labels, progress bars,
// icons, badges, hover classes, per-cell action buttons) from standard .ui XML with zero app-side C,
// zero scroll flicker, O(1) incremental live updates, and zero allow_callbacks.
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

    BLOOD_VVIEW_LIVE_EMPTY = 0xFFFFFFFFu,
    BLOOD_VVIEW_LIVE_TOMB  = 0xFFFFFFFEu,
};

typedef struct {
    uint32_t kind;
    uint32_t slot_or_bit;
    uint32_t param;
    char *widget_id;
    char *target_id;
    char *extra_str;
} BloodVViewBind;

typedef struct {
    char *texts[BLOOD_VVIEW_MAX_TEXTS];
    gpointer textures[BLOOD_VVIEW_MAX_TEXTURES];
    double floats[BLOOD_VVIEW_MAX_FLOATS];
    uint64_t flags;
} BloodVViewItem;

typedef struct BloodVViewState BloodVViewState;

typedef struct {
    BloodVViewState *st;
    gpointer *widgets;
    gpointer *targets;
    size_t bind_count;
    int64_t bound_idx;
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

    BloodVViewItem *items;
    uint32_t len;
    uint32_t cap;

    bool batching;
    uint32_t batch_old_len;

    BloodVViewCell **cells;
    size_t cell_count;
    size_t cell_cap;
};

static GQuark g_vview_state_q = 0;
static GQuark g_vview_cell_q = 0;
static GObjectFinalizeFunc g_slot_model_parent_finalize = NULL;

static char *vview_dup_bytes(const uint8_t *ptr, size_t len) {
    char *s = (char *)malloc(len + 1u);
    if (!s) return NULL;
    if (len > 0 && ptr != NULL) {
        memcpy(s, ptr, len);
        for (size_t i = 0; i < len; i++) {
            if (s[i] == '\0') s[i] = ' ';
        }
    }
    s[len] = '\0';
    return s;
}

static void vview_item_clear(BloodVViewItem *it) {
    for (uint32_t i = 0; i < BLOOD_VVIEW_MAX_TEXTS; i++) {
        free(it->texts[i]);
        it->texts[i] = NULL;
    }
    for (uint32_t i = 0; i < BLOOD_VVIEW_MAX_TEXTURES; i++) {
        if (it->textures[i]) {
            g_object_unref(it->textures[i]);
            it->textures[i] = NULL;
        }
    }
    for (uint32_t i = 0; i < BLOOD_VVIEW_MAX_FLOATS; i++) {
        it->floats[i] = 0.0;
    }
    it->flags = 0;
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

    for (uint32_t i = 0; i < st->len; i++) {
        vview_item_clear(&st->items[i]);
    }
    free(st->items);
    for (size_t i = 0; i < st->bind_count; i++) {
        free(st->binds[i].widget_id);
        free(st->binds[i].target_id);
        free(st->binds[i].extra_str);
    }
    free(st->binds);
    free(st->cells);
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

static void vview_apply_one_bind(BloodVViewCell *c, size_t k, const BloodVViewBind *b, const BloodVViewItem *it) {
    gpointer w = c->widgets[k];
    if (!w) return;
    switch (b->kind) {
        case BLOOD_BIND_TEXT: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_TEXTS) break;
            const char *txt = it->texts[b->slot_or_bit];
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
            const char *txt = it->texts[b->slot_or_bit];
            gtk_widget_set_tooltip_text(w, (txt && txt[0] != '\0') ? txt : NULL);
            break;
        }
        case BLOOD_BIND_TEXTURE: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_TEXTURES) break;
            gtk_picture_set_paintable(w, it->textures[b->slot_or_bit]);
            break;
        }
        case BLOOD_BIND_ICON: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_TEXTS) break;
            const char *icon = it->texts[b->slot_or_bit];
            gtk_image_set_from_icon_name(w, (icon && icon[0] != '\0') ? icon : NULL);
            break;
        }
        case BLOOD_BIND_FRACTION: {
            if (b->slot_or_bit >= BLOOD_VVIEW_MAX_FLOATS) break;
            double v = it->floats[b->slot_or_bit];
            if (v < 0.0) v = 0.0;
            if (v > 1.0) v = 1.0;
            gtk_progress_bar_set_fraction(w, v);
            if (b->param != 0u) gtk_widget_set_visible(w, v > 0.0 ? 1 : 0);
            break;
        }
        case BLOOD_BIND_VISIBLE: {
            if (b->slot_or_bit >= 64u) break;
            bool on = ((it->flags >> b->slot_or_bit) & 1ULL) != 0ULL;
            if (b->param != 0u) on = !on;
            gtk_widget_set_visible(w, on ? 1 : 0);
            break;
        }
        case BLOOD_BIND_CSS_CLASS: {
            if (b->slot_or_bit >= 64u || !b->extra_str) break;
            bool on = ((it->flags >> b->slot_or_bit) & 1ULL) != 0ULL;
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

static void vview_apply_all(BloodVViewCell *c, const BloodVViewItem *it) {
    BloodVViewState *st = c->st;
    size_t n = c->bind_count < st->bind_count ? c->bind_count : st->bind_count;
    for (size_t k = 0; k < n; k++) {
        vview_apply_one_bind(c, k, &st->binds[k], it);
    }
}

static void vview_cell_destroy(gpointer data) {
    BloodVViewCell *c = (BloodVViewCell *)data;
    if (!c) return;
    BloodVViewState *st = c->st;
    if (st) {
        for (size_t i = 0; i < st->cell_count; i++) {
            if (st->cells[i] == c) {
                st->cells[i] = st->cells[st->cell_count - 1u];
                st->cell_count--;
                break;
            }
        }
    }
    free(c->widgets);
    free(c->targets);
    free(c);
}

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

    BloodVViewCell *c = (BloodVViewCell *)calloc(1, sizeof(BloodVViewCell));
    if (!c) {
        g_object_unref(builder);
        return;
    }
    c->st = st;
    c->bound_idx = -1;
    c->bind_count = st->bind_count;
    if (st->bind_count > 0) {
        c->widgets = (gpointer *)calloc(st->bind_count, sizeof(gpointer));
        c->targets = (gpointer *)calloc(st->bind_count, sizeof(gpointer));
        if (!c->widgets || !c->targets) {
            free(c->widgets);
            free(c->targets);
            free(c);
            g_object_unref(builder);
            return;
        }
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
                c->targets[k] = tgt;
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

    if (st->cell_count >= st->cell_cap) {
        size_t ncap = st->cell_cap ? st->cell_cap * 2u : 32u;
        BloodVViewCell **grown = (BloodVViewCell **)realloc(st->cells, ncap * sizeof(BloodVViewCell *));
        if (grown) {
            st->cells = grown;
            st->cell_cap = ncap;
        }
    }
    if (st->cell_count < st->cell_cap) {
        st->cells[st->cell_count++] = c;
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
    c->bound_idx = (int64_t)pos;
    vview_apply_all(c, &st->items[pos]);
    if (st->event_slot != 0u) {
        blood_gobj_push_event(29u, st->event_slot, (int64_t)pos, 0, NULL, 0);
    }
}

static void vview_unbind_cb(gpointer factory, gpointer list_item, gpointer user_data) {
    (void)factory;
    BloodVViewState *st = (BloodVViewState *)user_data;
    BloodVViewCell *c = (BloodVViewCell *)g_object_get_qdata(list_item, g_vview_cell_q);
    if (!st || !c) return;
    int64_t prev = c->bound_idx;
    c->bound_idx = -1;
    // Clear texture paintables immediately so scrolled-off cells don't pin GPU textures.
    size_t n = c->bind_count < st->bind_count ? c->bind_count : st->bind_count;
    for (size_t k = 0; k < n; k++) {
        if (st->binds[k].kind == BLOOD_BIND_TEXTURE && c->widgets[k] != NULL) {
            gtk_picture_set_paintable(c->widgets[k], NULL);
        }
    }
    if (prev >= 0 && st->event_slot != 0u) {
        blood_gobj_push_event(30u, st->event_slot, prev, 0, NULL, 0);
    }
}

static void vview_teardown_cb(gpointer factory, gpointer list_item, gpointer user_data) {
    (void)factory;
    (void)user_data;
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

void blood_gtk_vview_begin_batch(uint64_t view_h) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || st->batching) return;
    st->batching = true;
    st->batch_old_len = st->len;
}

void blood_gtk_vview_end_batch(uint64_t view_h) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || !st->batching) return;
    st->batching = false;
    uint32_t old_len = st->batch_old_len;
    if (st->model) {
        if (st->len < old_len) slot_model_drop_tail(st->model, st->len);
        if (old_len > 0u || st->len > 0u) {
            g_list_model_items_changed(st->model, 0u, old_len, st->len);
        }
    }
}

void blood_gtk_vview_set_len(uint64_t view_h, uint32_t new_len) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st) return;
    uint32_t old_len = st->len;
    if (new_len < old_len) {
        for (uint32_t i = new_len; i < old_len; i++) {
            vview_item_clear(&st->items[i]);
        }
    } else if (new_len > st->cap) {
        uint32_t ncap = st->cap ? st->cap : 64u;
        while (ncap < new_len) {
            if (ncap > UINT32_MAX / 2u) { ncap = new_len; break; }
            ncap *= 2u;
        }
        BloodVViewItem *grown = (BloodVViewItem *)realloc(st->items, (size_t)ncap * sizeof(BloodVViewItem));
        if (!grown) return;
        st->items = grown;
        st->cap = ncap;
    }
    if (new_len > old_len) {
        memset(&st->items[old_len], 0, (size_t)(new_len - old_len) * sizeof(BloodVViewItem));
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

static void vview_refresh_visible(BloodVViewState *st, uint32_t idx, uint32_t kind_a, uint32_t kind_b, uint32_t slot_filter) {
    if (st->batching || st->cell_count == 0) return;
    const BloodVViewItem *it = &st->items[idx];
    for (size_t ci = 0; ci < st->cell_count; ci++) {
        BloodVViewCell *c = st->cells[ci];
        if (!c || c->bound_idx != (int64_t)idx) continue;
        size_t n = c->bind_count < st->bind_count ? c->bind_count : st->bind_count;
        for (size_t k = 0; k < n; k++) {
            const BloodVViewBind *b = &st->binds[k];
            if ((b->kind == kind_a || b->kind == kind_b) &&
                (slot_filter == UINT32_MAX || b->slot_or_bit == slot_filter)) {
                vview_apply_one_bind(c, k, b, it);
            }
        }
    }
}

void blood_gtk_vview_set_text(uint64_t view_h, uint32_t idx, uint32_t slot, const uint8_t *ptr, size_t len) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len || slot >= BLOOD_VVIEW_MAX_TEXTS) return;
    free(st->items[idx].texts[slot]);
    st->items[idx].texts[slot] = (ptr && len > 0) ? vview_dup_bytes(ptr, len) : NULL;
    // Refresh TEXT, TOOLTIP, and ICON bindings reading this text slot.
    if (!st->batching && st->cell_count > 0) {
        const BloodVViewItem *it = &st->items[idx];
        for (size_t ci = 0; ci < st->cell_count; ci++) {
            BloodVViewCell *c = st->cells[ci];
            if (!c || c->bound_idx != (int64_t)idx) continue;
            size_t n = c->bind_count < st->bind_count ? c->bind_count : st->bind_count;
            for (size_t k = 0; k < n; k++) {
                const BloodVViewBind *b = &st->binds[k];
                if ((b->kind == BLOOD_BIND_TEXT || b->kind == BLOOD_BIND_TOOLTIP || b->kind == BLOOD_BIND_ICON) &&
                    b->slot_or_bit == slot) {
                    vview_apply_one_bind(c, k, b, it);
                }
            }
        }
    }
}

void blood_gtk_vview_set_texture(uint64_t view_h, uint32_t idx, uint32_t slot, uint64_t tex_h) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len || slot >= BLOOD_VVIEW_MAX_TEXTURES) return;
    gpointer next = (gpointer)(uintptr_t)tex_h;
    if (next) (void)g_object_ref(next);
    if (st->items[idx].textures[slot]) {
        g_object_unref(st->items[idx].textures[slot]);
    }
    st->items[idx].textures[slot] = next;
    vview_refresh_visible(st, idx, BLOOD_BIND_TEXTURE, 0u, slot);
}

void blood_gtk_vview_set_float(uint64_t view_h, uint32_t idx, uint32_t slot, double value) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len || slot >= BLOOD_VVIEW_MAX_FLOATS) return;
    st->items[idx].floats[slot] = value;
    vview_refresh_visible(st, idx, BLOOD_BIND_FRACTION, 0u, slot);
}

void blood_gtk_vview_set_flags(uint64_t view_h, uint32_t idx, uint64_t flags) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len) return;
    st->items[idx].flags = flags;
    vview_refresh_visible(st, idx, BLOOD_BIND_VISIBLE, BLOOD_BIND_CSS_CLASS, UINT32_MAX);
}

void blood_gtk_vview_set_flag_bit(uint64_t view_h, uint32_t idx, uint32_t bit, int32_t on) {
    BloodVViewState *st = vview_get_state(view_h);
    if (!st || idx >= st->len || bit >= 64u) return;
    if (on) {
        st->items[idx].flags |= (1ULL << bit);
    } else {
        st->items[idx].flags &= ~(1ULL << bit);
    }
    vview_refresh_visible(st, idx, BLOOD_BIND_VISIBLE, BLOOD_BIND_CSS_CLASS, bit);
}
