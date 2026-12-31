// Headerless C23 shim for GPU-accelerated GSK command-buffer GdkPaintable (gtk.Scene).
// Allows pure-Blood apps to render backdrops, gradients, textures, clips, blurs, and borders
// directly inside GTK4's GPU GtkSnapshot pipeline with zero app-side C and zero allow_callbacks.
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
typedef uint64_t GType;
typedef void *gpointer;
typedef void (*GClassInitFunc)(gpointer g_class, gpointer class_data);
typedef void (*GInstanceInitFunc)(gpointer instance, gpointer g_class);
typedef void (*GInterfaceInitFunc)(gpointer g_iface, gpointer iface_data);

typedef struct {
    GType g_type;
    GType g_instance_type;
} BloodTypeInterface;

typedef struct {
    uint8_t opaque[24];
} BloodGObject;

typedef struct {
    uint8_t head[40];
    void (*dispose)(gpointer obj);
    void (*finalize)(gpointer obj);
    uint8_t tail[80];
} BloodGObjectClass;

typedef struct {
    GInterfaceInitFunc interface_init;
    void (*interface_finalize)(gpointer g_iface, gpointer iface_data);
    gpointer interface_data;
} BloodGInterfaceInfo;

typedef struct {
    float r, g, b, a;
} BloodGdkRGBA;

typedef struct {
    float x, y;
} BloodPoint;

typedef struct {
    float width, height;
} BloodSize;

typedef struct {
    BloodPoint origin;
    BloodSize size;
} BloodRect;

typedef struct {
    float offset;
    BloodGdkRGBA color;
} BloodGskColorStop;

typedef struct {
    BloodRect bounds;
    BloodSize corner[4];
} BloodGskRoundedRect;

typedef struct {
    BloodTypeInterface g_iface;
    void (*snapshot)(gpointer paintable, gpointer snapshot, double width, double height);
    gpointer (*get_current_image)(gpointer paintable);
    guint (*get_flags)(gpointer paintable);
    gint (*get_intrinsic_width)(gpointer paintable);
    gint (*get_intrinsic_height)(gpointer paintable);
    double (*get_intrinsic_aspect_ratio)(gpointer paintable);
} BloodGdkPaintableInterface;

extern gpointer g_object_ref(gpointer obj);
extern void g_object_unref(gpointer obj);
extern gpointer g_object_new(GType object_type, const char *first_property_name, ...);
extern GType g_type_register_static_simple(
    GType parent_type,
    const char *type_name,
    guint class_size,
    GClassInitFunc class_init,
    guint instance_size,
    GInstanceInitFunc instance_init,
    int flags
);
extern void g_type_add_interface_static(GType instance_type, GType interface_type, const BloodGInterfaceInfo *info);
extern gpointer g_type_class_peek_parent(gpointer g_class);

extern GType gdk_paintable_get_type(void);
extern void gdk_paintable_snapshot(gpointer paintable, gpointer snapshot, double width, double height);
extern void gdk_paintable_invalidate_contents(gpointer paintable);
extern void gdk_paintable_invalidate_size(gpointer paintable);

