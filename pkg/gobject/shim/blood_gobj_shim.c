// Headerless C23 shim for GLib / GObject / GIO runtime primitives and
// re-entrancy-safe pull-mode event queue for Blood GTK4 + Libadwaita bindings.
// Zero GLib/GTK headers required: links directly against system shared libs.
#include <pthread.h>
#include <stdatomic.h>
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

// ---- Forward declarations of stable GLib / GObject / GIO C ABI symbols ----
typedef unsigned long gsize;
typedef long gssize;
typedef int gboolean;
typedef uint32_t guint32;
typedef uint64_t guint64;
typedef unsigned int guint;
typedef int gint;
typedef void *gpointer;
typedef const void *gconstpointer;
typedef void (*GCallback)(void);
typedef void (*GClosureNotify)(gpointer data, void *closure);
typedef gboolean (*GSourceFunc)(gpointer user_data);
typedef void (*GDestroyNotify)(gpointer data);

typedef struct {
    uint32_t domain;
    int32_t code;
    char *message;
} GError;

extern gpointer g_object_ref(gpointer object);
extern gpointer g_object_ref_sink(gpointer object);
extern void g_object_unref(gpointer object);
extern int g_object_is_floating(gpointer object);
extern const char *g_type_name_from_instance(gpointer instance);
extern unsigned long g_type_from_name(const char *name);
extern int g_type_check_instance_is_a(gpointer instance, unsigned long iface_type);
extern unsigned long g_signal_connect_data(
    gpointer instance,
    const char *detailed_signal,
    GCallback c_handler,
    gpointer data,
    GClosureNotify destroy_data,
    int connect_flags
);
extern void g_signal_handler_disconnect(gpointer instance, unsigned long handler_id);
extern gboolean g_main_context_iteration(gpointer context, gboolean may_block);
extern gboolean g_main_context_pending(gpointer context);
extern void g_main_context_wakeup(gpointer context);
extern guint g_idle_add_full(gint priority, GSourceFunc function, gpointer data, GDestroyNotify notify);
extern guint g_timeout_add_full(gint priority, guint interval, GSourceFunc function, gpointer data, GDestroyNotify notify);
extern gboolean g_source_remove(guint tag);
extern void g_error_free(GError *error);
extern void g_free(gpointer mem);
extern gpointer g_menu_new(void);
extern void g_menu_append(gpointer menu, const char *label, const char *detailed_action);
extern void g_menu_remove_all(gpointer menu);
extern gpointer g_simple_action_new(const char *name, gpointer param_type);
extern void g_action_map_add_action(gpointer action_map, gpointer action);
extern void g_action_map_remove_action(gpointer action_map, const char *action_name);

// ---- Shared Event Queue (matches Blood @repr(C) gobject.RawEvent) ----
// Lazily allocated on first event so idle binaries have ~112 bytes of .bss (down from 98 KB)
// and zero unused text-buffer memory until a text event is actually pushed.
typedef struct {
    uint32_t kind;
    uint32_t slot;
    int64_t a;
    int64_t b;
    uint32_t text_off;
    uint32_t text_len;
} BloodRawEvent;

enum {
    BLOOD_EV_INIT_CAP = 64,
    BLOOD_EV_MAX_CAP = 1024,
    BLOOD_TEXT_INIT_CAP = 1024,
    BLOOD_TEXT_MAX_CAP = 65536
};

