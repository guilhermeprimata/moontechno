#ifndef MTN_SEQ_H
#define MTN_SEQ_H

#include "mtn/types.h"
#include "mtn/voices.h"
#include "mtn/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MTN_NUM_TRACKS];
    uint8_t  gate_rem[MTN_NUM_TRACKS];
    uint32_t total_steps;

    /* MIDI Clock 24 PPQN sync */
    uint32_t midi_clk_accum;
    uint8_t  midi_tx_buf[32];
    uint8_t  midi_tx_r, midi_tx_w;

    /* Sample-accurate microtiming & sub-step ratchet roll queue */
    uint32_t pend_drum_rem;
    uint32_t pend_roll_gap;
    uint8_t  pend_drum_mask;
    uint8_t  pend_drum_vel;
    uint8_t  pend_drum_acc;
    uint8_t  pend_roll_cnt;

    mtn_autojam_t autojam;
    float         sr;
} mtn_seq_t;

void mtn_seq_init(mtn_seq_t *seq, float sr);
void mtn_seq_sync_tempo(mtn_seq_t *seq, const mtn_project_t *proj);
void mtn_seq_start(mtn_seq_t *seq, const mtn_project_t *proj);
void mtn_seq_stop(mtn_seq_t *seq, mtn_bass_t *bass, mtn_mid_t *mid, mtn_hi_t *hi);

/* Advance sequencer by 1 sample (returns true if a step fired on any track) */
void mtn_seq_advance_pending(mtn_seq_t *seq,
                               const mtn_project_t *proj,
                               mtn_drums_t *drums,
                               uint32_t samples);

void mtn_seq_tick_sample(mtn_seq_t *seq,
                         mtn_project_t *proj,
                         mtn_drums_t *drums,
                         mtn_bass_t *bass,
                         mtn_mid_t *mid,
                         mtn_hi_t *hi,
                         uint32_t *rng);

#endif /* MTN_SEQ_H */
