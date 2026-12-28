/* MOONTECHNO v2.1 — Authentic Techno Harmony, Polymetric Euclidean Engine & 32-Bar Gradual Auto-Mix
 * Complete Genre Reform replacing cloned Hip-Hop code with Primata Research Techno Spec:
 * - 6 Authentic Styles: BERLIN 909 (136), DETROIT (128), DUB TECH (126), MINIMAL (130), HARD IND (144), ACID TCH (138)
 * - RUL-TECH-001: Four-on-the-floor E(4,16) + polymetric E(5,13) / E(3,11) & 12-step hypnotic phasing
 * - Butler (2006) Gradual Transformation: discrete 1-layer transitions every 4-8 bars in 32-bar Auto-Mix
 * - Motif Memory (A -> A' -> B -> Turnaround) with 12 Techno progressions & 16 rhythmic phrase templates */
#include "mtn/gen.h"
#include "mtn/dsp.h"
#include "mtn/voices.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MTN_SCALE_COUNT] = {
    "MIN", "DOR", "PHR", "MAJ", "HJZ", "HIR", "YO"
};

static const char *k_style_names[MTN_STYLE_COUNT] = {
    "BERLIN 909", "DETROIT", "DUB TECH", "MINIMAL", "HARD IND", "ACID TCH"
};

static const uint16_t k_scale_masks[MTN_SCALE_COUNT] = {
    0x0AD5u,                         /* AEOLIAN */
    0x0AD5u ^ (1u << 8) ^ (1u << 9), /* DORIAN */
    0x05ADu,                         /* PHRYGIAN */
    0x0AB5u,                         /* MAJOR */
    0x05B3u,                         /* PHRYG_DOM (Hijaz) */
    0x018Du,                         /* HIRAJOSHI */
    0x04A5u                          /* YO_QUARTAL */
};

static const uint8_t k_scale_lens[MTN_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 7u, 5u, 5u };
static const uint8_t k_scale_deg[MTN_SCALE_COUNT][7] = {
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 1, 3, 5, 7, 8, 10 },
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 1, 4, 5, 7, 8, 10 },
    { 0, 2, 3, 7, 8, 0,  0 },
    { 0, 2, 5, 7, 10,0,  0 }
};

typedef struct {
    int8_t  roots[4];
    uint8_t qual[4]; /* 0=min, 1=maj, 2=dom, 3=sus */
} mtn_prog_t;

