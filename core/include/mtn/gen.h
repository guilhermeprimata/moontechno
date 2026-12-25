#ifndef MTN_GEN_H
#define MTN_GEN_H

#include "mtn/types.h"

/* Analyze current playing/recorded notes across Bass, Mid, Hi -> infer key, scale & bar chords */
void mtn_analyze_harmony(const mtn_project_t *proj, mtn_harmony_ctx_t *out_ctx);

/* Generate a complete cohesive 4-track Hip-Hop composition governed by CAOS (0..100) */
void mtn_gen_full_beat(mtn_project_t *proj, uint32_t *rng);

/* Mutate ONLY the pattern (rhythm/notes) of one track, preserving timbre and locking to live harmony */
void mtn_gen_vary_track_pattern(mtn_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Mutate ONLY the adjustable timbre parameters of one track (keep preset + pattern) scaled by CAOS */
void mtn_gen_mutate_track_params(mtn_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Change preset/kit AND mutate its adjustable parameters scaled by CAOS (keep pattern) */
void mtn_gen_new_track_preset(mtn_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Clear a single track's pattern */
void mtn_gen_clear_track(mtn_project_t *proj, uint8_t track_id);

/* Auto-Mix DJ arranger (called at bar boundaries when GLO Auto Mode is ON; starts from existing beat!) */
typedef struct {
    uint32_t bar_count;
    uint8_t  phase;          /* 0=GRV, 1=BLD, 2=DRP, 3=HOK, 4=SWP, 5=DUB, 6=VAR */
    uint8_t  saved_mutes[MTN_NUM_TRACKS];
    uint8_t  saved_volumes[MTN_NUM_TRACKS];
    uint8_t  target_volumes[MTN_NUM_TRACKS];
    uint8_t  saved_flt_mix;
    uint8_t  saved_flt_cut;
    uint8_t  saved_dly_mix;
    uint8_t  saved_dly_fb;
    bool     has_snapshot;
} mtn_autojam_t;

const char *mtn_autojam_phase_short(uint8_t phase);

void mtn_autojam_init(mtn_autojam_t *aj);
void mtn_autojam_set_active(mtn_autojam_t *aj, mtn_project_t *proj, bool on);
void mtn_autojam_on_bar(mtn_autojam_t *aj, mtn_project_t *proj, uint32_t *rng);

/* Theory & label helpers */
const char *mtn_note_name_pc(uint8_t pc);
const char *mtn_scale_short(uint8_t scale);
const char *mtn_style_name(uint8_t style);
bool        mtn_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc);
uint8_t     mtn_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale);

#endif /* MTN_GEN_H */
