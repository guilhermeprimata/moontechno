/* MOONTECHNO Track 3 (Mid, 3-voice harmonic core) & Track 4 (Hi, 2-voice leads/pads/bells)
 * Enforces Zwicker spectral discipline (auto HPF >= 140 Hz Mid, >= 260 Hz Hi) and
 * key-scaled FM index to prevent high-register aliasing, with zero per-sample divisions. */
#include "mtn/voices.h"
#include <string.h>

/* ==================== TRACK 3: MID (3-VOICE HARMONIC CORE) ==================== */

void mtn_mid_init(mtn_mid_t *m, float sr)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->sr = (sr > 8000.0f) ? sr : 44118.0f;
    for (uint32_t k = 0u; k < MTN_MID_POLY; ++k) {
        mtn_adsr_init(&m->v[k].amp_env);
        mtn_adsr_init(&m->v[k].flt_env);
        mtn_svf_reset(&m->v[k].flt);
    }
    mtn_onepole_reset(&m->hpf_l);
    mtn_onepole_reset(&m->hpf_r);
    mtn_onepole_set_hp(&m->hpf_l, 155.0f, m->sr);
    mtn_onepole_set_hp(&m->hpf_r, 155.0f, m->sr);
}

static void mid_trigger_single(mtn_mid_t *m, uint8_t note, uint8_t vel, const mtn_track_cfg_t *cfg)
{
    /* LIL Guard: keep Mid chords strictly >= C3 (48) and <= C5 (72) */
    while (note < 48u) note = (uint8_t)(note + 12u);
    while (note > 76u) note = (uint8_t)(note - 12u);

    /* Find inactive voice or steal oldest */
    uint32_t slot = 0u;
    uint32_t oldest = 0xFFFFFFFFu;
    for (uint32_t k = 0u; k < MTN_MID_POLY; ++k) {
        if (!m->v[k].active || m->v[k].amp_env.stage == 0u) {
            slot = k;
            break;
        }
        if (m->v[k].age < oldest) {
            oldest = m->v[k].age;
            slot = k;
        }
    }

    mtn_mid_voice_t *v = &m->v[slot];
    uint8_t raw_p = (uint8_t)(cfg->preset % MTN_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float env_n = (float)cfg->p[2] * 0.01f;

    v->active = 1u;
    v->gate = 1u;
    v->note = note;
    v->age = ++m->age_ctr;
    v->hz = mtn_midi_to_hz((float)note);
    v->vel = mtn_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);
    v->tine_env = 1.0f;
    v->fb_prev = 0.0f;

    float atk = 0.005f, dec = 0.45f, sus = 0.45f, rel = 0.25f;
    switch (pr) {
    case MTN_MID_BARK_TINE:  atk = 0.004f; dec = 0.40f + 0.80f * env_n; sus = 0.25f; rel = 0.18f + 0.25f * env_n; break;
    case MTN_MID_FM_EPIANO:  atk = 0.003f; dec = 0.50f + 0.90f * env_n; sus = 0.20f; rel = 0.22f + 0.30f * env_n; break;
    case MTN_MID_WEST_BRASS: atk = 0.020f + 0.030f * env_n; dec = 0.28f; sus = 0.65f; rel = 0.16f + 0.25f * env_n; break;
    case MTN_MID_FAT_SAW:    atk = 0.010f; dec = 0.35f; sus = 0.58f; rel = 0.24f + 0.35f * env_n; break;
    case MTN_MID_DUB_ORGAN:  atk = 0.002f; dec = 0.14f + 0.18f * env_n; sus = 0.10f; rel = 0.04f + 0.08f * env_n; break;
    default:                 atk = 0.002f; dec = 0.16f + 0.35f * env_n; sus = 0.05f; rel = 0.12f + 0.18f * env_n; break;
    }
    mtn_adsr_set(&v->amp_env, atk, dec, sus, rel, m->sr);
    mtn_adsr_set(&v->flt_env, atk, dec * 0.65f, 0.20f, rel, m->sr);
    mtn_adsr_gate(&v->amp_env, true);
    mtn_adsr_gate(&v->flt_env, true);
}