_Static_assert(
    BLOOD_EV_INIT_CAP > 0 && (BLOOD_EV_INIT_CAP & (BLOOD_EV_INIT_CAP - 1)) == 0,
    "BLOOD_EV_INIT_CAP must be a power of two"
);
_Static_assert(
    BLOOD_EV_MAX_CAP >= BLOOD_EV_INIT_CAP && (BLOOD_EV_MAX_CAP & (BLOOD_EV_MAX_CAP - 1)) == 0,
    "BLOOD_EV_MAX_CAP must be a power of two"
);
_Static_assert(
    BLOOD_TEXT_INIT_CAP > 0 && (BLOOD_TEXT_INIT_CAP & (BLOOD_TEXT_INIT_CAP - 1)) == 0,
    "BLOOD_TEXT_INIT_CAP must be a power of two"
);
_Static_assert(
    BLOOD_TEXT_MAX_CAP >= BLOOD_TEXT_INIT_CAP && (BLOOD_TEXT_MAX_CAP & (BLOOD_TEXT_MAX_CAP - 1)) == 0,
    "BLOOD_TEXT_MAX_CAP must be a power of two"
);

static pthread_mutex_t g_ev_mu = PTHREAD_MUTEX_INITIALIZER;
// Both rings grow in powers of two. Payloads are packed in FIFO order.
static BloodRawEvent *g_ev_buf = NULL;
static uint32_t g_ev_head = 0;
static uint32_t g_ev_cap = 0;
static _Atomic uint32_t g_ev_count = 0;
static uint8_t *g_text_buf = NULL;
static uint32_t g_text_head = 0;
static uint32_t g_text_cap = 0;
static uint32_t g_text_len = 0;
static _Atomic uint32_t g_close_pending = 0;
static uint32_t g_close_slot = 0;
static _Atomic uint64_t g_dropped_events = 0;
static int32_t g_suppress_depth = 0;

// Back off `max_len` to a valid UTF-8 codepoint boundary so truncation never splits a scalar.
static size_t blood_utf8_floor(const char *ptr, size_t full_len, size_t max_len) {
    if (max_len >= full_len) return full_len;
    size_t n = max_len;
    while (n > 0 && (((uint8_t)ptr[n] & 0xC0u) == 0x80u)) {
        n -= 1u;
    }
    return n;
}

void blood_gobj_begin_batch(void) {
    g_suppress_depth += 1;
}

void blood_gobj_end_batch(void) {
    if (g_suppress_depth > 0) {
        g_suppress_depth -= 1;
    }
}

int32_t blood_gobj_is_suppressed(void) {
    return g_suppress_depth > 0 ? 1 : 0;
}

__attribute__((noinline)) BLOOD_COLD
static bool blood_buf_grow(
    void **buf, uint32_t *cap, uint32_t head, uint32_t len, uint32_t need, uint32_t init_cap, size_t elem_size
) {
    uint32_t old_cap = *cap;
    uint32_t ncap = old_cap ? (old_cap * 2u) : init_cap;
    while (ncap < need) ncap *= 2u;
    // Callers bound need by the respective power-of-two maximum.
    void *grown = realloc(*buf, (size_t)ncap * elem_size);
    if (!grown) return false;
    // Doubling leaves room after old_cap for any wrapped prefix [0, head + len - old_cap).
    if (head + len > old_cap) {
        uint32_t wrap = head + len - old_cap;
        memcpy((uint8_t *)grown + (size_t)old_cap * elem_size, grown, (size_t)wrap * elem_size);
    }
    *buf = grown;
    *cap = ncap;
    return true;
}

