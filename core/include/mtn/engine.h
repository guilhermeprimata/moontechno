#ifndef MTN_ENGINE_H
#define MTN_ENGINE_H

#include "mtn/types.h"
#include "mtn/spsc.h"
#include "mtn/voices.h"
#include "mtn/fx.h"
#include "mtn/seq.h"
#include "mtn/gen.h"

#define MTN_MAX_BLOCK_FRAMES 256u

typedef enum {
    MTN_CMD_NONE = 0,
    MTN_CMD_PLAY_TOGGLE,
    MTN_CMD_NOTE_ON,
    MTN_CMD_NOTE_OFF,
    MTN_CMD_PANIC,
    MTN_CMD_MIDI_BYTE,
    MTN_CMD_CHOP_KEYS
} mtn_cmd_type_t;

typedef struct {
    mtn_project_t     project;
    mtn_harmony_ctx_t harmony;
    mtn_drums_t       drums;
    mtn_bass_t        bass;
    mtn_mid_t         mid;
    mtn_hi_t          hi;
    mtn_mixer_fx_t    mixer;
    mtn_seq_t         seq;
    mtn_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */

    /* Static scratch audio buffers (zero heap allocation!) */
    float buf_l[MTN_NUM_TRACKS][MTN_MAX_BLOCK_FRAMES];
    float buf_r[MTN_NUM_TRACKS][MTN_MAX_BLOCK_FRAMES];
} mtn_engine_t;

void   mtn_project_init_default(mtn_project_t *proj);
void   mtn_engine_init(mtn_engine_t *eng, uint32_t sample_rate);
void   mtn_engine_sync_params(mtn_engine_t *eng);
void   mtn_engine_process(mtn_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mtn_engine_post_play_toggle(mtn_engine_t *eng);
bool   mtn_engine_post_note(mtn_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mtn_engine_post_midi_byte(mtn_engine_t *eng, uint8_t byte);
bool   mtn_engine_post_panic(mtn_engine_t *eng);
bool   mtn_engine_post_chop_keys(mtn_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mtn_engine_pop_midi_tx(mtn_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MTN_ENGINE_H */