void mtn_mid_note_on(mtn_mid_t *m, uint8_t root_note, uint8_t vel, mtn_chord_voicing_t voicing, const mtn_track_cfg_t *cfg)
{
    if (!m || !cfg || root_note == 0u) return;

    /* Voicing intervals (Rootless Bill Evans A/B, Quartal, Sus2, Power) */
    int8_t iv[3] = { 0, 0, 0 };
    uint8_t count = 1u;
    switch (voicing) {
    case MTN_CHORD_SINGLE:  count = 1u; iv[0] = 0; break;
    case MTN_CHORD_MIN7_A:  count = 3u; iv[0] = 3; iv[1] = 7;  iv[2] = 10; break; /* b3, 5, b7 */
    case MTN_CHORD_MIN7_B:  count = 3u; iv[0] = -2; iv[1] = 2; iv[2] = 3;  break; /* b7, 9, b3 (compact) */
    case MTN_CHORD_MAJ7_A:  count = 3u; iv[0] = 4; iv[1] = 7;  iv[2] = 11; break; /* 3, 5, 7 */
    case MTN_CHORD_DOM9:    count = 3u; iv[0] = 4; iv[1] = 10; iv[2] = 14; break; /* 3, b7, 9 */
    case MTN_CHORD_QUARTAL: count = 3u; iv[0] = 0; iv[1] = 5;  iv[2] = 10; break; /* 1, 4, b7 (So-What) */
    case MTN_CHORD_SUS2:    count = 3u; iv[0] = 0; iv[1] = 2;  iv[2] = 7;  break; /* 1, 2, 5 */
    default:                count = 3u; iv[0] = 0; iv[1] = 7;  iv[2] = 12; break; /* 1, 5, 8 */
    }
    for (uint8_t i = 0u; i < count; ++i) {
        int n = (int)root_note + (int)iv[i];
        if (n < 48) n += 12;
        if (n > 74) n -= 12;
        mid_trigger_single(m, (uint8_t)n, vel, cfg);
    }
}

void mtn_mid_all_notes_off(mtn_mid_t *m)
{
    if (!m) return;
    for (uint32_t k = 0u; k < MTN_MID_POLY; ++k) {
        m->v[k].gate = 0u;
        mtn_adsr_gate(&m->v[k].amp_env, false);
        mtn_adsr_gate(&m->v[k].flt_env, false);
    }
}