__attribute__((noinline))
void blood_gobj_push_event(
    uint32_t kind,
    uint32_t slot,
    int64_t a,
    int64_t b,
    const char *text_ptr,
    size_t text_len
) {
    pthread_mutex_lock(&g_ev_mu);
    uint32_t cnt = atomic_load_explicit(&g_ev_count, memory_order_relaxed);

    // Coalesce frame-tick events (EV_TICK = 10) in place so ticks never flood or starve the queue.
    if (kind == 10u && cnt > 0u) {
        uint32_t mask = g_ev_cap - 1u;
        for (uint32_t i = cnt; i > 0u; --i) {
            BloodRawEvent *ev = &g_ev_buf[(g_ev_head + i - 1u) & mask];
            if (ev->kind == 10u && ev->slot == slot) {
                ev->a = a;
                ev->b = b;
                pthread_mutex_unlock(&g_ev_mu);
                return;
            }
        }
    }

    // Lifecycle close requests (EV_CLOSE_REQUEST = 7) are NEVER dropped even under a full queue.
    if (kind == 7u && cnt >= (uint32_t)BLOOD_EV_MAX_CAP) {
        g_close_slot = slot;
        atomic_store_explicit(&g_close_pending, 1u, memory_order_release);
        pthread_mutex_unlock(&g_ev_mu);
        return;
    }

    if (cnt < (uint32_t)BLOOD_EV_MAX_CAP) {
        if (cnt >= g_ev_cap) {
            if (!blood_buf_grow(
                (void **)&g_ev_buf, &g_ev_cap, g_ev_head, cnt, cnt + 1u,
                (uint32_t)BLOOD_EV_INIT_CAP, sizeof(BloodRawEvent)
            )) {
                if (kind == 7u) {
                    g_close_slot = slot;
                    atomic_store_explicit(&g_close_pending, 1u, memory_order_release);
                } else {
                    atomic_fetch_add_explicit(&g_dropped_events, 1ULL, memory_order_relaxed);
                }
                pthread_mutex_unlock(&g_ev_mu);
                return;
            }
        }
        uint32_t copy_len = 0;
        if (text_ptr != NULL && text_len > 0) {
            uint32_t avail = (uint32_t)BLOOD_TEXT_MAX_CAP - g_text_len;
            size_t want = text_len > (size_t)avail
                ? blood_utf8_floor(text_ptr, text_len, (size_t)avail)
                : text_len;
            if (want < text_len) {
                atomic_fetch_add_explicit(&g_dropped_events, 1ULL, memory_order_relaxed);
            }
            copy_len = (uint32_t)want;
            if (copy_len > 0) {
                uint32_t need = g_text_len + copy_len;
                if (need > g_text_cap) {
                    if (!blood_buf_grow(
                        (void **)&g_text_buf, &g_text_cap, g_text_head, g_text_len, need,
                        (uint32_t)BLOOD_TEXT_INIT_CAP, 1u
                    )) {
                        copy_len = 0;
                        atomic_fetch_add_explicit(&g_dropped_events, 1ULL, memory_order_relaxed);
                    }
                }
                if (copy_len > 0) {
                    uint32_t tail = (g_text_head + g_text_len) & (g_text_cap - 1u);
                    uint32_t first = g_text_cap - tail;
                    if (first > copy_len) first = copy_len;
                    memcpy(g_text_buf + tail, text_ptr, first);
                    if (first < copy_len) {
                        memcpy(g_text_buf, text_ptr + first, copy_len - first);
                    }
                    g_text_len += copy_len;
                }
            }
        }
        g_ev_buf[(g_ev_head + cnt) & (g_ev_cap - 1u)] = (BloodRawEvent){
            .kind = kind,
            .slot = slot,
            .a = a,
            .b = b,
            .text_off = 0u,
            .text_len = copy_len,
        };
        atomic_store_explicit(&g_ev_count, cnt + 1u, memory_order_release);
    } else {
        atomic_fetch_add_explicit(&g_dropped_events, 1ULL, memory_order_relaxed);
    }
    pthread_mutex_unlock(&g_ev_mu);
}

void blood_gobj_push_event_cstr(
    uint32_t kind,
    uint32_t slot,
    int64_t a,
    int64_t b,
    const char *cstr
) {
    size_t n = cstr != NULL ? strlen(cstr) : 0;
    blood_gobj_push_event(kind, slot, a, b, cstr, n);
}

static void blood_take_text(uint8_t *dest, uint32_t len, uint32_t remove_len) {
    if (len > 0u) {
        uint32_t first = g_text_cap - g_text_head;
        if (first > len) first = len;
        memcpy(dest, g_text_buf + g_text_head, first);
        if (first < len) {
            memcpy(dest + first, g_text_buf, len - first);
        }
    }
    g_text_len -= remove_len;
    g_text_head = g_text_len > 0u ? (g_text_head + remove_len) & (g_text_cap - 1u) : 0u;
}

