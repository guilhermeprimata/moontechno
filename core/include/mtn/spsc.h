#ifndef MTN_SPSC_H
#define MTN_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MTN_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t mtn_atomic_u32_t;
#define MTN_ATOM_INIT(v)     (v)
#define MTN_ATOM_LOAD(a)     (*(a))
#define MTN_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t mtn_atomic_u32_t;
#define MTN_ATOM_INIT(v)     (v)
#define MTN_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define MTN_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define MTN_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} mtn_msg_t;

typedef struct {
    mtn_msg_t        buf[MTN_SPSC_CAP];
    mtn_atomic_u32_t head;
    mtn_atomic_u32_t tail;
} mtn_spsc_t;

static inline void mtn_spsc_init(mtn_spsc_t *q)
{
    MTN_ATOM_STORE(&q->head, 0u);
    MTN_ATOM_STORE(&q->tail, 0u);
}

static inline bool mtn_spsc_push(mtn_spsc_t *q, const mtn_msg_t *msg)
{
    uint32_t h = MTN_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (MTN_SPSC_CAP - 1u);
    if (next == MTN_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    MTN_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool mtn_spsc_pop(mtn_spsc_t *q, mtn_msg_t *out)
{
    uint32_t t = MTN_ATOM_LOAD(&q->tail);
    if (t == MTN_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    MTN_ATOM_STORE(&q->tail, (t + 1u) & (MTN_SPSC_CAP - 1u));
    return true;
}

#endif /* MTN_SPSC_H */