extern gpointer gtk_snapshot_new(void);
extern gpointer gtk_snapshot_free_to_node(gpointer snap);
extern void gtk_snapshot_append_node(gpointer snap, gpointer node);
extern void gsk_render_node_unref(gpointer node);
extern void gtk_snapshot_append_color(gpointer snap, const BloodGdkRGBA *color, const BloodRect *bounds);
extern void gtk_snapshot_append_texture(gpointer snap, gpointer texture, const BloodRect *bounds);
extern void gtk_snapshot_append_linear_gradient(
    gpointer snap,
    const BloodRect *bounds,
    const BloodPoint *start_point,
    const BloodPoint *end_point,
    const BloodGskColorStop *stops,
    size_t n_stops
);
extern void gtk_snapshot_append_radial_gradient(
    gpointer snap,
    const BloodRect *bounds,
    const BloodPoint *center,
    float hradius,
    float vradius,
    float start,
    float end,
    const BloodGskColorStop *stops,
    size_t n_stops
);
extern void gtk_snapshot_append_border(
    gpointer snap,
    const BloodGskRoundedRect *outline,
    const float border_width[4],
    const BloodGdkRGBA border_color[4]
);
extern void gtk_snapshot_push_clip(gpointer snap, const BloodRect *bounds);
extern void gtk_snapshot_push_rounded_clip(gpointer snap, const BloodGskRoundedRect *bounds);
extern void gtk_snapshot_push_opacity(gpointer snap, double opacity);
extern void gtk_snapshot_push_blur(gpointer snap, double radius);
extern void gtk_snapshot_pop(gpointer snap);
extern void gtk_snapshot_save(gpointer snap);
extern void gtk_snapshot_restore(gpointer snap);
extern void gtk_snapshot_translate(gpointer snap, const BloodPoint *point);
extern void gtk_snapshot_scale(gpointer snap, float factor_x, float factor_y);

enum {
    BLOOD_SCENE_COLOR = 0u,
    BLOOD_SCENE_TEXTURE = 1u,
    BLOOD_SCENE_PAINTABLE = 2u,
    BLOOD_SCENE_LINEAR_GRADIENT = 3u,
    BLOOD_SCENE_RADIAL_GRADIENT = 4u,
    BLOOD_SCENE_BORDER = 5u,
    BLOOD_SCENE_PUSH_CLIP = 6u,
    BLOOD_SCENE_PUSH_ROUNDED_CLIP = 7u,
    BLOOD_SCENE_PUSH_OPACITY = 8u,
    BLOOD_SCENE_PUSH_BLUR = 9u,
    BLOOD_SCENE_POP = 10u,
    BLOOD_SCENE_SAVE = 11u,
    BLOOD_SCENE_RESTORE = 12u,
    BLOOD_SCENE_TRANSLATE = 13u,
    BLOOD_SCENE_SCALE = 14u,
};

typedef struct {
    uint64_t handle;
    uint32_t kind;
    uint16_t stop_off;
    uint16_t stop_len;
    float x;
    float y;
    float w;
    float h;
    float p0;
    float p1;
    float p2;
    float p3;
    float r;
    float g;
    float b;
    float a;
} BloodSceneCmd;

_Static_assert(sizeof(BloodSceneCmd) == 64, "BloodSceneCmd ABI size mismatch");
_Static_assert(sizeof(BloodGskColorStop) == 20, "BloodGskColorStop ABI size mismatch");
_Static_assert(sizeof(BloodGskRoundedRect) == 48, "BloodGskRoundedRect ABI size mismatch");
_Static_assert(sizeof(BloodGdkPaintableInterface) == 64, "BloodGdkPaintableInterface ABI size mismatch");

typedef struct {
    BloodGObject parent_instance;
    BloodSceneCmd *cmds;
    size_t cmd_count;
    size_t cmd_cap;
    BloodGskColorStop *stops;
    size_t stop_count;
    size_t stop_cap;
    int32_t intrinsic_w;
    int32_t intrinsic_h;
    int32_t last_w;
    int32_t last_h;
    uint32_t resize_slot;
    bool replayed;
    bool has_paintables;
    gpointer cached_node;
} BloodScenePaintable;

static BloodGObjectClass *g_scene_parent_class = NULL;

static void scene_unref_handles(const BloodSceneCmd *cmds, size_t n) {
    for (size_t i = 0; i < n; i++) {
        uint32_t k = cmds[i].kind;
        if ((k == BLOOD_SCENE_TEXTURE || k == BLOOD_SCENE_PAINTABLE) && cmds[i].handle != 0) {
            g_object_unref((gpointer)(uintptr_t)cmds[i].handle);
        }
    }
}