// Drain queued events atomically with their text payloads into Blood-provided slices.
// Never returns an event whose text payload does not fit into `out_text_cap` (unless
// a single event itself exceeds `out_text_cap`, in which case it is UTF-8-safely clamped).
// Partial drains advance both ring heads without compacting remaining records.
__attribute__((noinline))
uint64_t blood_gobj_drain_events(
    BloodRawEvent *out_events,
    size_t out_events_cap,
    uint8_t *out_text,
    size_t out_text_cap,
    uint64_t *out_text_written
) {
    if (atomic_load_explicit(&g_ev_count, memory_order_acquire) == 0u
        && atomic_load_explicit(&g_close_pending, memory_order_acquire) == 0u) {
        if (out_text_written != NULL) {
            *out_text_written = 0;
        }
        return 0;
    }
    if (out_events_cap == 0 || out_events == NULL) {
        if (out_text_written != NULL) {
            *out_text_written = 0;
        }
        return 0;
    }

    pthread_mutex_lock(&g_ev_mu);
    uint32_t emitted = 0;
    uint32_t out_tlen = 0;

    // Emit any guaranteed overflow close-request first so lifecycle exit is never starved.
    if (atomic_load_explicit(&g_close_pending, memory_order_relaxed) != 0u) {
        out_events[emitted++] = (BloodRawEvent){
            .kind = 7u,
            .slot = g_close_slot,
            .a = 0,
            .b = 0,
            .text_off = 0,
            .text_len = 0,
        };
        atomic_store_explicit(&g_close_pending, 0u, memory_order_release);
    }

    uint32_t cnt = atomic_load_explicit(&g_ev_count, memory_order_relaxed);
    uint32_t consumed = 0;
    uint32_t copied = 0;
    if (out_text == NULL) {
        out_text_cap = 0;
    }

    while (consumed < cnt && (size_t)emitted < out_events_cap) {
        BloodRawEvent ev = g_ev_buf[(g_ev_head + consumed) & (g_ev_cap - 1u)];
        uint32_t len = ev.text_len;
        if (len > 0u) {
            if ((size_t)out_tlen + (size_t)len > out_text_cap) {
                if (emitted > 0u) {
                    // Leave this event and all subsequent ones intact for the next drain.
                    break;
                }
                // Single event's payload exceeds the caller buffer: clamp on a UTF-8
                // scalar boundary across ring wrap and discard its entire queued span.
                uint32_t safe_len = (uint32_t)out_text_cap;
                while (safe_len > 0u
                       && (g_text_buf[(g_text_head + safe_len) & (g_text_cap - 1u)] & 0xC0u) == 0x80u) {
                    --safe_len;
                }
                ev.text_len = safe_len;
                copied = safe_len;
                blood_take_text(out_text, copied, len);
                atomic_fetch_add_explicit(&g_dropped_events, 1ULL, memory_order_relaxed);
            }
            ev.text_off = ev.text_len > 0u ? out_tlen : 0u;
            out_tlen += ev.text_len;
        } else {
            ev.text_off = 0u;
        }
        out_events[emitted++] = ev;
        ++consumed;
    }

    // Copy all remaining complete payloads at once, splitting only at ring wrap.
    if (out_tlen > copied) {
        blood_take_text(out_text + copied, out_tlen - copied, out_tlen - copied);
    }
    if (out_text_written != NULL) {
        *out_text_written = (uint64_t)out_tlen;
    }
    g_ev_head = consumed < cnt ? (g_ev_head + consumed) & (g_ev_cap - 1u) : 0u;
    atomic_store_explicit(&g_ev_count, cnt - consumed, memory_order_release);
    pthread_mutex_unlock(&g_ev_mu);
    return (uint64_t)emitted;
}