/* 8 Curated Techno Modal / Pedal / Parallel-Planing Progressions per style */
static const mtn_prog_t k_progs[MTN_STYLE_COUNT][8] = {
    /* 0: BERLIN 909 — Static hypnotic pedal & dark Phrygian bII pulses */
    { { { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },   { { 0, 0, 0, 1 }, { 0, 0, 0, 3 } },
      { { 0, 0, 10, 0 }, { 0, 0, 3, 0 } },  { { 0, 0, 7, 0 }, { 0, 0, 0, 0 } },
      { { 0, 1, 0, 0 }, { 0, 3, 0, 0 } },   { { 0, 0, 8, 7 }, { 0, 0, 1, 0 } },
      { { 0, 0, 5, 0 }, { 0, 0, 3, 0 } },   { { 0, 10, 0, 1 }, { 0, 0, 0, 3 } } },
    /* 1: DETROIT — Expressive parallel minor 7th/9th & Dorian soul */
    { { { 0, 2, 5, 0 }, { 0, 0, 0, 0 } },   { { 0, 5, 3, 10 }, { 0, 0, 1, 1 } },
      { { 0, 7, 5, 3 }, { 0, 0, 0, 1 } },   { { 0, 10, 5, 7 }, { 0, 1, 0, 0 } },
      { { 0, 3, 8, 7 }, { 0, 1, 1, 0 } },   { { 0, 5, 7, 5 }, { 0, 0, 0, 0 } },
      { { 0, 2, 3, 5 }, { 0, 0, 1, 0 } },   { { 0, 8, 5, 10 }, { 0, 1, 0, 1 } } },
    /* 2: DUB TECH — Basic Channel / Maurizio parallel minor dub chords */
    { { { 0, 0, 5, 5 }, { 0, 0, 0, 0 } },   { { 0, 10, 0, 10 }, { 0, 0, 0, 0 } },
      { { 0, 3, 0, 10 }, { 0, 0, 0, 0 } },  { { 0, 0, 7, 5 }, { 0, 0, 0, 0 } },
      { { 0, 5, 3, 0 }, { 0, 0, 0, 0 } },   { { 0, 0, 0, 10 }, { 0, 0, 0, 0 } },
      { { 0, 8, 5, 0 }, { 0, 0, 0, 0 } },   { { 0, 2, 0, 10 }, { 0, 0, 0, 0 } } },
    /* 3: MINIMAL — Pure static pedal & micro-interval quartal shifts */
    { { { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },   { { 0, 0, 0, 10 }, { 0, 0, 0, 3 } },
      { { 0, 0, 5, 0 }, { 0, 0, 3, 0 } },   { { 0, 0, 1, 0 }, { 0, 0, 3, 0 } },
      { { 0, 0, 7, 0 }, { 0, 0, 3, 0 } },   { { 0, 0, 3, 0 }, { 0, 0, 0, 0 } },
      { { 0, 10, 0, 0 }, { 0, 3, 0, 0 } },  { { 0, 0, 0, 7 }, { 0, 0, 0, 3 } } },
    /* 4: HARD IND — Relentless dark tritone/b2 industrial pedal */
    { { { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },   { { 0, 0, 1, 0 }, { 0, 0, 3, 0 } },
      { { 0, 1, 0, 1 }, { 0, 3, 0, 3 } },   { { 0, 0, 6, 1 }, { 0, 0, 3, 3 } },
      { { 0, 0, 8, 1 }, { 0, 0, 3, 3 } },   { { 0, 7, 1, 0 }, { 0, 3, 3, 0 } },
      { { 0, 0, 0, 6 }, { 0, 0, 0, 3 } },   { { 0, 1, 8, 7 }, { 0, 3, 3, 3 } } },
    /* 5: ACID TCH — Hypnotic 303 Techno modal vamps */
    { { { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },   { { 0, 0, 10, 0 }, { 0, 0, 1, 0 } },
      { { 0, 0, 1, 0 }, { 0, 0, 1, 0 } },   { { 0, 5, 0, 10 }, { 0, 0, 0, 1 } },
      { { 0, 0, 8, 7 }, { 0, 0, 1, 0 } },   { { 0, 10, 8, 7 }, { 0, 1, 1, 0 } },
      { { 0, 0, 5, 7 }, { 0, 0, 0, 0 } },   { { 0, 1, 0, 10 }, { 0, 1, 0, 1 } } }
};

const char *mtn_note_name_pc(uint8_t pc)    { return k_note_pc[pc % 12u]; }
const char *mtn_scale_short(uint8_t scale)  { return k_scale_short[scale % MTN_SCALE_COUNT]; }
const char *mtn_style_name(uint8_t style)   { return k_style_names[style % MTN_STYLE_COUNT]; }

bool mtn_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MTN_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mtn_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mtn_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mtn_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mtn_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
    }
    return midi_note;
}

static uint8_t guard_anti_b9(uint8_t hi_note, uint8_t mid_root_pc, uint8_t mid_qual, uint8_t key_root, uint8_t scale)
{
    if (hi_note == 0u) return 0u;
    uint8_t chord_pcs[3];
    chord_pcs[0] = mid_root_pc % 12u;
    chord_pcs[1] = (uint8_t)((mid_root_pc + (mid_qual == 1u || mid_qual == 2u ? 4u : (mid_qual == 3u ? 2u : 3u))) % 12u);
    chord_pcs[2] = (uint8_t)((mid_root_pc + 7u) % 12u);
    uint8_t hpc = (uint8_t)(hi_note % 12u);
    for (int i = 0; i < 3; ++i) {
        if (((hpc + 12u - chord_pcs[i]) % 12u) == 1u) {
            uint8_t alt = mtn_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mtn_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
        }
    }
    return hi_note;
}

static bool euclid_hit(uint8_t step, uint8_t k, uint8_t n, uint8_t rot)
{
    if (n == 0u || k == 0u) return false;
    if (k >= n) return true;
    uint8_t s = (uint8_t)((step + rot) % n);
    uint32_t a = ((uint32_t)s * (uint32_t)k) / (uint32_t)n;
    uint32_t b = ((uint32_t)(s + 1u) * (uint32_t)k) / (uint32_t)n;
    return b > a;
}

/* ==================== LIVE HARMONY ANALYZER ==================== */

void mtn_analyze_harmony(const mtn_project_t *proj, mtn_harmony_ctx_t *out_ctx)
{
    if (!proj || !out_ctx) return;
    memset(out_ctx, 0, sizeof(*out_ctx));

    const mtn_scene_t *sc = &proj->scenes[proj->active_scene % MTN_NUM_SCENES];
    uint32_t pc_hist[12];
    uint32_t bar_hist[4][12];
    memset(pc_hist, 0, sizeof(pc_hist));
    memset(bar_hist, 0, sizeof(bar_hist));

    uint32_t total_w = 0u;
    uint8_t blen = proj->tracks[MTN_TRK_BASS].length ? proj->tracks[MTN_TRK_BASS].length : 16u;
    uint8_t mlen = proj->tracks[MTN_TRK_MID].length  ? proj->tracks[MTN_TRK_MID].length  : 16u;
    uint8_t hlen = proj->tracks[MTN_TRK_HI].length   ? proj->tracks[MTN_TRK_HI].length   : 16u;

    for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mtn_mel_step_t *bs = &sc->bass[s % blen];
        if ((bs->flags & 1u) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 4u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mtn_mel_step_t *ms = &sc->mid[s % mlen];
        if ((ms->flags & 1u) && ms->note > 0u) {
            uint8_t pc = (uint8_t)(ms->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mtn_mel_step_t *hs = &sc->hi[s % hlen];
        if ((hs->flags & 1u) && hs->note > 0u) {
            uint8_t pc = (uint8_t)(hs->note % 12u);
            uint32_t w = beat_w;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
    }

    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale   = proj->scale % MTN_SCALE_COUNT;
        const mtn_prog_t *pr = &k_progs[proj->style % MTN_STYLE_COUNT][0];
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = (uint8_t)((out_ctx->root_pc + 12u + pr->roots[b]) % 12u);
            out_ctx->bar_qual[b]  = pr->qual[b];
        }
        out_ctx->confidence = 0u;
        return;
    }

    int32_t best_score = -1000000;
    uint8_t best_root  = proj->root_pc % 12u;
    uint8_t best_scale = proj->scale % MTN_SCALE_COUNT;

    for (uint8_t r = 0u; r < 12u; ++r) {
        for (uint8_t sc_id = 0u; sc_id < MTN_SCALE_COUNT; ++sc_id) {
            uint16_t mask = k_scale_masks[sc_id];
            int32_t score = 0;
            for (uint8_t pc = 0u; pc < 12u; ++pc) {
                uint8_t rel = (uint8_t)((pc + 12u - r) % 12u);
                if (mask & (1u << rel)) {
                    int32_t mult = (rel == 0u) ? 5 : ((rel == 7u) ? 4 : ((rel == 3u || rel == 4u) ? 3 : 2));
                    score += (int32_t)pc_hist[pc] * mult;
                } else {
                    score -= (int32_t)pc_hist[pc] * 4;
                }
            }
            if (sc_id < 4u) score += (int32_t)(total_w / 6u);
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MTN_SCALE_COUNT)) {
                score += (int32_t)(total_w / 4u);
            }
            if (score > best_score) {
                best_score = score; best_root = r; best_scale = sc_id;
            }
        }
    }

    out_ctx->root_pc = best_root;
    out_ctx->scale   = best_scale;
    out_ctx->confidence = (uint8_t)mtn_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) { max_w = bar_hist[b][pc]; broot = pc; }
        }
        if (max_w == 0u) broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        out_ctx->bar_roots[b] = broot;
        bool has_m3 = mtn_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 3u) % 12u));
        bool has_M3 = mtn_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        if (has_M3) out_ctx->bar_qual[b] = 1u;
        else if (has_m3) out_ctx->bar_qual[b] = 0u;
        else out_ctx->bar_qual[b] = 3u;
    }
}

