#ifndef MTN_VOICES_H
#define MTN_VOICES_H

#include "mtn/dsp.h"
#include "mtn/types.h"

/* ---------------- Track 1: Parametric 6-Piece Hip-Hop Drum Kit ---------------- */
typedef struct {
    /* Kick (bridged-T / acoustic punch hybrid) */
    uint8_t kick_active;
    float   kick_phase;
    float   kick_amp;
    float   kick_amp_mul;
    float   kick_pitch_env;
    float   kick_pitch_mul;
    float   kick_click_env;
    float   kick_base_hz;
    float   kick_vel;

    /* Snare (dual-mode body + Sallen-Key HPF noise + brush option) */
    uint8_t snare_active;
    float   snare_p1, snare_p2;
    float   snare_body_env, snare_body_mul;
    float   snare_noise_env, snare_noise_mul;
    float   snare_vel;
    mtn_svf_t snare_filt;

    /* Clap (4-burst 1kHz BPF comparator + room tail) */
    uint8_t clap_active;
    uint32_t clap_age;
    float   clap_tail_env, clap_tail_mul;
    float   clap_vel;
    mtn_svf_t clap_filt;

    /* Closed & Open Hi-Hats (6 inharmonic Schmitt-trigger oscs + choke) */
    uint8_t ch_active;
    uint8_t oh_active;
    float   hat_ph[6];
    float   ch_env, ch_mul, ch_vel;
    float   oh_env, oh_mul, oh_vel;
    float   oh_choke_mul;
    mtn_svf_t hat_bp;
    mtn_onepole_t hat_hp;

    /* Rimshot / Cowbell / Shaker Perc */
    uint8_t rim_active;
    float   rim_p1, rim_p2;
    float   rim_env, rim_mul, rim_vel;
    mtn_svf_t rim_filt;

    /* Shared kit DSP state (12-bit SP-style decimator + grit + noise) */
    uint32_t rng;
    float    hold_l;
    uint8_t  hold_cnt;
    mtn_onepole_t grit_lp;
    float    kick_env_out; /* Exposed for Kick -> Bass soft sidechain! */
    float    sr;
} mtn_drums_t;

void mtn_drums_init(mtn_drums_t *d, float sr);
void mtn_drums_trigger(mtn_drums_t *d, uint8_t mask, uint8_t vel, uint8_t accent_mask, const mtn_track_cfg_t *cfg);
void mtn_drums_process(mtn_drums_t *d, const mtn_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 2: Mono/Legato Hip-Hop Bass (20..250 Hz) ---------------- */
typedef struct {
    uint8_t       active;
    uint8_t       gate;
    uint8_t       cur_note;
    float         cur_hz;
    float         target_hz;
    float         glide_coeff;
    float         ph1, ph2, ph_sub, lfo_ph;
    float         pitch_env;
    float         pitch_mul;
    float         fm_ph, fm_env, fm_mul, fb_prev; /* DX7 Solid/Lately Bass FM op */
    float         vel;
    mtn_adsr_t    amp_env;
    mtn_adsr_t    flt_env;
    mtn_svf_t     flt;
    mtn_onepole_t sub_dc;
    mtn_onepole_t sat_hp; /* Post-distortion 100 Hz HPF for small-speaker translation! */
    float         sr;
} mtn_bass_t;

void mtn_bass_init(mtn_bass_t *b, float sr);
void mtn_bass_note_on(mtn_bass_t *b, uint8_t midi_note, uint8_t vel, bool slide, const mtn_track_cfg_t *cfg);
void mtn_bass_note_off(mtn_bass_t *b);
void mtn_bass_process(mtn_bass_t *b, const mtn_track_cfg_t *cfg, float *out_mono, uint32_t frames);

/* ---------------- Track 3: 3-Voice Harmonic Mid Synth (250..2500 Hz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      hz;
    float      vel;
    float      ph1, ph2, ph3, mod_ph;
    float      tine_env;
    float      fb_prev; /* DX7 operator self-feedback */
    mtn_adsr_t amp_env;
    mtn_adsr_t flt_env;
    mtn_svf_t  flt;
} mtn_mid_voice_t;

typedef struct {
    mtn_mid_voice_t v[MTN_MID_POLY];
    uint32_t        age_ctr;
    float           lfo_ph;
    mtn_onepole_t   hpf_l, hpf_r; /* Auto HPF >= 140 Hz (LIL spectral clean) */
    float           sr;
} mtn_mid_t;

void mtn_mid_init(mtn_mid_t *m, float sr);
void mtn_mid_note_on(mtn_mid_t *m, uint8_t root_note, uint8_t vel, mtn_chord_voicing_t voicing, const mtn_track_cfg_t *cfg);
void mtn_mid_all_notes_off(mtn_mid_t *m);
void mtn_mid_process(mtn_mid_t *m, const mtn_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 4: 2-Voice High Lead / Pad / Bell (2..14 kHz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      cur_hz;
    float      target_hz;
    float      vel;
    float      ph1, ph2, mod_ph;
    float      hi_fb_prev, hi_tine_env, op3_ph; /* DX7 2-pair FM & self-feedback */
    mtn_adsr_t amp_env;
    mtn_adsr_t flt_env;
    mtn_svf_t  flt;
} mtn_hi_voice_t;

typedef struct {
    mtn_hi_voice_t v[MTN_HI_POLY];
    uint32_t       age_ctr;
    uint32_t       rng;
    float          vib_ph;
    mtn_onepole_t  hpf_l, hpf_r; /* Auto HPF >= 260 Hz (keeps Bass/Mid clean) */
    float          sr;
} mtn_hi_t;

void mtn_hi_init(mtn_hi_t *h, float sr);
void mtn_hi_note_on(mtn_hi_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mtn_track_cfg_t *cfg);
void mtn_hi_all_notes_off(mtn_hi_t *h);
void mtn_hi_process(mtn_hi_t *h, const mtn_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* Preset name helpers (100% original trademark-free labels) */
const char *mtn_track_name(uint8_t track_id);
const char *mtn_track_short(uint8_t track_id);
const char *mtn_preset_name(uint8_t track_id, uint8_t preset_idx);
const char *mtn_param_label(uint8_t track_id, uint8_t param_idx);
void        mtn_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4]);

#endif /* MTN_VOICES_H */