void mtn_mid_process(mtn_mid_t *m, const mtn_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!m || !cfg || !out_l || !out_r) return;

    uint8_t any = 0u;
    for (uint32_t k = 0u; k < MTN_MID_POLY; ++k) {
        if (m->v[k].active && m->v[k].amp_env.stage != 0u) any |= (uint8_t)(1u << k);
        else m->v[k].active = 0u;
    }
    if (!any) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        return;
    }

    uint8_t raw_p = (uint8_t)(cfg->preset % MTN_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float cut_n   = (float)cfg->p[0] * 0.01f;
    float col_n   = (float)cfg->p[1] * 0.01f;
    float mod_n   = (float)cfg->p[3] * 0.01f;
    float inv_sr  = 1.0f / m->sr;

    float base_fc = 420.0f + cut_n * cut_n * 5200.0f;
    float lfo_hz  = (pr == MTN_MID_BARK_TINE) ? 4.8f : ((pr == MTN_MID_DUB_ORGAN) ? 1.4f : 0.7f);
    float lfo_inc = lfo_hz * inv_sr;
    float tine_mul = expf(-4.6f * inv_sr / 0.022f); /* Fast 22ms metallic FM index decay! */

    /* Block-precompute SVF per active voice */
    float dt_v[MTN_MID_POLY];
    for (uint32_t k = 0u; k < MTN_MID_POLY; ++k) {
        if (any & (1u << k)) {
            dt_v[k] = mtn_clampf(m->v[k].hz * inv_sr, 0.0005f, 0.32f);
            float fenv = m->v[k].flt_env.val;
            float fc = base_fc * (1.0f + 1.4f * col_n * fenv);
            mtn_svf_set(&m->v[k].flt, fc, 0.16f + 0.14f * col_n, m->sr);
        } else {
            dt_v[k] = 0.0f;
        }
    }

    static const float k_pan_l[MTN_MID_POLY] = { 0.85f, 1.00f, 1.15f };
    static const float k_pan_r[MTN_MID_POLY] = { 1.15f, 1.00f, 0.85f };

    for (uint32_t i = 0u; i < frames; ++i) {
        float lfo = mtn_sin_phase(m->lfo_ph);
        m->lfo_ph += lfo_inc;
        if (m->lfo_ph >= 1.0f) m->lfo_ph -= 1.0f;

        float acc_l = 0.0f;
        float acc_r = 0.0f;

        for (uint32_t k = 0u; k < MTN_MID_POLY; ++k) {
            if (!(any & (1u << k))) continue;
            mtn_mid_voice_t *v = &m->v[k];
            float amp = mtn_adsr_process(&v->amp_env);
            (void)mtn_adsr_process(&v->flt_env);
            float dt = dt_v[k];
            float s = 0.0f;

            switch (pr) {
            case MTN_MID_BARK_TINE:
            case MTN_MID_FM_EPIANO:
            case MTN_MID_WEST_BRASS: {
                /* Detroit Inharmonic FM Metal Stabs: 1:1.41, 1:2.71, 1:3.70 with crisp 22ms index snap! */
                static const float k_fm_ratio[3] = { 1.414f, 2.718f, 3.700f };
                float ratio = k_fm_ratio[pr % 3u];
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * ratio; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float key_scale = mtn_clampf(1.0f - dt * 5.0f, 0.20f, 1.0f);
                float idx = (0.45f + 1.65f * col_n) * (0.18f + 0.82f * v->tine_env) * key_scale;
                float mp = v->mod_ph + 0.28f * v->fb_prev; mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mtn_sin_phase(mp); v->fb_prev = 0.5f * (v->fb_prev + ms);
                float pm = v->ph1 + idx * ms;
                pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = mtn_sin_phase(pm) * 0.78f + (2.0f * v->ph1 - 1.0f) * 0.22f;
                v->tine_env *= tine_mul;
                break;
            }
            case MTN_MID_FAT_SAW: {
                float det = 0.006f + 0.010f * col_n;
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * (1.0f + det); if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * (1.0f - det); if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                s = 0.44f * (2.0f * v->ph1 - 1.0f) + 0.28f * (2.0f * v->ph2 - 1.0f) + 0.28f * (2.0f * v->ph3 - 1.0f);
                break;
            }
            case MTN_MID_DUB_ORGAN: {
                /* Additive drawbar 1:2:3:4 harmonics */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 2.0f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * 3.0f; if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                s = 0.52f * mtn_sin_phase(v->ph1) + 0.30f * mtn_sin_phase(v->ph2) + 0.18f * mtn_sin_phase(v->ph3);
                break;
            }
            default: { /* DX7 CLAV / FM PLUCK (1:3 modulator w/ self-feedback + fast bite!) */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 3.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float mp = v->mod_ph + 0.30f * v->fb_prev; mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mtn_sin_phase(mp); v->fb_prev = 0.5f * (v->fb_prev + ms);
                float ks = mtn_clampf(1.0f - dt * 11.0f, 0.12f, 1.0f);
                float idx = (0.30f + 0.72f * col_n) * v->tine_env * v->vel * ks;
                float cp = v->ph1 + idx * ms; cp -= (float)(int)cp; if (cp < 0.0f) cp += 1.0f;
                s = mtn_sin_phase(cp);
                v->tine_env *= tine_mul;
                break;
            }
            }

            float lp;
            mtn_svf_step(&v->flt, s, &lp, NULL, NULL);
            float vsig = lp * amp * v->vel * 0.42f;
            if (bank == 1u) {
                vsig = mtn_soft_clip(vsig * 1.18f + 0.12f * mtn_sin_phase(v->ph1 * 2.0f - (v->ph1 >= 0.5f ? 1.0f : 0.0f)) * amp * v->vel);
            } else if (bank == 2u) {
                vsig = mtn_soft_clip(vsig * 1.38f) * 0.88f;
            }
            acc_l += vsig * k_pan_l[k];
            acc_r += vsig * k_pan_r[k];
        }

        /* Auto-pan / Stereo Tremolo for Tine EP & Organ */
        float trem_l = 1.0f, trem_r = 1.0f;
        if (pr == MTN_MID_BARK_TINE || pr == MTN_MID_DUB_ORGAN) {
            float depth = mod_n * 0.45f;
            trem_l = 1.0f - depth * (0.5f + 0.5f * lfo);
            trem_r = 1.0f - depth * (0.5f - 0.5f * lfo);
        }

        out_l[i] = mtn_sanitize(mtn_onepole_hp(&m->hpf_l, acc_l * trem_l));
        out_r[i] = mtn_sanitize(mtn_onepole_hp(&m->hpf_r, acc_r * trem_r));
    }
}