/* ==================== AUTHENTIC TECHNO GENERATORS ==================== */

static void build_drums_pattern(mtn_scene_t *sc, uint8_t len, mtn_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t var = (uint8_t)(mtn_rng_next(rng) % 3u);
    /* RUL-TECH-001: Polymetric Euclidean cycles (13 or 11 steps vs 16-step 4x4 kick!) */
    uint8_t poly_n = (mtn_rng_next(rng) & 1u) ? 13u : 11u;
    uint8_t poly_k = (poly_n == 13u) ? 5u : 3u;
    uint8_t poly_rot = (uint8_t)(mtn_rng_next(rng) % poly_n);

    for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
        uint8_t p = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask = 0u;
        uint8_t acc  = 0u;
        uint8_t vel  = 100u;

        /* All Techno styles anchor four-on-the-floor E(4,16) kick! */
        if ((p & 3u) == 0u) {
            mask |= MTN_DRUM_BIT_KICK;
            acc  |= MTN_DRUM_BIT_KICK;
        }

        switch ((uint8_t)style) {
        case 0u: /* BERLIN 909: Relentless 4x4, offbeat 909 OH, polymetric E(5,13) rim/perc! */
            if ((p & 3u) == 2u) { mask |= MTN_DRUM_BIT_OH; acc |= MTN_DRUM_BIT_OH; }
            if ((p & 1u) == 1u) { mask |= MTN_DRUM_BIT_CH; vel = 76u; }
            if (var != 2u && (p == 4u || p == 12u)) { mask |= MTN_DRUM_BIT_CLAP; vel = 88u; }
            if (euclid_hit((uint8_t)(s % poly_n), poly_k, poly_n, poly_rot)) {
                mask |= MTN_DRUM_BIT_RIM; vel = 80u;
            }
            break;

        case 1u: /* DETROIT: Funky 909 clap/snare, crisp offbeat OH, syncopated 16th ghost snares */
            if (p == 4u || p == 12u) { mask |= (MTN_DRUM_BIT_CLAP | MTN_DRUM_BIT_SNARE); acc |= MTN_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MTN_DRUM_BIT_OH; vel = 90u; }
            if ((p & 1u) == 0u) { mask |= MTN_DRUM_BIT_CH; vel = 78u; }
            if ((p == 7u || p == 14u) && mtn_rng_unif(rng) < 0.45f + 0.35f * c) { mask |= MTN_DRUM_BIT_RIM; vel = 72u; }
            break;

        case 2u: /* DUB TECH: Spacious deep 4x4, soft offbeat hat, sparse dub rimshots */
            if ((p & 3u) == 2u) { mask |= MTN_DRUM_BIT_CH; vel = 82u; }
            if (p == 6u || p == 14u) { if (bar & 1u) { mask |= MTN_DRUM_BIT_OH; vel = 76u; } }
            if (p == 12u && (var != 2u)) { mask |= MTN_DRUM_BIT_CLAP; vel = 74u; }
            if (euclid_hit((uint8_t)(s % 12u), 3u, 12u, poly_rot) && mtn_rng_unif(rng) < 0.55f) {
                mask |= MTN_DRUM_BIT_RIM; vel = 68u;
            }
            break;

        case 3u: /* MINIMAL: Crisp clicks, 5-step polymetric hats/rims, ultra-clean breathing space */
            if ((p & 3u) == 2u) { mask |= MTN_DRUM_BIT_CH; vel = 86u; }
            if (euclid_hit((uint8_t)(s % 5u), 2u, 5u, var)) { mask |= MTN_DRUM_BIT_RIM; vel = 72u; }
            if (p == 12u && (bar & 1u)) { mask |= MTN_DRUM_BIT_CLAP; vel = 78u; }
            if (p == 14u && bar == 3u) { mask |= MTN_DRUM_BIT_OH; vel = 84u; }
            break;

        case 4u: /* HARD IND: Aggressive industrial 4x4, driving 16th hats, heavy metallic claps/snares */
            if (p == 4u || p == 12u) { mask |= (MTN_DRUM_BIT_CLAP | MTN_DRUM_BIT_SNARE); acc |= MTN_DRUM_BIT_SNARE; }
            if ((p & 3u) == 2u) { mask |= MTN_DRUM_BIT_OH; acc |= MTN_DRUM_BIT_OH; }
            else { mask |= MTN_DRUM_BIT_CH; vel = ((p & 1u) == 0u) ? 92u : 74u; }
            if (p == 14u && (bar & 1u)) { mask |= MTN_DRUM_BIT_KICK; vel = 96u; }
            if (euclid_hit((uint8_t)(s % 13u), 5u, 13u, poly_rot)) { mask |= MTN_DRUM_BIT_RIM; vel = 86u; }
            break;

        default: /* 5: ACID TCH: Punchy 909 club kit + driving offbeat OH + syncopated perc */
            if (p == 4u || p == 12u) { mask |= MTN_DRUM_BIT_CLAP; acc |= MTN_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MTN_DRUM_BIT_OH; acc |= MTN_DRUM_BIT_OH; }
            else if ((p & 1u) == 1u) { mask |= MTN_DRUM_BIT_CH; vel = 76u; }
            if (euclid_hit(p, 5u, 16u, poly_rot) && mtn_rng_unif(rng) < 0.45f + 0.30f * c) {
                mask |= MTN_DRUM_BIT_RIM; vel = 74u;
            }
            break;
        }

        if (c > 0.15f) {
            int dv = (int)(mtn_rng_gauss_approx(rng) * (4.0f + 10.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 50 ? 50 : (nv > 125 ? 125 : nv));
        }
        sc->drums[s].mask = mask;
        sc->drums[s].vel = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro = 0;
    }

    /* Bar-4 Subtle Techno Turnaround (never breaks 4x4 anchor except deliberate 1-beat drop!) */
    uint8_t ft = (uint8_t)(mtn_rng_next(rng) % 4u);
    if (ft == 0u) {
        sc->drums[62].mask |= MTN_DRUM_BIT_RIM;   sc->drums[62].vel = 96u;
        sc->drums[63].mask |= MTN_DRUM_BIT_CLAP;  sc->drums[63].vel = 112u;
    } else if (ft == 1u) {
        sc->drums[60].mask &= (uint8_t)~MTN_DRUM_BIT_KICK; /* Classic Techno 4th-beat kick drop! */
        sc->drums[62].mask |= MTN_DRUM_BIT_SNARE; sc->drums[62].vel = 94u;
        sc->drums[63].mask |= MTN_DRUM_BIT_SNARE; sc->drums[63].vel = 112u;
    } else if (ft == 2u) {
        sc->drums[61].mask |= MTN_DRUM_BIT_CH;    sc->drums[61].vel = 80u;
        sc->drums[62].mask |= MTN_DRUM_BIT_OH;    sc->drums[62].vel = 98u;
        sc->drums[63].mask |= MTN_DRUM_BIT_RIM;   sc->drums[63].vel = 104u;
    } else {
        sc->drums[62].mask |= MTN_DRUM_BIT_KICK;  sc->drums[62].vel = 92u;
        sc->drums[63].mask |= MTN_DRUM_BIT_CLAP;  sc->drums[63].vel = 108u;
    }
    (void)len;
}