uint64_t blood_gobj_queued_count(void) {
    return (uint64_t)atomic_load_explicit(&g_ev_count, memory_order_acquire)
         + (uint64_t)atomic_load_explicit(&g_close_pending, memory_order_acquire);
}

uint64_t blood_gobj_dropped_events(void) {
    return atomic_load_explicit(&g_dropped_events, memory_order_relaxed);
}

BLOOD_COLD
void blood_gobj_reset_queue(void) {
    pthread_mutex_lock(&g_ev_mu);
    atomic_store_explicit(&g_ev_count, 0u, memory_order_release);
    atomic_store_explicit(&g_close_pending, 0u, memory_order_release);
    atomic_store_explicit(&g_dropped_events, 0ULL, memory_order_relaxed);
    g_ev_head = 0;
    g_text_head = 0;
    g_text_len = 0;
    g_close_slot = 0;
    pthread_mutex_unlock(&g_ev_mu);
}

// ---- Refcounting helpers ----
uint64_t blood_gobj_ref_sink(uint64_t raw) {
    if (raw == 0) return 0;
    return (uint64_t)(uintptr_t)g_object_ref_sink((gpointer)(uintptr_t)raw);
}

uint64_t blood_gobj_ref(uint64_t raw) {
    if (raw == 0) return 0;
    return (uint64_t)(uintptr_t)g_object_ref((gpointer)(uintptr_t)raw);
}

void blood_gobj_unref(uint64_t raw) {
    if (raw == 0) return;
    g_object_unref((gpointer)(uintptr_t)raw);
}

BLOOD_COLD
int32_t blood_gobj_is_floating(uint64_t raw) {
    if (raw == 0) return 0;
    return g_object_is_floating((gpointer)(uintptr_t)raw) ? 1 : 0;
}

BLOOD_COLD
uint64_t blood_gobj_type_name(uint64_t raw, uint8_t *out, size_t out_cap) {
    if (raw == 0 || out == NULL || out_cap == 0) return 0;
    const char *name = g_type_name_from_instance((gpointer)(uintptr_t)raw);
    if (name == NULL) return 0;
    size_t len = strlen(name);
    if (len > out_cap) len = out_cap;
    memcpy(out, name, len);
    return (uint64_t)len;
}

BLOOD_COLD
int32_t blood_gobj_is_a(uint64_t raw, const uint8_t *name_ptr, size_t name_len) {
    if (raw == 0 || name_ptr == NULL || name_len == 0 || name_len >= 128) return 0;
    char buf[128];
    memcpy(buf, name_ptr, name_len);
    buf[name_len] = '\0';
    unsigned long gt = g_type_from_name(buf);
    if (gt == 0UL) return 0;
    return g_type_check_instance_is_a((gpointer)(uintptr_t)raw, gt) ? 1 : 0;
}

BLOOD_COLD
void blood_gobj_signal_disconnect(uint64_t raw, uint64_t handler_id) {
    if (raw == 0 || handler_id == 0) return;
    g_signal_handler_disconnect((gpointer)(uintptr_t)raw, (unsigned long)handler_id);
}

static void on_blood_gobj_void_signal(gpointer instance, gpointer user_data) {
    (void)instance;
    if (blood_gobj_is_suppressed()) return;
    uint32_t slot = (uint32_t)(uintptr_t)user_data;
    blood_gobj_push_event(17u, slot, 0, 0, NULL, 0);
}

BLOOD_COLD
uint64_t blood_gobj_connect_void(uint64_t raw, const uint8_t *sig_ptr, size_t sig_len, uint32_t slot) {
    if (raw == 0 || sig_ptr == NULL || sig_len == 0 || sig_len >= 128) return 0;
    char sig[128];
    memcpy(sig, sig_ptr, sig_len);
    sig[sig_len] = '\0';
    return (uint64_t)g_signal_connect_data(
        (gpointer)(uintptr_t)raw,
        sig,
        (GCallback)on_blood_gobj_void_signal,
        (gpointer)(uintptr_t)slot,
        NULL,
        0
    );
}