static void scene_make_rounded_rect(BloodGskRoundedRect *out, float x, float y, float w, float h, float r0, float r1, float r2, float r3) {
    if (r0 < 0.0f) r0 = 0.0f;
    if (r1 < 0.0f) r1 = 0.0f;
    if (r2 < 0.0f) r2 = 0.0f;
    if (r3 < 0.0f) r3 = 0.0f;
    out->bounds.origin.x = x;
    out->bounds.origin.y = y;
    out->bounds.size.width = w;
    out->bounds.size.height = h;
    out->corner[0].width = r0; out->corner[0].height = r0;
    out->corner[1].width = r1; out->corner[1].height = r1;
    out->corner[2].width = r2; out->corner[2].height = r2;
    out->corner[3].width = r3; out->corner[3].height = r3;
}

static void scene_replay(const BloodScenePaintable *self, gpointer snap) {
    if (self->cmd_count == 0u || !self->cmds) return;

    enum { BLOOD_SCENE_MAX_STACK = 64 };
    uint8_t stack_kind[BLOOD_SCENE_MAX_STACK]; // 0 = push_*, 1 = save
    int sp = 0;
    const BloodSceneCmd *cmds = self->cmds;
    size_t n = self->cmd_count;
    const BloodGskColorStop *stops = self->stops;
    size_t stop_total = self->stop_count;

    for (size_t i = 0; i < n; i++) {
        const BloodSceneCmd *c = &cmds[i];
        switch (c->kind) {
            case BLOOD_SCENE_COLOR: {
                if (c->w <= 0.0f || c->h <= 0.0f) break;
                BloodGdkRGBA col = { c->r, c->g, c->b, c->a };
                BloodRect rect = { { c->x, c->y }, { c->w, c->h } };
                gtk_snapshot_append_color(snap, &col, &rect);
                break;
            }
            case BLOOD_SCENE_TEXTURE: {
                if (!c->handle || c->w <= 0.0f || c->h <= 0.0f) break;
                BloodRect rect = { { c->x, c->y }, { c->w, c->h } };
                gtk_snapshot_append_texture(snap, (gpointer)(uintptr_t)c->handle, &rect);
                break;
            }
            case BLOOD_SCENE_PAINTABLE: {
                if (!c->handle || c->w <= 0.0f || c->h <= 0.0f) break;
                gtk_snapshot_save(snap);
                BloodPoint pt = { c->x, c->y };
                gtk_snapshot_translate(snap, &pt);
                gdk_paintable_snapshot((gpointer)(uintptr_t)c->handle, snap, (double)c->w, (double)c->h);
                gtk_snapshot_restore(snap);
                break;
            }
            case BLOOD_SCENE_LINEAR_GRADIENT: {
                if (c->w <= 0.0f || c->h <= 0.0f) break;
                if (c->stop_len < 2u || (size_t)c->stop_off > stop_total || (size_t)c->stop_len > stop_total - (size_t)c->stop_off) break;
                BloodRect rect = { { c->x, c->y }, { c->w, c->h } };
                BloodPoint p0 = { c->p0, c->p1 };
                BloodPoint p1 = { c->p2, c->p3 };
                gtk_snapshot_append_linear_gradient(snap, &rect, &p0, &p1, stops + c->stop_off, (size_t)c->stop_len);
                break;
            }
            case BLOOD_SCENE_RADIAL_GRADIENT: {
                if (c->w <= 0.0f || c->h <= 0.0f || c->p2 <= 0.0f || c->p3 <= 0.0f) break;
                if (c->stop_len < 2u || (size_t)c->stop_off > stop_total || (size_t)c->stop_len > stop_total - (size_t)c->stop_off) break;
                BloodRect rect = { { c->x, c->y }, { c->w, c->h } };
                BloodPoint center = { c->p0, c->p1 };
                gtk_snapshot_append_radial_gradient(
                    snap, &rect, &center, c->p2, c->p3, c->r, c->g, stops + c->stop_off, (size_t)c->stop_len
                );
                break;
            }
            case BLOOD_SCENE_BORDER: {
                if (c->w <= 0.0f || c->h <= 0.0f || c->p1 <= 0.0f) break;
                BloodGskRoundedRect rr;
                scene_make_rounded_rect(&rr, c->x, c->y, c->w, c->h, c->p0, c->p0, c->p0, c->p0);
                float bw[4] = { c->p1, c->p1, c->p1, c->p1 };
                BloodGdkRGBA col = { c->r, c->g, c->b, c->a };
                BloodGdkRGBA cols[4] = { col, col, col, col };
                gtk_snapshot_append_border(snap, &rr, bw, cols);
                break;
            }
            case BLOOD_SCENE_PUSH_CLIP: {
                if (sp >= BLOOD_SCENE_MAX_STACK) break;
                BloodRect rect = { { c->x, c->y }, { c->w > 0.0f ? c->w : 0.0f, c->h > 0.0f ? c->h : 0.0f } };
                gtk_snapshot_push_clip(snap, &rect);
                stack_kind[sp++] = 0u;
                break;
            }
            case BLOOD_SCENE_PUSH_ROUNDED_CLIP: {
                if (sp >= BLOOD_SCENE_MAX_STACK) break;
                BloodGskRoundedRect rr;
                scene_make_rounded_rect(
                    &rr, c->x, c->y,
                    c->w > 0.0f ? c->w : 0.0f,
                    c->h > 0.0f ? c->h : 0.0f,
                    c->p0, c->p1, c->p2, c->p3
                );
                gtk_snapshot_push_rounded_clip(snap, &rr);
                stack_kind[sp++] = 0u;
                break;
            }
            case BLOOD_SCENE_PUSH_OPACITY: {
                if (sp >= BLOOD_SCENE_MAX_STACK) break;
                double op = (double)c->p0;
                if (op < 0.0) op = 0.0;
                if (op > 1.0) op = 1.0;
                gtk_snapshot_push_opacity(snap, op);
                stack_kind[sp++] = 0u;
                break;
            }
            case BLOOD_SCENE_PUSH_BLUR: {
                if (sp >= BLOOD_SCENE_MAX_STACK) break;
                double rad = (double)c->p0;
                if (rad < 0.0) rad = 0.0;
                gtk_snapshot_push_blur(snap, rad);
                stack_kind[sp++] = 0u;
                break;
            }
            case BLOOD_SCENE_POP: {
                if (sp > 0 && stack_kind[sp - 1] == 0u) {
                    gtk_snapshot_pop(snap);
                    sp--;
                }
                break;
            }
            case BLOOD_SCENE_SAVE: {
                if (sp >= BLOOD_SCENE_MAX_STACK) break;
                gtk_snapshot_save(snap);
                stack_kind[sp++] = 1u;
                break;
            }
            case BLOOD_SCENE_RESTORE: {
                if (sp > 0 && stack_kind[sp - 1] == 1u) {
                    gtk_snapshot_restore(snap);
                    sp--;
                }
                break;
            }
            case BLOOD_SCENE_TRANSLATE: {
                BloodPoint pt = { c->x, c->y };
                gtk_snapshot_translate(snap, &pt);
                break;
            }
            case BLOOD_SCENE_SCALE: {
                gtk_snapshot_scale(snap, c->p0, c->p1);
                break;
            }
            default:
                break;
        }
    }

    while (sp > 0) {
        if (stack_kind[--sp] == 1u) {
            gtk_snapshot_restore(snap);
        } else {
            gtk_snapshot_pop(snap);
        }
    }
}