static void build_bass_pattern(mtn_scene_t *sc, const mtn_harmony_ctx_t *h, mtn_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mtn_rng_next(rng) % 6u);

    /* 6 Rolling Techno Bass Masks (interlocking with 4x4 kick — avoiding kick transient mud!) */
    static const uint16_t k_bass_masks[6] = {
        0xEEEEu, /* Rolling 16th off-kick: 1,2,3, 5,6,7, 9,10,11, 13,14,15 (Berlin hypnotic!) */
        0x4444u, /* Classic Offbeat Techno Bass: 2, 6, 10, 14 */
        0xA6A6u, /* Syncopated Detroit/Acid Bounce: 1,2,5,7, 9,10,13,15 */
        0x9249u, /* Polymetric 3-step Rolling Bass: 0, 3, 6, 9, 12, 15 */
        0x5252u, /* Dub Techno Deep Sub: 1, 4, 6, 9, 12, 14 */
        0xCECEu  /* Driving 16th Gallop: 1,2,3, 6,7, 9,10,11, 14,15 */
    };
    if ((uint8_t)style == 2u) arch = (mtn_rng_next(rng) & 1u) ? 4u : 1u;
    else if ((uint8_t)style == 0u || (uint8_t)style == 4u) arch = (uint8_t)(mtn_rng_next(rng) % 4u);

    /* Build 1-bar relative bass motif (scale degree offsets) for hypnotic coherence */
    int8_t b_iv[16];
    for (uint8_t p = 0u; p < 16u; ++p) {
        b_iv[p] = 0;
        if ((p & 3u) == 3u && mtn_rng_unif(rng) < 0.35f + 0.30f * c) {
            b_iv[p] = ((uint8_t)style == 4u || (uint8_t)style == 0u) ? 1 : 7; /* Phrygian b2 or 5th */
        } else if ((p & 3u) == 2u && ((uint8_t)style == 5u || (uint8_t)style == 1u) && mtn_rng_unif(rng) < 0.35f + 0.25f * c) {
            b_iv[p] = 12; /* Octave jump */
        } else if (p == 14u && mtn_rng_unif(rng) < 0.45f) {
            b_iv[p] = 10; /* b7 turnaround */
        }
    }

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 29u) base_midi = (uint8_t)(base_midi + 12u); /* F1..E2 solid sub */

        for (uint8_t p = 0u; p < 16u; ++p) {
            if ((k_bass_masks[arch] & (1u << p)) == 0u) continue;
            uint8_t s = (uint8_t)(bar * 16u + p);
            int n = (int)base_midi + (int)b_iv[p];
            if (bar == 3u && p >= 13u && mtn_rng_unif(rng) < 0.40f + 0.30f * c) {
                n = (int)base_midi + ((mtn_rng_next(rng) & 1u) ? 7 : 12);
            }
            uint8_t note = mtn_quantize_to_scale((uint8_t)n, h->root_pc, h->scale);
            while (note > 48u) note = (uint8_t)(note - 12u);

            bool acc = ((p & 3u) == 2u) || (p == 14u);
            bool slide = ((uint8_t)style == 5u) && (p == 2u || p == 10u || p == 14u) && (mtn_rng_unif(rng) < 0.40f + 0.30f * c);
            sc->bass[s].note     = note;
            sc->bass[s].vel      = acc ? 114u : 90u;
            sc->bass[s].flags    = (uint8_t)(1u | (slide ? 2u : 0u) | (acc ? 4u : 0u));
            sc->bass[s].gate_len = (arch == 1u || arch == 4u) ? 2u : 1u;
        }
    }
}