void blood_gobj_free(uint64_t ptr) {
    if (ptr != 0) g_free((gpointer)(uintptr_t)ptr);
}

// ---- Main context iteration & cross-thread timers/wakeups ----
int32_t blood_gobj_main_iteration(int32_t may_block) {
    return g_main_context_iteration(NULL, may_block ? 1 : 0) ? 1 : 0;
}

int32_t blood_gobj_main_pending(void) {
    return g_main_context_pending(NULL) ? 1 : 0;
}

void blood_gobj_main_wakeup(void) {
    g_main_context_wakeup(NULL);
}

// Pump GLib main context: block until at least one source or event fires if
// `may_block != 0` and no events are queued yet, then drain any ready non-blocking iterations.
uint64_t blood_gobj_poll_events(
    int32_t may_block,
    BloodRawEvent *out_events,
    size_t out_events_cap,
    uint8_t *out_text,
    size_t out_text_cap,
    uint64_t *out_text_written
) {
    bool empty = atomic_load_explicit(&g_ev_count, memory_order_acquire) == 0u
              && atomic_load_explicit(&g_close_pending, memory_order_acquire) == 0u;
    // A non-blocking iteration already polls and reports whether it dispatched
    // anything, avoiding a redundant prepare/query/check pass via g_main_context_pending.
    // Preserve the bound of one initial iteration (when empty) plus up to 64 ready sources.
    int limit = empty ? 65 : 64;
    for (int i = 0; i < limit; ++i) {
        if (!g_main_context_iteration(NULL, i == 0 && empty && may_block)) break;
    }
    return blood_gobj_drain_events(out_events, out_events_cap, out_text, out_text_cap, out_text_written);
}

typedef struct {
    uint32_t kind;
    uint32_t slot;
    int64_t payload;
    int32_t repeat;
} BloodTimerCtx;

static gboolean on_blood_timer_fire(gpointer user_data) {
    BloodTimerCtx *ctx = (BloodTimerCtx *)user_data;
    blood_gobj_push_event(ctx->kind, ctx->slot, ctx->payload, 0, NULL, 0);
    return ctx->repeat ? 1 : 0;
}

BLOOD_COLD
static void on_blood_timer_free(gpointer user_data) {
    free(user_data);
}

__attribute__((noinline)) BLOOD_COLD
static uint32_t blood_gobj_schedule_timer(uint32_t kind, uint32_t delay_ms, uint32_t slot, int64_t payload, bool is_idle) {
    BloodTimerCtx *ctx = (BloodTimerCtx *)malloc(sizeof(BloodTimerCtx));
    if (ctx == NULL) return 0;
    ctx->kind = kind;
    ctx->slot = slot;
    ctx->payload = payload;
    ctx->repeat = 0;
    return is_idle
        ? (uint32_t)g_idle_add_full(0, on_blood_timer_fire, ctx, on_blood_timer_free)
        : (uint32_t)g_timeout_add_full(0, delay_ms, on_blood_timer_fire, ctx, on_blood_timer_free);
}

// Schedule a one-shot timeout (in milliseconds) that pushes EV_TIMEOUT (8).
BLOOD_COLD
uint32_t blood_gobj_timeout_once(uint32_t delay_ms, uint32_t slot, int64_t payload) {
    return blood_gobj_schedule_timer(8u, delay_ms, slot, payload, false);
}

// Thread-safe wakeup from any Blood background task into GLib main thread (pushes EV_WAKE = 9).
BLOOD_COLD
uint32_t blood_gobj_idle_wake(uint32_t slot, int64_t payload) {
    return blood_gobj_schedule_timer(9u, 0u, slot, payload, true);
}

BLOOD_COLD
int32_t blood_gobj_source_remove(uint32_t source_id) {
    if (source_id == 0) return 0;
    return g_source_remove(source_id) ? 1 : 0;
}

// ---- GMenu & GSimpleAction helpers (for GtkPopoverMenu + keyboard shortcuts) ----
typedef struct {
    uint32_t slot;
    char *action_name;
} BloodActionCtx;