static void scene_snapshot(gpointer paintable, gpointer snap, double width, double height) {
    BloodScenePaintable *self = (BloodScenePaintable *)paintable;
    if (!self || width <= 0.0 || height <= 0.0) return;

    int32_t iw = (int32_t)(width + 0.5);
    int32_t ih = (int32_t)(height + 0.5);
    if (self->resize_slot != 0u && (iw != self->last_w || ih != self->last_h)) {
        self->last_w = iw;
        self->last_h = ih;
        blood_gobj_push_event(24u, self->resize_slot, (int64_t)iw, (int64_t)ih, NULL, 0);
    }

    if (self->cached_node) {
        gtk_snapshot_append_node(snap, self->cached_node);
        return;
    }
    if (self->cmd_count == 0u || !self->cmds) return;

    // Lazily retain an immutable GskRenderNode on repeated paints of unchanged static scenes.
    // Scenes containing nested GdkPaintable commands bypass caching because nested paintables
    // can invalidate and repaint independently of parent submissions.
    if (self->replayed && !self->has_paintables) {
        gpointer local = gtk_snapshot_new();
        scene_replay(self, local);
        gpointer node = gtk_snapshot_free_to_node(local);
        if (node) {
            self->cached_node = node;
            gtk_snapshot_append_node(snap, self->cached_node);
        }
    } else {
        scene_replay(self, snap);
        self->replayed = true;
    }
}