/* ==================== TRACK 4: HI (2-VOICE LEAD / PAD / BELL) ==================== */

void mtn_hi_init(mtn_hi_t *h, float sr)
{
    if (!h) return;
    memset(h, 0, sizeof(*h));
    h->sr = (sr > 8000.0f) ? sr : 44118.0f;
    h->rng = 0x73B2190Fu;
    for (uint32_t k = 0u; k < MTN_HI_POLY; ++k) {
        mtn_adsr_init(&h->v[k].amp_env);
        mtn_adsr_init(&h->v[k].flt_env);
        mtn_svf_reset(&h->v[k].flt);
        h->v[k].cur_hz = 880.0f;
        h->v[k].target_hz = 880.0f;
    }
    mtn_onepole_reset(&h->hpf_l);
    mtn_onepole_reset(&h->hpf_r);
    mtn_onepole_set_hp(&h->hpf_l, 300.0f, h->sr); /* Spec: 300Hz HPF on Techno Filtered Noise */
    mtn_onepole_set_hp(&h->hpf_r, 300.0f, h->sr);
}

void mtn_hi_note_on(mtn_hi_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mtn_track_cfg_t *cfg)
{
    if (!h || !cfg || midi_note == 0u) return;
    /* Keep Hi track in crisp upper register C5..G6 (72..91) */
    while (midi_note < 72u) midi_note = (uint8_t)(midi_note + 12u);
    while (midi_note > 94u) midi_note = (uint8_t)(midi_note - 12u);

    uint8_t raw_p = (uint8_t)(cfg->preset % MTN_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float dec_n = (float)cfg->p[2] * 0.01f;

    /* G-Funk Whistle is classic Mono/Legato; other Hi presets use 2-voice poly */
    uint32_t slot = 0u;
    if (pr != MTN_HI_GFUNK_WHISTLE) {
        if (!h->v[0].active || h->v[0].amp_env.stage == 0u) slot = 0u;
        else if (!h->v[1].active || h->v[1].amp_env.stage == 0u) slot = 1u;
        else slot = (h->v[0].age <= h->v[1].age) ? 0u : 1u;
    }

    mtn_hi_voice_t *v = &h->v[slot];
    float hz = mtn_midi_to_hz((float)midi_note);
    bool legato = (pr == MTN_HI_GFUNK_WHISTLE && v->active && v->amp_env.stage != 0u) || slide;

    v->active = 1u;
    v->gate = 1u;
    v->note = midi_note;
    v->age = ++h->age_ctr;
    v->target_hz = hz;
    if (!legato) v->cur_hz = hz;
    v->vel = mtn_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);

    float atk = 0.005f, dec = 0.35f, sus = 0.30f, rel = 0.25f;
    switch (pr) {
    case MTN_HI_GFUNK_WHISTLE: atk = 0.008f; dec = 0.20f; sus = 0.85f; rel = 0.12f + 0.20f * dec_n; break;
    case MTN_HI_DREAM_PAD:     atk = 0.18f + 0.35f * dec_n; dec = 0.80f; sus = 0.65f; rel = 0.55f + 0.70f * dec_n; break;
    case MTN_HI_DARK_BELL:     atk = 0.002f; dec = 0.35f + 1.10f * dec_n; sus = 0.0f; rel = 0.25f + 0.60f * dec_n; break;
    case MTN_HI_GLASS_PLUCK:   atk = 0.002f; dec = 0.12f + 0.35f * dec_n; sus = 0.0f; rel = 0.10f + 0.20f * dec_n; break;
    case MTN_HI_TAPE_FLUTE:    atk = 0.045f; dec = 0.30f; sus = 0.72f; rel = 0.18f + 0.25f * dec_n; break;
    default:                   atk = 0.003f; dec = 0.10f + 0.22f * dec_n; sus = 0.05f; rel = 0.08f + 0.12f * dec_n; break;
    }
    mtn_adsr_set(&v->amp_env, atk, dec, sus, rel, h->sr);
    mtn_adsr_set(&v->flt_env, atk, dec * 0.75f, 0.20f, rel, h->sr);
    if (!legato) {
        mtn_adsr_gate(&v->amp_env, true);
        mtn_adsr_gate(&v->flt_env, true);
    }
}