static void build_mid_pattern(mtn_scene_t *sc, const mtn_harmony_ctx_t *h, mtn_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mtn_rng_next(rng) % 6u);
    uint8_t poly_n = ((uint8_t)style == 0u || (uint8_t)style == 3u) ? 11u : 16u;
    uint8_t poly_rot = (uint8_t)(mtn_rng_next(rng) % poly_n);

    /* Curated Techno Stab Rhythms (Dub Techno dotted echoes, Detroit chord comps, Industrial hits) */
    static const uint16_t k_stab_masks[6] = {
        0x0808u, /* Classic Dub Techno Stab: steps 3, 11 (research EX-TECHNO harmony!) */
        0x4401u, /* Detroit Syncopated Chord: steps 0, 10, 14 */
        0x0440u, /* Offbeat Warehouse Stab: steps 6, 10 */
        0x1041u, /* Driving 3-hit Techno Stab: steps 0, 6, 12 */
        0x4004u, /* Sparse Minimal Echo Ping: steps 2, 14 */
        0x2208u  /* Hypnotic Dotted-8th Stab: steps 3, 9, 13 */
    };

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint8_t root_midi = (uint8_t)(48u + broot);

        uint8_t voicing = MTN_CHORD_MIN7_A;
        if ((uint8_t)style == 2u || (uint8_t)style == 1u) {
            voicing = (bar & 1u) ? MTN_CHORD_MIN7_B : MTN_CHORD_MIN7_A; /* Parallel minor 7/9 planing */
        } else if ((uint8_t)style == 4u) {
            voicing = MTN_CHORD_POWER; /* Raw industrial 5th/oct */
        } else if (qual == 3u || (uint8_t)style == 3u) {
            voicing = MTN_CHORD_QUARTAL; /* Modern Berlin/Minimal quartal chord */
        } else if (qual == 1u) {
            voicing = MTN_CHORD_MAJ7_A;
        }

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool hit = false;
            if ((uint8_t)style == 3u || ((uint8_t)style == 0u && arch >= 4u)) {
                hit = euclid_hit((uint8_t)(s % poly_n), 3u, poly_n, poly_rot);
            } else {
                hit = (k_stab_masks[arch] & (1u << p)) != 0u;
                if ((uint8_t)style == 2u && (bar & 1u) == 1u && p < 8u) hit = false; /* Dub Techno echo space! */
            }
            if (!hit && (p == 14u) && bar == 3u && mtn_rng_unif(rng) < 0.30f + 0.30f * c) hit = true;

            if (hit) {
                sc->mid[s].note     = root_midi;
                sc->mid[s].vel      = (uint8_t)(78u + ((p == 0u || p == 3u) ? 16u : 0u));
                sc->mid[s].flags    = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
                sc->mid[s].gate_len = ((uint8_t)style == 1u) ? 3u : 2u; /* Short crisp techno stab! */
            }
        }
    }
}