static guint scene_get_flags(gpointer p) { (void)p; return 0u; }

static gint scene_get_intrinsic_width(gpointer p) {
    BloodScenePaintable *self = (BloodScenePaintable *)p;
    return self ? self->intrinsic_w : 0;
}

static gint scene_get_intrinsic_height(gpointer p) {
    BloodScenePaintable *self = (BloodScenePaintable *)p;
    return self ? self->intrinsic_h : 0;
}

static double scene_get_intrinsic_aspect_ratio(gpointer p) {
    BloodScenePaintable *self = (BloodScenePaintable *)p;
    if (!self || self->intrinsic_w <= 0 || self->intrinsic_h <= 0) return 0.0;
    return (double)self->intrinsic_w / (double)self->intrinsic_h;
}

BLOOD_COLD
static void scene_paintable_iface_init(gpointer iface, gpointer data) {
    (void)data;
    BloodGdkPaintableInterface *pi = (BloodGdkPaintableInterface *)iface;
    pi->snapshot = scene_snapshot;
    pi->get_flags = scene_get_flags;
    pi->get_intrinsic_width = scene_get_intrinsic_width;
    pi->get_intrinsic_height = scene_get_intrinsic_height;
    pi->get_intrinsic_aspect_ratio = scene_get_intrinsic_aspect_ratio;
}

BLOOD_COLD
static void scene_dispose(gpointer obj) {
    BloodScenePaintable *self = (BloodScenePaintable *)obj;
    if (self->cached_node) {
        gsk_render_node_unref(self->cached_node);
        self->cached_node = NULL;
    }
    if (g_scene_parent_class && g_scene_parent_class->dispose) {
        g_scene_parent_class->dispose(obj);
    }
}

BLOOD_COLD
static void scene_finalize(gpointer obj) {
    BloodScenePaintable *self = (BloodScenePaintable *)obj;
    if (self->cached_node) {
        gsk_render_node_unref(self->cached_node);
        self->cached_node = NULL;
    }
    if (self->cmds) {
        scene_unref_handles(self->cmds, self->cmd_count);
        free(self->cmds);
        self->cmds = NULL;
    }
    if (self->stops) {
        free(self->stops);
        self->stops = NULL;
    }
    self->cmd_count = 0;
    self->cmd_cap = 0;
    self->stop_count = 0;
    self->stop_cap = 0;
    if (g_scene_parent_class && g_scene_parent_class->finalize) {
        g_scene_parent_class->finalize(obj);
    }
}

BLOOD_COLD
static void scene_class_init(gpointer klass, gpointer class_data) {
    (void)class_data;
    g_scene_parent_class = (BloodGObjectClass *)g_type_class_peek_parent(klass);
    BloodGObjectClass *oc = (BloodGObjectClass *)klass;
    oc->dispose = scene_dispose;
    oc->finalize = scene_finalize;
}