BLOOD_COLD
static void on_simple_action_activate(gpointer action, gpointer parameter, gpointer user_data) {
    (void)action;
    (void)parameter;
    if (blood_gobj_is_suppressed()) return;
    BloodActionCtx *ctx = (BloodActionCtx *)user_data;
    if (!ctx) return;
    blood_gobj_push_event_cstr(14u, ctx->slot, 0, 0, ctx->action_name ? ctx->action_name : "");
}

BLOOD_COLD
static void on_simple_action_ctx_free(gpointer data, void *closure) {
    (void)closure;
    BloodActionCtx *ctx = (BloodActionCtx *)data;
    if (!ctx) return;
    free(ctx->action_name);
    free(ctx);
}

__attribute__((noinline)) BLOOD_COLD
static char *blood_gobj_dup_cstr(const uint8_t *ptr, size_t len) {
    char *s = (char *)malloc(len + 1);
    if (!s) return NULL;
    if (ptr && len > 0) {
        memcpy(s, ptr, len);
        char *p = (char *)memchr(s, '\0', len);
        while (p != NULL) {
            *p = ' ';
            size_t rem = (size_t)((s + len) - (p + 1));
            p = rem > 0 ? (char *)memchr(p + 1, '\0', rem) : NULL;
        }
    }
    s[len] = '\0';
    return s;
}

BLOOD_COLD
uint64_t blood_gobj_menu_new(void) {
    return (uint64_t)(uintptr_t)g_menu_new();
}

BLOOD_COLD
void blood_gobj_menu_append(
    uint64_t menu,
    const uint8_t *lbl_ptr, size_t lbl_len,
    const uint8_t *act_ptr, size_t act_len
) {
    if (!menu) return;
    char *lbl = blood_gobj_dup_cstr(lbl_ptr, lbl_len);
    char *act = act_len > 0 ? blood_gobj_dup_cstr(act_ptr, act_len) : NULL;
    if (lbl && (act_len == 0 || act != NULL)) {
        g_menu_append((gpointer)(uintptr_t)menu, lbl, act);
    }
    free(act);
    free(lbl);
}

BLOOD_COLD
void blood_gobj_menu_clear(uint64_t menu) {
    if (menu) g_menu_remove_all((gpointer)(uintptr_t)menu);
}

// Register a stateless GSimpleAction on a GApplication/GtkWindow (GActionMap) that pushes EV_MENU_ACTION (14).
BLOOD_COLD
uint64_t blood_gobj_add_action(
    uint64_t action_map,
    const uint8_t *name_ptr, size_t name_len,
    uint32_t slot
) {
    if (!action_map || name_len == 0) return 0;
    char *name = blood_gobj_dup_cstr(name_ptr, name_len);
    if (!name) return 0;
    gpointer act = g_simple_action_new(name, NULL);
    if (!act) {
        free(name);
        return 0;
    }
    BloodActionCtx *ctx = (BloodActionCtx *)malloc(sizeof(BloodActionCtx));
    if (!ctx) {
        g_object_unref(act);
        free(name);
        return 0;
    }
    ctx->slot = slot;
    ctx->action_name = name;
    g_signal_connect_data(
        act, "activate",
        (GCallback)on_simple_action_activate, ctx, on_simple_action_ctx_free, 0
    );
    g_action_map_add_action((gpointer)(uintptr_t)action_map, act);
    g_object_unref(act); // action_map now owns the GSimpleAction
    return 1u;
}

BLOOD_COLD
void blood_gobj_remove_action(
    uint64_t action_map,
    const uint8_t *name_ptr, size_t name_len
) {
    if (!action_map || name_len == 0) return;
    char *name = blood_gobj_dup_cstr(name_ptr, name_len);
    if (!name) return;
    g_action_map_remove_action((gpointer)(uintptr_t)action_map, name);
    free(name);
}