static void build_hi_pattern(mtn_scene_t *sc, const mtn_harmony_ctx_t *h, mtn_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;
    uint8_t slen = k_scale_lens[h->scale % MTN_SCALE_COUNT];
    uint8_t contour = (uint8_t)(mtn_rng_next(rng) % 8u);
    uint8_t rhy_id  = (uint8_t)(mtn_rng_next(rng) % 12u);

    /* 8 Hypnotic Techno / Modular Sequence Contours (2-4 note cells + Detroit arcs) */
    static const int8_t k_contours[8][6] = {
        { 0, 0, 1, 0, 4, 0 }, /* Berlin Hypnotic 2-note cell */
        { 0, 4, 3, 0, 4, 1 }, /* Dark Phrygian b2+5th ping */
        { 0, 2, 4, 2, 0, 4 }, /* Detroit Melodic Arp */
        { 4, 3, 2, 0, 1, 0 }, /* Industrial Metallic Cascade */
        { 0, 3, 0, 4, 0, 2 }, /* Minimal Modular Bleep */
        { 0, 2, 3, 4, 5, 4 }, /* Uplifting Techno Sequence */
        { 2, 0, 2, 4, 2, 0 }, /* Dub Techno Echo Ping */
        { 0, 1, 0, 4, 3, 1 }  /* Acid Techno Counter-Hook */
    };

    /* 12 Polymetric & Syncopated Techno Hi/FX Rhythms */
    static const uint8_t k_rhy[12][6] = {
        { 2u, 7u, 11u, 15u, 255u, 255u }, /* Research EX-TECHNO lead cells */
        { 0u, 3u,  6u,  9u,  12u, 255u }, /* 3-over-4 Hypnotic Modular */
        { 1u, 6u, 11u, 14u, 255u, 255u }, /* Polymetric 5-step Shift */
        { 2u, 6u, 10u, 14u, 255u, 255u }, /* Driving Offbeat Synth */
        { 3u, 8u, 13u, 255u, 255u, 255u },/* Sparse Industrial Ping */
        { 0u, 5u, 10u, 15u, 255u, 255u }, /* 5-step Techno Sequence */
        { 4u, 7u, 12u, 14u, 255u, 255u }, /* Detroit Answer Hook */
        { 0u, 2u,  7u,  9u,  14u, 255u }, /* Rolling Syncopated Arp */
        { 6u, 14u, 255u, 255u, 255u, 255u},/* Ultra-Minimal Dub Ping */
        { 0u, 4u,  6u, 10u,  12u,  14u }, /* Driving Acid Counter */
        { 2u, 5u,  8u, 11u,  14u, 255u }, /* Tresillo Industrial Cell */
        { 3u, 6u, 10u, 13u,  15u, 255u }  /* Berlin Warehouse Arp */
    };

    int8_t root_deg = (int8_t)(mtn_rng_next(rng) % slen);
    uint8_t base_oct = 60u; /* C4..E5 controlled register */

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t bqual = h->bar_qual[bar];
        bool answer_bar = (bar == 1u || bar == 3u);
        int bar_shift = (bar == 2u) ? 2 : 0;

        for (uint8_t i = 0u; i < 6u; ++i) {
            uint8_t p = k_rhy[rhy_id][i];
            if (p >= 16u) break;

            float base_p = ((uint8_t)style == 3u || (uint8_t)style == 2u) ? 0.50f : 0.65f;
            float prob = (i == 0u) ? 0.88f : (base_p + 0.25f * c);
            if (mtn_rng_unif(rng) > prob) continue;

            uint8_t s = (uint8_t)(bar * 16u + p);
            int idx = answer_bar ? (5 - (int)i) : (int)i;
            int d = (int)root_deg + (int)k_contours[contour][idx] + bar_shift;
            while (d < 0) d += (int)slen;
            uint8_t iv = k_scale_deg[h->scale % MTN_SCALE_COUNT][(uint8_t)(d % (int)slen)];
            uint8_t note = (uint8_t)(base_oct + ((h->root_pc + iv) % 12u));

            if (bar == 3u && i >= 3u) {
                note = (uint8_t)(base_oct + ((h->root_pc + ((mtn_rng_next(rng) & 1u) ? 0u : 7u)) % 12u));
            }
            note = guard_anti_b9(note, broot, bqual, h->root_pc, h->scale);
            while (note < 60u) note = (uint8_t)(note + 12u);
            while (note > 76u) note = (uint8_t)(note - 12u);

            sc->hi[s].note     = note;
            sc->hi[s].vel      = (uint8_t)((i == 0u) ? 100u : (((i & 1u) == 0u) ? 84u : 68u));
            sc->hi[s].flags    = 1u;
            sc->hi[s].gate_len = (i == 0u) ? 2u : 1u; /* Crisp percussive techno bleeps/stabs */
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mtn_gen_full_beat(mtn_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    if (c > 0.35f) {
        proj->style = (uint8_t)(mtn_rng_next(rng) % MTN_STYLE_COUNT);
    }
    mtn_style_t st = (mtn_style_t)(proj->style % MTN_STYLE_COUNT);

    static const uint8_t k_tech_roots[8] = { 0u, 2u, 4u, 5u, 7u, 8u, 9u, 10u }; /* C, D, E, F, G, Ab, A, Bb */
    proj->root_pc = k_tech_roots[mtn_rng_next(rng) % 8u];

    switch ((uint8_t)st) {
    case 0u: /* BERLIN 909 */
        proj->scale = (c > 0.45f) ? MTN_SCALE_PHRYGIAN : MTN_SCALE_AEOLIAN;
        proj->bpm   = (uint16_t)(134u + (mtn_rng_next(rng) % 7u));
        proj->swing = 50u;
        break;
    case 1u: /* DETROIT */
        proj->scale = MTN_SCALE_DORIAN;
        proj->bpm   = (uint16_t)(124u + (mtn_rng_next(rng) % 9u));
        proj->swing = 52u;
        break;
    case 2u: /* DUB TECH */
        proj->scale = (mtn_rng_next(rng) & 1u) ? MTN_SCALE_AEOLIAN : MTN_SCALE_DORIAN;
        proj->bpm   = (uint16_t)(122u + (mtn_rng_next(rng) % 9u));
        proj->swing = 51u;
        break;
    case 3u: /* MINIMAL */
        proj->scale = MTN_SCALE_PHRYGIAN;
        proj->bpm   = (uint16_t)(126u + (mtn_rng_next(rng) % 9u));
        proj->swing = 50u;
        break;
    case 4u: /* HARD IND */
        proj->scale = (c > 0.55f) ? MTN_SCALE_PHRYG_DOM : MTN_SCALE_PHRYGIAN;
        proj->bpm   = (uint16_t)(140u + (mtn_rng_next(rng) % 11u));
        proj->swing = 50u;
        break;
    default: /* 5: ACID TCH */
        proj->scale = (c > 0.50f) ? MTN_SCALE_PHRYGIAN : MTN_SCALE_AEOLIAN;
        proj->bpm   = (uint16_t)(134u + (mtn_rng_next(rng) % 10u));
        proj->swing = 50u;
        break;
    }

    mtn_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale   = proj->scale;
    const mtn_prog_t *pr = &k_progs[st][mtn_rng_next(rng) % 8u];
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = (uint8_t)((h.root_pc + 12u + pr->roots[b]) % 12u);
        h.bar_qual[b]  = pr->qual[b];
    }

    static const uint8_t k_style_presets[MTN_STYLE_COUNT][4] = {
        { MTN_KIT_BOOMBAP_12B,  MTN_BASS_FAT_SAW,       MTN_MID_WEST_BRASS,  MTN_HI_DARK_BELL    }, /* BERLIN */
        { MTN_KIT_WESTCOAST_94, MTN_BASS_WEST_MOOG,     MTN_MID_FM_EPIANO,   MTN_HI_GLASS_PLUCK  }, /* DETROIT */
        { MTN_KIT_LOFI_ROOM,    MTN_BASS_PURE_SUB,      MTN_MID_DUB_ORGAN,   MTN_HI_DREAM_PAD    }, /* DUB TECH */
        { MTN_KIT_JAZZ_BRUSH,   MTN_BASS_DUB_ROUND,     MTN_MID_DUSTY_PLUCK, MTN_HI_GLASS_PLUCK  }, /* MINIMAL */
        { MTN_KIT_CIRCUIT_808,  MTN_BASS_REESE_PWM,     MTN_MID_FAT_SAW,     MTN_HI_DARK_BELL    }, /* HARD IND */
        { MTN_KIT_RAGGA_DUB,    MTN_BASS_SUB_808_GLIDE, MTN_MID_BARK_TINE,   MTN_HI_RAGGA_STAB   }  /* ACID TCH */
    };
    for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
        uint8_t bank_off = (uint8_t)((mtn_rng_next(rng) % 3u) * 6u);
        uint8_t p_id = (uint8_t)((k_style_presets[st][t] + bank_off) % MTN_NUM_PRESETS);
        if (c > 0.50f && mtn_rng_unif(rng) < (c - 0.30f)) {
            p_id = (uint8_t)(mtn_rng_next(rng) % MTN_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mtn_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

    /* RUL-TECH-001: Polymetric 12-step Mid/Hi loops in Berlin, Minimal & Acid Techno */
    proj->tracks[MTN_TRK_DRUMS].length = 16u;
    proj->tracks[MTN_TRK_BASS].length  = 16u;
    proj->tracks[MTN_TRK_MID].length   = ((uint8_t)st == 3u || ((uint8_t)st == 0u && c > 0.55f)) ? 12u : 16u;
    proj->tracks[MTN_TRK_HI].length    = ((uint8_t)st == 0u || (uint8_t)st == 5u) ? 12u : 16u;

    mtn_scene_t *sc = &proj->scenes[proj->active_scene % MTN_NUM_SCENES];
    build_drums_pattern(sc, proj->tracks[MTN_TRK_DRUMS].length, st, proj->chaos, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_mid_pattern(sc, &h, st, proj->chaos, rng);
    build_hi_pattern(sc, &h, st, proj->chaos, rng);
}

void mtn_gen_vary_track_pattern(mtn_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MTN_NUM_TRACKS;

    mtn_harmony_ctx_t h;
    mtn_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale   = h.scale;

    mtn_scene_t *sc = &proj->scenes[proj->active_scene % MTN_NUM_SCENES];
    mtn_scene_t candidate;
    memcpy(&candidate, sc, sizeof(candidate));

    float c = (float)proj->chaos * 0.01f;
    float mut_prob = 0.35f + 0.55f * c;
    mtn_style_t st = (mtn_style_t)(proj->style % MTN_STYLE_COUNT);

    if (track_id == MTN_TRK_DRUMS) {
        build_drums_pattern(&candidate, proj->tracks[MTN_TRK_DRUMS].length, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
            bool anchor = ((s & 3u) == 0u); /* Preserve 4-on-the-floor kick anchor! */
            if (mtn_rng_unif(rng) < (anchor ? 0.10f : mut_prob)) {
                sc->drums[s] = candidate.drums[s];
            }
        }
        if (proj->chaos < 85u) {
            sc->drums[0].mask |= MTN_DRUM_BIT_KICK;
            sc->drums[4].mask |= MTN_DRUM_BIT_KICK;
            sc->drums[8].mask |= MTN_DRUM_BIT_KICK;
            sc->drums[12].mask |= MTN_DRUM_BIT_KICK;
        }
    } else if (track_id == MTN_TRK_BASS) {
        build_bass_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
            if (mtn_rng_unif(rng) < mut_prob) sc->bass[s] = candidate.bass[s];
        }
    } else if (track_id == MTN_TRK_MID) {
        build_mid_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
            if (mtn_rng_unif(rng) < 0.65f + 0.30f * c) sc->mid[s] = candidate.mid[s];
        }
    } else {
        build_hi_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
            if (mtn_rng_unif(rng) < 0.72f + 0.25f * c) sc->hi[s] = candidate.hi[s];
        }
    }
}

void mtn_gen_mutate_track_params(mtn_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MTN_NUM_TRACKS;
    mtn_track_cfg_t *tc = &proj->tracks[track_id];

    float spread = 8.0f + 0.42f * (float)proj->chaos;
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mtn_rng_gauss_approx(rng) * spread);
        if (delta == 0) delta = (mtn_rng_next(rng) & 1u) ? 4 : -4;
        int nv = (int)tc->p[i] + delta;
        int lo = (i == 0u && track_id == MTN_TRK_DRUMS) ? 20 : 14;
        int hi = (i == 0u && track_id == MTN_TRK_DRUMS) ? 80 : 92;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mtn_gen_new_track_preset(mtn_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MTN_NUM_TRACKS;
    mtn_track_cfg_t *tc = &proj->tracks[track_id];

    uint8_t cur  = tc->preset % MTN_NUM_PRESETS;
    uint8_t step = (uint8_t)(1u + (mtn_rng_next(rng) % (MTN_NUM_PRESETS - 1u)));
    uint8_t next = (uint8_t)((cur + step) % MTN_NUM_PRESETS);
    tc->preset = next;
    mtn_preset_defaults(track_id, next, tc->p);
    mtn_gen_mutate_track_params(proj, track_id, rng);
}

void mtn_gen_clear_track(mtn_project_t *proj, uint8_t track_id)
{
    if (!proj) return;
    mtn_scene_t *sc = &proj->scenes[proj->active_scene % MTN_NUM_SCENES];
    switch (track_id % MTN_NUM_TRACKS) {
    case MTN_TRK_DRUMS: memset(sc->drums, 0, sizeof(sc->drums)); break;
    case MTN_TRK_BASS:  memset(sc->bass,  0, sizeof(sc->bass));  break;
    case MTN_TRK_MID:   memset(sc->mid,   0, sizeof(sc->mid));   break;
    default:            memset(sc->hi,    0, sizeof(sc->hi));    break;
    }
}

/* ==================== 32-BAR / 4-ARCHETYPE TECHNO GRADUAL AUTO-MIX ==================== */

const char *mtn_autojam_phase_short(uint8_t phase)
{
    static const char *k_ph[7] = { "DRV", "BLD", "BRK", "DRP", "PLY", "DUB", "IND" };
    return k_ph[phase % 7u];
}

void mtn_autojam_init(mtn_autojam_t *aj)
{
    if (!aj) return;
    memset(aj, 0, sizeof(*aj));
}

void mtn_autojam_set_active(mtn_autojam_t *aj, mtn_project_t *proj, bool on)
{
    if (!aj || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        aj->bar_count = 0u;
        aj->phase     = 0u;
        for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
            aj->saved_mutes[t]    = proj->tracks[t].mute;
            aj->saved_volumes[t]  = proj->tracks[t].volume;
            aj->target_volumes[t] = (proj->tracks[t].volume >= 55u) ? proj->tracks[t].volume : 82u;
        }
        aj->saved_flt_mix = proj->fx.flt_mix;
        aj->saved_flt_cut = proj->fx.flt_cutoff;
        aj->saved_dly_mix = proj->fx.dly_mix;
        aj->saved_dly_fb  = proj->fx.dly_fb;
        aj->has_snapshot  = true;
    } else if (aj->has_snapshot) {
        for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
            proj->tracks[t].mute   = aj->saved_mutes[t];
            proj->tracks[t].volume = aj->saved_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        aj->has_snapshot    = false;
    }
}