BLOOD_COLD
static GType blood_scene_paintable_get_type(void) {
    static GType t = 0UL;
    if (!t) {
        t = g_type_register_static_simple(
            80UL, // G_TYPE_OBJECT
            "BloodScenePaintable",
            (guint)sizeof(BloodGObjectClass),
            scene_class_init,
            (guint)sizeof(BloodScenePaintable),
            NULL,
            0
        );
        BloodGInterfaceInfo info = { scene_paintable_iface_init, NULL, NULL };
        g_type_add_interface_static(t, gdk_paintable_get_type(), &info);
    }
    return t;
}

BLOOD_COLD
uint64_t blood_gtk_scene_new(uint32_t resize_slot) {
    BloodScenePaintable *self = (BloodScenePaintable *)g_object_new(blood_scene_paintable_get_type(), NULL);
    if (!self) return 0;
    self->resize_slot = resize_slot;
    return (uint64_t)(uintptr_t)self;
}

BLOOD_COLD
void blood_gtk_scene_set_size(uint64_t scene, int32_t width, int32_t height) {
    if (!scene) return;
    BloodScenePaintable *self = (BloodScenePaintable *)(uintptr_t)scene;
    int32_t w = width > 0 ? width : 0;
    int32_t h = height > 0 ? height : 0;
    if (self->intrinsic_w != w || self->intrinsic_h != h) {
        self->intrinsic_w = w;
        self->intrinsic_h = h;
        gdk_paintable_invalidate_size(self);
    }
}

void blood_gtk_scene_submit(
    uint64_t scene,
    const BloodSceneCmd *cmds,
    size_t cmd_len,
    const BloodGskColorStop *stops,
    size_t stop_len
) {
    if (!scene) return;
    BloodScenePaintable *self = (BloodScenePaintable *)(uintptr_t)scene;

    if (!cmds) cmd_len = 0u;
    if (!stops) stop_len = 0u;
    if (cmd_len > SIZE_MAX / sizeof(BloodSceneCmd) || stop_len > SIZE_MAX / sizeof(BloodGskColorStop)) return;

    // Ensure destination buffers BEFORE touching refcounts so OOM leaves existing scene intact.
    if (cmd_len > self->cmd_cap) {
        size_t ncap = cmd_len < 16u ? 16u : cmd_len;
        BloodSceneCmd *grown = (BloodSceneCmd *)realloc(self->cmds, ncap * sizeof(BloodSceneCmd));
        if (!grown) return;
        self->cmds = grown;
        self->cmd_cap = ncap;
    }
    if (stop_len > self->stop_cap) {
        size_t ncap = stop_len < 16u ? 16u : stop_len;
        BloodGskColorStop *grown = (BloodGskColorStop *)realloc(self->stops, ncap * sizeof(BloodGskColorStop));
        if (!grown) return;
        self->stops = grown;
        self->stop_cap = ncap;
    }

    // Ref all incoming handles BEFORE unreffing previous handles (safe for self-reuse!).
    bool has_paintables = false;
    if (cmd_len > 0u) {
        for (size_t i = 0; i < cmd_len; i++) {
            uint32_t k = cmds[i].kind;
            if ((k == BLOOD_SCENE_TEXTURE || k == BLOOD_SCENE_PAINTABLE) && cmds[i].handle != 0) {
                if (k == BLOOD_SCENE_PAINTABLE) has_paintables = true;
                (void)g_object_ref((gpointer)(uintptr_t)cmds[i].handle);
            }
        }
    }

    if (self->cached_node) {
        gsk_render_node_unref(self->cached_node);
        self->cached_node = NULL;
    }
    self->replayed = false;
    self->has_paintables = has_paintables;

    if (self->cmds && self->cmd_count > 0u) {
        scene_unref_handles(self->cmds, self->cmd_count);
    }

    if (cmd_len > 0u) {
        memcpy(self->cmds, cmds, cmd_len * sizeof(BloodSceneCmd));
    }
    self->cmd_count = cmd_len;

    if (stop_len > 0u) {
        memcpy(self->stops, stops, stop_len * sizeof(BloodGskColorStop));
    }
    self->stop_count = stop_len;

    gdk_paintable_invalidate_contents(self);
}