void mtn_hi_all_notes_off(mtn_hi_t *h)
{
    if (!h) return;
    for (uint32_t k = 0u; k < MTN_HI_POLY; ++k) {
        h->v[k].gate = 0u;
        mtn_adsr_gate(&h->v[k].amp_env, false);
        mtn_adsr_gate(&h->v[k].flt_env, false);
    }
}

void mtn_hi_process(mtn_hi_t *h, const mtn_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!h || !cfg || !out_l || !out_r) return;

    uint8_t any = 0u;
    for (uint32_t k = 0u; k < MTN_HI_POLY; ++k) {
        if (h->v[k].active && h->v[k].amp_env.stage != 0u) any |= (uint8_t)(1u << k);
        else h->v[k].active = 0u;
    }
    if (!any) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        return;
    }

    uint8_t raw_p = (uint8_t)(cfg->preset % MTN_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float cut_n = (float)cfg->p[0] * 0.01f;
    float gld_n = (float)cfg->p[1] * 0.01f;
    float air_n = (float)cfg->p[3] * 0.01f;
    float inv_sr = 1.0f / h->sr;

    float glide_s = 0.012f + 0.160f * gld_n;
    float glide_c = 1.0f - expf(-1.0f / (glide_s * h->sr));
    float vib_inc = ((pr == MTN_HI_TAPE_FLUTE) ? 5.2f : 5.6f) * inv_sr;
    float vib_depth = (pr == MTN_HI_GFUNK_WHISTLE || pr == MTN_HI_TAPE_FLUTE) ? (0.005f + 0.016f * gld_n) : (0.003f * gld_n);

    /* Track 4 Filtered Noise Texture: 300Hz HPF -> Resonant BPF (N drone / X short jet / Sweep riser) */
    for (uint32_t k = 0u; k < MTN_HI_POLY; ++k) {
        if (any & (1u << k)) {
            float sweep = (pr == 0u || pr == 3u) ? (1.0f - h->v[k].flt_env.val) : h->v[k].flt_env.val;
            float fc = mtn_clampf(420.0f + (cut_n * 0.65f + 0.55f * sweep) * 7800.0f, 350.0f, 9500.0f);
            float q  = mtn_clampf(0.45f + 0.42f * gld_n, 0.35f, 0.88f);
            mtn_svf_set(&h->v[k].flt, fc, q, h->sr);
        }
    }

    for (uint32_t i = 0u; i < frames; ++i) {
        float vib = mtn_sin_phase(h->vib_ph);
        h->vib_ph += vib_inc;
        if (h->vib_ph >= 1.0f) h->vib_ph -= 1.0f;
        float noise = mtn_rng_bipolar(&h->rng);

        float acc_l = 0.0f, acc_r = 0.0f;
        for (uint32_t k = 0u; k < MTN_HI_POLY; ++k) {
            if (!(any & (1u << k))) continue;
            mtn_hi_voice_t *v = &h->v[k];
            float amp = mtn_adsr_process(&v->amp_env);
            float fenv = mtn_adsr_process(&v->flt_env);

            v->cur_hz += (v->target_hz - v->cur_hz) * glide_c;
            float dt = mtn_clampf(v->cur_hz * (1.0f + vib_depth * vib) * inv_sr, 0.001f, 0.36f);
            float s = 0.0f;

            switch (pr) {
            case MTN_HI_GFUNK_WHISTLE: {
                /* Classic West Coast G-Funk sine/triangle + filtered saw whistle lead */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                float tri = 4.0f * (v->ph1 < 0.5f ? v->ph1 : (1.0f - v->ph1)) - 1.0f;
                float saw = 2.0f * v->ph1 - 1.0f;
                s = mtn_sin_phase(v->ph1) * 0.45f + tri * 0.35f + saw * (0.20f + 0.25f * air_n);
                break;
            }
            case MTN_HI_DREAM_PAD: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.008f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                float saw = 0.5f * ((2.0f * v->ph1 - 1.0f) + (2.0f * v->ph2 - 1.0f));
                float tri = 4.0f * (v->ph1 < 0.5f ? v->ph1 : (1.0f - v->ph1)) - 1.0f;
                s = saw * 0.55f + tri * 0.35f + noise * (0.04f + 0.10f * air_n);
                break;
            }
            case MTN_HI_DARK_BELL: {
                /* Chowning inharmonic 1:3.51 bell with key-scaling against aliasing */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 3.51f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mtn_clampf(1.0f - dt * 6.0f, 0.12f, 1.0f);
                float idx = (0.22f + 0.55f * air_n) * fenv * ks;
                float mp = v->mod_ph + 0.28f * v->hi_fb_prev; mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mtn_sin_phase(mp); v->hi_fb_prev = 0.5f * (v->hi_fb_prev + ms);
                float pm = v->ph1 + idx * ms;
                pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = mtn_sin_phase(pm);
                break;
            }
            case MTN_HI_GLASS_PLUCK: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 2.01f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mtn_clampf(1.0f - dt * 5.0f, 0.15f, 1.0f);
                float idx = (0.18f + 0.45f * air_n) * fenv * ks;
                float mp = v->mod_ph + 0.28f * v->hi_fb_prev; mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mtn_sin_phase(mp); v->hi_fb_prev = 0.5f * (v->hi_fb_prev + ms);
                float pm = v->ph1 + idx * ms;
                pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = mtn_sin_phase(pm);
                break;
            }
            case MTN_HI_TAPE_FLUTE: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 2.0f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                s = 0.72f * mtn_sin_phase(v->ph1) + 0.18f * mtn_sin_phase(v->ph2) + noise * (0.06f + 0.14f * air_n);
                break;
            }
            default: { /* MTN_HI_RAGGA_STAB */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                float pls = (v->ph1 < 0.32f) ? 0.8f : -0.8f;
                float saw = 2.0f * v->ph1 - 1.0f;
                s = 0.55f * pls + 0.45f * saw;
                break;
            }
            }

            /* Filtered Noise Texture: white/pink noise + subtle metallic FM sheen -> Resonant BPF */
            float bp, hp_n;
            float nsrc = noise * (0.85f + 0.25f * air_n) + s * 0.12f;
            mtn_svf_step(&v->flt, nsrc, NULL, &bp, &hp_n);
            float vsig = mtn_soft_clip((bp * 1.15f + hp_n * 0.25f * air_n)) * amp * v->vel * 0.58f;
            if (bank == 1u) {
                vsig = vsig * 0.88f + 0.16f * mtn_sin_phase(v->ph1 * 2.0f - (v->ph1 >= 0.5f ? 1.0f : 0.0f)) * amp * v->vel;
            } else if (bank == 2u) {
                vsig = mtn_soft_clip(vsig * 1.32f) * 0.90f;
            }
            acc_l += vsig * (k == 0u ? 0.90f : 1.12f);
            acc_r += vsig * (k == 0u ? 1.12f : 0.90f);
        }

        out_l[i] = mtn_sanitize(mtn_onepole_hp(&h->hpf_l, acc_l));
        out_r[i] = mtn_sanitize(mtn_onepole_hp(&h->hpf_r, acc_r));
    }
}