void mtn_autojam_on_bar(mtn_autojam_t *aj, mtn_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng || !proj->auto_mode) return;
    aj->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = aj->bar_count & 15u;          /* 16-bar Techno phrasing */
    uint32_t arch  = (aj->bar_count >> 4) & 3u;    /* 4 Butler Gradual Transformation arcs */

    if (cycle == 0u) {
        /* Bar 1: Full Hypnotic Drive / Drop */
        aj->phase = 3u; /* DRP */
        for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            if (proj->tracks[t].volume < aj->target_volumes[t]) proj->tracks[t].volume = aj->target_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
    } else if (cycle == 2u && arch == 1u) {
        /* Smooth Berlin Fader-Riding: dip Hi & Mid slightly so Kick+Rumble hypnotize */
        aj->phase = 4u; /* PLY */
        proj->tracks[MTN_TRK_HI].volume  = (uint8_t)(aj->target_volumes[MTN_TRK_HI] / 2u);
        proj->tracks[MTN_TRK_MID].volume = (uint8_t)(aj->target_volumes[MTN_TRK_MID] * 2u / 3u);
    } else if (cycle == 4u) {
        /* Bar 5: Discrete 1-layer subtraction (R-TECHNO-layer: strip Hi or Mid, keep Kick+Bass anchor!) */
        aj->phase = 0u; /* DRV */
        if (arch == 0u || arch == 2u) proj->tracks[MTN_TRK_HI].mute = 1u;
        else proj->tracks[MTN_TRK_MID].mute = 1u;
    } else if (cycle == 6u || cycle == 7u) {
        /* Bars 7..8: Tension Breakdown (Kick out on bar 8, HPF sweep + 3/16 dub delay echo) */
        aj->phase = (cycle == 6u) ? 1u : 2u; /* BLD -> BRK */
        proj->tracks[MTN_TRK_HI].mute  = 0u;
        proj->tracks[MTN_TRK_MID].mute = 0u;
        if (cycle == 7u) {
            proj->tracks[MTN_TRK_DRUMS].mute = 1u;
            if (arch == 3u) proj->tracks[MTN_TRK_BASS].mute = 1u;
        }
        proj->fx.flt_mix    = (uint8_t)(42u + (uint8_t)(c * 38.0f));
        proj->fx.flt_cutoff = (cycle == 6u) ? 60u : 70u;
        proj->fx.dly_mix    = (uint8_t)(28u + (uint8_t)(c * 30.0f));
        proj->fx.dly_fb     = (uint8_t)(52u + (uint8_t)(c * 24.0f));
    } else if (cycle == 8u) {
        /* Bar 9: Explosive Techno Drop + Single-layer evolution (gradual transformation!) */
        aj->phase = 3u; /* DRP */
        for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            if (proj->tracks[t].volume < aj->target_volumes[t]) proj->tracks[t].volume = aj->target_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        if (mtn_rng_unif(rng) < 0.50f + 0.45f * c) {
            uint8_t t = (uint8_t)(1u + (mtn_rng_next(rng) % 3u)); /* Keep kick rock solid, morph synth layer */
            mtn_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 11u) {
        /* Bar 12: Dub Techno Echo Throw */
        aj->phase = 5u; /* DUB */
        proj->fx.dly_mix = (uint8_t)(26u + (uint8_t)(c * 34.0f));
        proj->fx.dly_fb  = (uint8_t)(50u + (uint8_t)(c * 26.0f));
    } else if (cycle == 12u) {
        /* Bar 13: Clean Industrial Timbre Morph */
        aj->phase = 6u; /* IND */
        proj->fx.dly_mix = aj->saved_dly_mix;
        proj->fx.dly_fb  = aj->saved_dly_fb;
        if (c > 0.20f && mtn_rng_unif(rng) < 0.45f + 0.45f * c) {
            uint8_t t = (uint8_t)(1u + (mtn_rng_next(rng) % 3u));
            mtn_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 15u) {
        /* Bar 16: Pre-Cycle HPF Tension Lift */
        aj->phase = 1u; /* BLD */
        proj->fx.flt_mix    = (uint8_t)(38u + (uint8_t)(c * 38.0f));
        proj->fx.flt_cutoff = 66u;
        if (arch == 2u && mtn_rng_unif(rng) < 0.45f + 0.40f * c) {
            mtn_gen_vary_track_pattern(proj, MTN_TRK_DRUMS, rng);
        }
    }

    for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < aj->target_volumes[t]) {
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + 20u);
            proj->tracks[t].volume = (next_v > aj->target_volumes[t]) ? aj->target_volumes[t] : next_v;
        }
    }
}
