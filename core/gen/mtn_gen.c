/* MOONTECHNO Harmony Analyzer, CAOS Generative/Variation Engine & Autonomous Auto-Jam
 * Implements: live tonality/harmony detection, Kick-Bass interlock, LIL & anti-b9 guards,
 * Euclidean overlays, MPC/Dilla style recipes, and bounded normal timbre mutations. */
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
    "WEST 94", "BOOMBAP", "JAZZHOP", "LO-FI", "TRAP/DRL", "RAGGA"
};

/* Scale pitch-class bitmasks (bit 0 = root .. bit 11 = maj7) */
static const uint16_t k_scale_masks[MTN_SCALE_COUNT] = {
    0x0AD5u, /* AEOLIAN:   0, 2, 3, 5, 7, 8, 10 */
    0x0AD5u ^ (1u << 8) ^ (1u << 9), /* DORIAN: 0, 2, 3, 5, 7, 9, 10 */
    0x05ADu, /* PHRYGIAN:  0, 1, 3, 5, 7, 8, 10 */
    0x0AB5u, /* MAJOR:     0, 2, 4, 5, 7, 9, 11 */
    0x05B3u, /* PHRYG_DOM: 0, 1, 4, 5, 7, 8, 10 (Hijaz) */
    0x018Du, /* HIRAJOSHI: 0, 2, 3, 7, 8 */
    0x04A5u  /* YO_QUARTAL:0, 2, 5, 7, 10 */
};

/* Scale degree tables (up to 7 intervals per scale) */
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

/* Curated Hip-Hop chord progressions (relative semitone offsets + quality 0=min,1=maj,2=dom,3=sus2) */
typedef struct {
    int8_t  roots[4];
    uint8_t qual[4];
} mtn_prog_t;

static const mtn_prog_t k_progs[MTN_STYLE_COUNT][6] = {
    /* WESTCOAST 94 */
    { { { 0, 5, 0, 5 }, { 0, 2, 0, 2 } },   { { 0, 10, 8, 7 }, { 0, 1, 1, 2 } },
      { { 0, 3, 5, 7 }, { 0, 1, 2, 2 } },   { { 0, 0, 10, 5 }, { 0, 0, 1, 2 } },
      { { 0, 5, 8, 7 }, { 0, 2, 1, 2 } },   { { 0, 10, 5, 7 }, { 0, 1, 2, 2 } } },
    /* BOOMBAP */
    { { { 0, 0, 5, 5 }, { 0, 0, 0, 0 } },   { { 0, 8, 5, 7 },  { 0, 1, 0, 2 } },
      { { 0, 10, 8, 7 },{ 0, 1, 1, 2 } },   { { 0, 5, 3, 7 },  { 0, 0, 1, 2 } },
      { { 0, 8, 10, 7 },{ 0, 1, 1, 2 } },   { { 0, 3, 8, 5 },  { 0, 1, 1, 0 } } },
    /* JAZZHOP */
    { { { 2, 7, 0, 9 }, { 0, 2, 1, 0 } },   { { 0, 5, 10, 0 }, { 0, 0, 2, 0 } },
      { { 4, 9, 2, 7 }, { 0, 0, 0, 2 } },   { { 0, 9, 2, 7 },  { 1, 0, 0, 2 } },
      { { 5, 4, 2, 0 }, { 1, 0, 0, 1 } },   { { 2, 1, 0, 9 },  { 0, 2, 1, 0 } } },
    /* LOFI */
    { { { 0, 4, 9, 5 }, { 1, 0, 0, 1 } },   { { 0, 10, 8, 10 },{ 0, 1, 1, 1 } },
      { { 0, 5, 2, 7 }, { 1, 1, 0, 2 } },   { { 9, 5, 0, 7 },  { 0, 1, 1, 3 } },
      { { 2, 7, 4, 9 }, { 0, 2, 0, 0 } },   { { 0, 2, 5, 0 },  { 1, 3, 1, 1 } } },
    /* TRAP / DRILL */
    { { { 0, 8, 10, 0 },{ 0, 1, 1, 0 } },   { { 0, 0, 8, 7 },  { 0, 3, 1, 2 } },
      { { 0, 1, 8, 7 }, { 0, 1, 1, 2 } },   { { 0, 5, 8, 7 },  { 0, 0, 1, 2 } },
      { { 0, 0, 1, 0 }, { 0, 3, 1, 0 } },   { { 0, 8, 5, 1 },  { 0, 1, 0, 1 } } },
    /* RAGGA / DUB */
    { { { 0, 10, 5, 0 },{ 0, 1, 0, 0 } },   { { 0, 8, 10, 0 }, { 0, 1, 1, 0 } },
      { { 0, 10, 0, 10},{ 0, 1, 0, 1 } },   { { 0, 5, 10, 5 }, { 0, 0, 1, 0 } },
      { { 0, 8, 5, 7 }, { 0, 1, 0, 2 } },   { { 0, 2, 10, 0 }, { 0, 3, 1, 0 } } }
};

const char *mtn_note_name_pc(uint8_t pc) { return k_note_pc[pc % 12u]; }
const char *mtn_scale_short(uint8_t scale) { return k_scale_short[scale % MTN_SCALE_COUNT]; }
const char *mtn_style_name(uint8_t style) { return k_style_names[style % MTN_STYLE_COUNT]; }

bool mtn_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MTN_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mtn_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mtn_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    /* Search +-1, +-2 semitones for closest in-scale note */
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mtn_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mtn_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
    }
    return midi_note;
}

/* Check anti-b9 rule: avoid 13-semitone (or 1-semitone mod 12) harsh clash against Mid chord tones */
static uint8_t guard_anti_b9(uint8_t hi_note, uint8_t mid_root_pc, uint8_t mid_qual, uint8_t key_root, uint8_t scale)
{
    if (hi_note == 0u) return 0u;
    uint8_t chord_pcs[3];
    chord_pcs[0] = mid_root_pc % 12u;
    chord_pcs[1] = (uint8_t)((mid_root_pc + (mid_qual == 1u || mid_qual == 2u ? 4u : (mid_qual == 3u ? 2u : 3u))) % 12u);
    chord_pcs[2] = (uint8_t)((mid_root_pc + 7u) % 12u);

    uint8_t hpc = (uint8_t)(hi_note % 12u);
    for (int i = 0; i < 3; ++i) {
        uint8_t diff = (uint8_t)((hpc + 12u - chord_pcs[i]) % 12u);
        if (diff == 1u) { /* Minor 9th / minor 2nd clash! Nudge up or down to nearest legal scale tone */
            uint8_t alt = mtn_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mtn_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
        }
    }
    return hi_note;
}

/* Euclidean Bjorklund helper: returns true if step i has a hit in E(k, n) with rotation rot */
static bool euclid_hit(uint8_t step, uint8_t k, uint8_t n, uint8_t rot)
{
    if (n == 0u || k == 0u) return false;
    if (k >= n) return true;
    uint8_t s = (uint8_t)((step + rot) % n);
    uint32_t a = ((uint32_t)s * (uint32_t)k) / (uint32_t)n;
    uint32_t b = ((uint32_t)(s + 1u) * (uint32_t)k) / (uint32_t)n;
    return b > a;
}

/* ==================== LIVE HARMONY & TONALITY ANALYZER ==================== */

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
    uint8_t blen = proj->tracks[MTN_TRK_BASS].length;
    uint8_t mlen = proj->tracks[MTN_TRK_MID].length;
    uint8_t hlen = proj->tracks[MTN_TRK_HI].length;
    if (blen == 0u) blen = 16u;
    if (mlen == 0u) mlen = 16u;
    if (hlen == 0u) hlen = 16u;

    /* Scan up to 64 steps across Bass (heaviest tonal anchor), Mid, and Hi */
    for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mtn_mel_step_t *bs = &sc->bass[s % blen];
        if ((bs->flags & 1u) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 4u;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
        const mtn_mel_step_t *ms = &sc->mid[s % mlen];
        if ((ms->flags & 1u) && ms->note > 0u) {
            uint8_t pc = (uint8_t)(ms->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
        const mtn_mel_step_t *hs = &sc->hi[s % hlen];
        if ((hs->flags & 1u) && hs->note > 0u) {
            uint8_t pc = (uint8_t)(hs->note % 12u);
            uint32_t w = beat_w;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
    }

    /* Empty beat -> inherit project key/scale cleanly */
    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale = proj->scale % MTN_SCALE_COUNT;
        const mtn_prog_t *pr = &k_progs[proj->style % MTN_STYLE_COUNT][0];
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = (uint8_t)((out_ctx->root_pc + 12u + pr->roots[b]) % 12u);
            out_ctx->bar_qual[b] = pr->qual[b];
        }
        out_ctx->confidence = 0u;
        return;
    }

    /* Correlate pitch-class histogram against all 12 roots x 7 scales */
    int32_t best_score = -1000000;
    uint8_t best_root = proj->root_pc % 12u;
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
            /* Small tie-breaker bias toward current project key/scale and 7-note Western modes */
            if (sc_id < 4u) score += (int32_t)(total_w / 6u);
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MTN_SCALE_COUNT)) {
                score += (int32_t)(total_w / 4u);
            }
            if (score > best_score) {
                best_score = score;
                best_root = r;
                best_scale = sc_id;
            }
        }
    }

    out_ctx->root_pc = best_root;
    out_ctx->scale = best_scale;
    out_ctx->confidence = (uint8_t)mtn_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    /* Per-bar chord root & quality inference */
    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) {
                max_w = bar_hist[b][pc];
                broot = pc;
            }
        }
        if (max_w == 0u) {
            broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        }
        out_ctx->bar_roots[b] = broot;
        /* Determine quality from scale membership of major vs minor 3rd above bar root */
        bool has_m3 = mtn_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 3u) % 12u));
        bool has_M3 = mtn_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        bool has_b7 = mtn_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 10u) % 12u));
        if (has_M3 && has_b7) out_ctx->bar_qual[b] = 2u;      /* Dom7 */
        else if (has_M3)      out_ctx->bar_qual[b] = 1u;      /* Major */
        else if (has_m3)      out_ctx->bar_qual[b] = 0u;      /* Minor */
        else                  out_ctx->bar_qual[b] = 3u;      /* Sus2 */
    }
}

/* ==================== PATTERN GENERATORS PER TRACK ==================== */

static void build_drums_pattern(mtn_scene_t *sc, uint8_t len, mtn_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t euclid_k = (uint8_t)(3u + (mtn_rng_next(rng) % 5u));
    uint8_t euclid_rot = (uint8_t)(mtn_rng_next(rng) % 8u);

    for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
        uint8_t p = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask = 0u;
        uint8_t acc = 0u;
        uint8_t vel = 96u;
        int8_t micro = 0;

        /* Canonical Hip-Hop recipes per style */
        switch (style) {
        case MTN_STYLE_WESTCOAST:
            /* 94 West Coast: punchy kick 1, 7/8, 11; layered snare+clap on 5 & 13 */
            if (p == 0u || p == 10u) { mask |= MTN_DRUM_BIT_KICK; acc |= MTN_DRUM_BIT_KICK; }
            if (p == 7u && (bar & 1u)) mask |= MTN_DRUM_BIT_KICK;
            if (p == 4u || p == 12u) { mask |= (MTN_DRUM_BIT_SNARE | MTN_DRUM_BIT_CLAP); acc |= MTN_DRUM_BIT_SNARE; }
            if ((p & 1u) == 0u) mask |= MTN_DRUM_BIT_CH;
            if (p == 14u) mask |= MTN_DRUM_BIT_OH;
            if (p == 2u || p == 6u || p == 14u) { if (mtn_rng_unif(rng) < 0.35f + 0.35f * c) mask |= MTN_DRUM_BIT_RIM; }
            break;

        case MTN_STYLE_BOOMBAP:
            /* Golden Era Boom-Bap: syncopated kick + heavy 2/4 snare + ghost notes */
            if (p == 0u || p == 10u || (p == 7u && mtn_rng_unif(rng) < 0.65f)) { mask |= MTN_DRUM_BIT_KICK; if (p == 0u) acc |= MTN_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MTN_DRUM_BIT_SNARE; acc |= MTN_DRUM_BIT_SNARE; }
            if ((p == 9u || p == 15u) && mtn_rng_unif(rng) < 0.30f + 0.45f * c) { mask |= MTN_DRUM_BIT_SNARE; vel = 48u; }
            if ((p & 1u) == 0u) mask |= MTN_DRUM_BIT_CH;
            if (p == 14u && (bar == 1u || bar == 3u)) mask |= MTN_DRUM_BIT_OH;
            break;

        case MTN_STYLE_JAZZHOP:
            if (p == 0u || p == 8u || (p == 11u && mtn_rng_unif(rng) < 0.6f)) mask |= MTN_DRUM_BIT_KICK;
            if (p == 4u || p == 12u) { mask |= MTN_DRUM_BIT_SNARE; acc |= MTN_DRUM_BIT_SNARE; }
            if (p == 0u || p == 4u || p == 6u || p == 8u || p == 12u || p == 14u) mask |= MTN_DRUM_BIT_CH;
            if (p == 14u) mask |= MTN_DRUM_BIT_OH;
            if (p == 7u || p == 15u) { if (mtn_rng_unif(rng) < 0.40f + 0.35f * c) mask |= MTN_DRUM_BIT_RIM; }
            break;

        case MTN_STYLE_LOFI:
            if (p == 0u || p == 7u || p == 10u) mask |= MTN_DRUM_BIT_KICK;
            if (p == 4u || p == 12u) { mask |= MTN_DRUM_BIT_SNARE; micro = 4; }
            if ((p & 1u) == 0u && mtn_rng_unif(rng) < 0.85f) mask |= MTN_DRUM_BIT_CH;
            if (p == 15u && bar == 3u) mask |= MTN_DRUM_BIT_RIM;
            break;

        case MTN_STYLE_TRAP:
            /* Half-time: Snare+Clap on beat 3 (step 8); rapid hats & skip kicks */
            if (p == 0u || p == 6u || (p == 10u && mtn_rng_unif(rng) < 0.75f)) { mask |= MTN_DRUM_BIT_KICK; acc |= MTN_DRUM_BIT_KICK; }
            if (p == 8u) { mask |= (MTN_DRUM_BIT_SNARE | MTN_DRUM_BIT_CLAP); acc |= MTN_DRUM_BIT_SNARE; }
            if (p == 14u && c > 0.35f && mtn_rng_unif(rng) < c) mask |= MTN_DRUM_BIT_RIM;
            mask |= MTN_DRUM_BIT_CH; /* continuous 16th hats */
            if (p == 12u && mtn_rng_unif(rng) < 0.55f) { mask &= (uint8_t)~MTN_DRUM_BIT_CH; mask |= MTN_DRUM_BIT_OH; }
            break;

        default: /* MTN_STYLE_RAGGADUB (Tresillo 3+3+2 Dembow) */
            if (p == 0u || p == 4u || p == 8u || p == 12u) { mask |= MTN_DRUM_BIT_KICK; acc |= MTN_DRUM_BIT_KICK; }
            if (p == 3u || p == 6u || p == 11u || p == 14u) { mask |= MTN_DRUM_BIT_RIM; acc |= MTN_DRUM_BIT_RIM; }
            if (p == 4u || p == 12u) mask |= MTN_DRUM_BIT_CLAP;
            if ((p & 1u) == 0u) mask |= MTN_DRUM_BIT_CH;
            break;
        }

        /* CAOS-controlled musical surprises (syncopated pickups, Euclidean rim/perc, turnaround fills) */
        if (c > 0.12f) {
            if ((p == 3u || p == 13u || p == 14u) && mtn_rng_unif(rng) < c * 0.32f) {
                mask |= MTN_DRUM_BIT_KICK;
            }
            if (c > 0.45f && euclid_hit(p, euclid_k, 16u, euclid_rot) && mtn_rng_unif(rng) < (c - 0.30f) * 0.65f) {
                mask |= MTN_DRUM_BIT_RIM;
            }
            if (bar == 3u && p >= 13u && mtn_rng_unif(rng) < c * 0.55f) {
                mask |= (p == 15u ? MTN_DRUM_BIT_SNARE : MTN_DRUM_BIT_CLAP);
            }
            /* Subtle velocity humanization (never robotic) */
            int dv = (int)(mtn_rng_gauss_approx(rng) * (6.0f + 16.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 42 ? 42 : (nv > 125 ? 125 : nv));
        }

        sc->drums[s].mask = mask;
        sc->drums[s].vel = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro = micro;
    }
    /* 4-Bar Musical Drum Evolution: Bar-2 subtle ghost pickup + Bar-4 dynamic turnaround fill! */
    {
        uint8_t fill_type = (uint8_t)(mtn_rng_next(rng) % 4u);
        /* Bar 2 (steps 16..31) subtle answer ghost */
        if (sc->drums[30].mask == 0u && mtn_rng_unif(rng) < (0.55f + 0.30f * c)) {
            sc->drums[30].mask |= MTN_DRUM_BIT_RIM;
            sc->drums[30].vel = 66u;
        }
        /* Bar 4 (steps 60..63) dynamic turnaround fill with ascending velocity ramp! */
        if (fill_type == 0u) {
            sc->drums[61].mask |= MTN_DRUM_BIT_SNARE; sc->drums[61].vel = 72u;
            sc->drums[62].mask |= MTN_DRUM_BIT_SNARE; sc->drums[62].vel = 94u;
            sc->drums[63].mask |= (MTN_DRUM_BIT_SNARE | MTN_DRUM_BIT_CLAP); sc->drums[63].vel = 116u;
        } else if (fill_type == 1u) {
            sc->drums[60].mask |= MTN_DRUM_BIT_RIM; sc->drums[60].vel = 84u;
            sc->drums[62].mask |= MTN_DRUM_BIT_CLAP; sc->drums[62].vel = 104u;
            sc->drums[63].mask |= MTN_DRUM_BIT_OH; sc->drums[63].vel = 92u;
        } else if (fill_type == 2u) {
            sc->drums[62].mask |= MTN_DRUM_BIT_KICK; sc->drums[62].vel = 96u;
            sc->drums[63].mask |= MTN_DRUM_BIT_RIM; sc->drums[63].vel = 108u;
        } else {
            sc->drums[61].mask |= MTN_DRUM_BIT_CH; sc->drums[61].vel = 76u;
            sc->drums[62].mask |= MTN_DRUM_BIT_OH; sc->drums[62].vel = 98u;
            sc->drums[63].mask |= MTN_DRUM_BIT_SNARE; sc->drums[63].vel = 112u;
        }
    }
    (void)len;
}

static void build_bass_pattern(mtn_scene_t *sc, const mtn_harmony_ctx_t *h, mtn_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;
    /* Signature Rolling 16th-Note Techno Bass with exact 65 / 102 / 81 velocity accent contour! */
    static const uint8_t k_roll_vel[4] = { 0u, 65u, 102u, 81u };
    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[0] % 12u; /* Hypnotic pedal root anchor */
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 26u) base_midi = (uint8_t)(base_midi + 12u); /* D1=26..C2=36 */
        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t sub = p & 3u;
            if (sub == 0u) continue; /* Kick owns step 0,4,8,12! */
            if (style == MTN_STYLE_BOOMBAP && sub == 1u) continue; /* Minimal sparser roll */
            uint8_t s = (uint8_t)(bar * 16u + p);
            uint8_t note = base_midi;
            if (sub == 3u && (p >= 12u) && mtn_rng_unif(rng) < (0.30f + 0.45f * c)) {
                note = (uint8_t)(base_midi + ((mtn_rng_next(rng) & 1u) ? 7u : 12u));
            }
            sc->bass[s].note = note;
            sc->bass[s].vel = k_roll_vel[sub];
            sc->bass[s].flags = 1u;
            sc->bass[s].gate_len = 1u;
        }
    }
}

static void build_mid_pattern(mtn_scene_t *sc, const mtn_harmony_ctx_t *h, mtn_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;
    uint8_t broot = h->bar_roots[0] % 12u;
    uint8_t root_midi = (uint8_t)(50u + broot); /* D3 Detroit metal stab register */
    /* TE4 Hypnotic: true 3-step modulo-3 polymetric loop (3 vs 16 = 48-step full phase cycle!) */
    if (style == MTN_STYLE_LOFI || style == MTN_STYLE_TRAP) {
        sc->mid[0].note = root_midi;
        sc->mid[0].vel = 114u;
        sc->mid[0].flags = (uint8_t)(1u | (MTN_CHORD_MIN7_A << 4));
        sc->mid[0].gate_len = 1u;
        sc->mid[2].note = (uint8_t)(root_midi + 7u);
        sc->mid[2].vel = 74u;
        sc->mid[2].flags = (uint8_t)(1u | (MTN_CHORD_SINGLE << 4));
        sc->mid[2].gate_len = 1u;
        return;
    }
    /* Detroit / Peak / Minimal syncopated inharmonic FM stabs */
    uint8_t slen = k_scale_lens[h->scale % MTN_SCALE_COUNT];
    static const uint8_t k_stab_pos[5] = { 2u, 6u, 11u, 14u, 15u };
    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        for (uint8_t i = 0u; i < 5u; ++i) {
            if (i >= 3u && mtn_rng_unif(rng) > (0.38f + 0.45f * c)) continue;
            uint8_t p = k_stab_pos[i];
            uint8_t s = (uint8_t)(bar * 16u + p);
            uint8_t iv = (i == 2u) ? k_scale_deg[h->scale % MTN_SCALE_COUNT][(bar + 2u) % slen] : 0u;
            uint8_t note = (uint8_t)(root_midi + iv);
            sc->mid[s].note = note;
            sc->mid[s].vel = (uint8_t)(i == 0u ? 110u : 88u);
            sc->mid[s].flags = (uint8_t)(1u | (MTN_CHORD_MIN7_A << 4));
            sc->mid[s].gate_len = 1u;
        }
    }
}

static void build_hi_pattern(mtn_scene_t *sc, const mtn_harmony_ctx_t *h, mtn_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;
    (void)h;
    /* Filtered Noise Texture: N continuous drone, X short pneumatic jets, Bar-4 Sweep riser! */
    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        if (bar == 3u) {
            /* Bar-synced Sweep Riser (↑) on beat 3..4 of bar 4! */
            sc->hi[bar * 16u + 8u].note = 78u;
            sc->hi[bar * 16u + 8u].vel = 112u;
            sc->hi[bar * 16u + 8u].flags = 1u;
            sc->hi[bar * 16u + 8u].gate_len = 8u;
        } else {
            /* Short offbeat pneumatic X noise bursts */
            for (uint8_t p = 2u; p < 16u; p = (uint8_t)(p + 4u)) {
                if (style == MTN_STYLE_BOOMBAP && p == 6u) continue;
                if (mtn_rng_unif(rng) < (0.45f + 0.40f * c)) {
                    sc->hi[bar * 16u + p].note = 74u;
                    sc->hi[bar * 16u + p].vel = 82u;
                    sc->hi[bar * 16u + p].flags = 1u;
                    sc->hi[bar * 16u + p].gate_len = 1u;
                }
            }
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mtn_gen_full_beat(mtn_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    /* Choose coherent Hip-Hop style + key + scale */
    if (c > 0.35f) {
        proj->style = (uint8_t)(mtn_rng_next(rng) % MTN_STYLE_COUNT);
    }
    mtn_style_t st = (mtn_style_t)(proj->style % MTN_STYLE_COUNT);

    static const uint8_t k_hiphop_roots[8] = { 0u, 2u, 3u, 5u, 7u, 8u, 9u, 10u }; /* C, D, Eb, F, G, Ab, A, Bb */
    proj->root_pc = k_hiphop_roots[mtn_rng_next(rng) % 8u];

    switch (st) {
    case MTN_STYLE_WESTCOAST: proj->scale = (c > 0.65f && (mtn_rng_next(rng) & 1u)) ? MTN_SCALE_PHRYGIAN : MTN_SCALE_DORIAN; break;
    case MTN_STYLE_BOOMBAP:   proj->scale = (c > 0.70f) ? MTN_SCALE_HIRAJOSHI : MTN_SCALE_AEOLIAN; break;
    case MTN_STYLE_JAZZHOP:   proj->scale = (c > 0.65f) ? MTN_SCALE_YO_QUARTAL : MTN_SCALE_DORIAN; break;
    case MTN_STYLE_LOFI:      proj->scale = (mtn_rng_next(rng) & 1u) ? MTN_SCALE_MAJOR : MTN_SCALE_DORIAN; break;
    case MTN_STYLE_TRAP:      proj->scale = (c > 0.50f) ? MTN_SCALE_PHRYG_DOM : MTN_SCALE_PHRYGIAN; break;
    default:                  proj->scale = MTN_SCALE_AEOLIAN; break;
    }

    /* Set stylistically authentic tempo & swing only on full beat generation */
    switch (st) {
    case MTN_STYLE_WESTCOAST: proj->bpm = (uint16_t)(91u + (mtn_rng_next(rng) % 6u)); proj->swing = 54u; break;
    case MTN_STYLE_BOOMBAP:   proj->bpm = (uint16_t)(86u + (mtn_rng_next(rng) % 9u)); proj->swing = 59u; break;
    case MTN_STYLE_JAZZHOP:   proj->bpm = (uint16_t)(84u + (mtn_rng_next(rng) % 10u)); proj->swing = 61u; break;
    case MTN_STYLE_LOFI:      proj->bpm = (uint16_t)(76u + (mtn_rng_next(rng) % 10u)); proj->swing = 60u; break;
    case MTN_STYLE_TRAP:      proj->bpm = (uint16_t)(136u + (mtn_rng_next(rng) % 12u)); proj->swing = 50u; break;
    default:                  proj->bpm = (uint16_t)(92u + (mtn_rng_next(rng) % 9u)); proj->swing = 53u; break;
    }

    /* Build harmony context from style progression */
    mtn_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale = proj->scale;
    const mtn_prog_t *pr = &k_progs[st][mtn_rng_next(rng) % 6u];
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = (uint8_t)((h.root_pc + 12u + pr->roots[b]) % 12u);
        h.bar_qual[b] = pr->qual[b];
    }

    /* Match curated presets to style while respecting Chaos */
    static const uint8_t k_style_presets[MTN_STYLE_COUNT][4] = {
        { MTN_KIT_WESTCOAST_94, MTN_BASS_WEST_MOOG,    MTN_MID_BARK_TINE, MTN_HI_GFUNK_WHISTLE },
        { MTN_KIT_BOOMBAP_12B,  MTN_BASS_FAT_SAW,      MTN_MID_WEST_BRASS,MTN_HI_TAPE_FLUTE    },
        { MTN_KIT_JAZZ_BRUSH,   MTN_BASS_DUB_ROUND,    MTN_MID_FM_EPIANO, MTN_HI_TAPE_FLUTE    },
        { MTN_KIT_LOFI_ROOM,    MTN_BASS_PURE_SUB,     MTN_MID_DUSTY_PLUCK,MTN_HI_DREAM_PAD    },
        { MTN_KIT_CIRCUIT_808,  MTN_BASS_SUB_808_GLIDE,MTN_MID_FAT_SAW,   MTN_HI_DARK_BELL     },
        { MTN_KIT_RAGGA_DUB,    MTN_BASS_DUB_ROUND,    MTN_MID_DUB_ORGAN, MTN_HI_RAGGA_STAB    }
    };
    for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
        uint8_t bank_off = (uint8_t)((mtn_rng_next(rng) % 3u) * 6u);
        uint8_t p_id = (uint8_t)((k_style_presets[st][t] + bank_off) % MTN_NUM_PRESETS);
        if (c > 0.45f && mtn_rng_unif(rng) < (c - 0.25f)) {
            p_id = (uint8_t)(mtn_rng_next(rng) % MTN_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mtn_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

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

    /* Step 1: ALWAYS analyze the live harmony & key of what is currently playing! */
    mtn_harmony_ctx_t h;
    mtn_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale = h.scale;

    mtn_scene_t *sc = &proj->scenes[proj->active_scene % MTN_NUM_SCENES];
    mtn_scene_t candidate;
    memcpy(&candidate, sc, sizeof(candidate));

    float c = (float)proj->chaos * 0.01f;
    /* Blend probability: low CAOS keeps ~75% of existing loop; high CAOS reimagines ~85% */
    float mut_prob = 0.22f + 0.68f * c;
    mtn_style_t st = (mtn_style_t)(proj->style % MTN_STYLE_COUNT);

    if (track_id == MTN_TRK_DRUMS) {
        build_drums_pattern(&candidate, proj->tracks[MTN_TRK_DRUMS].length, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
            bool anchor = ((s & 15u) == 0u || (s & 15u) == 4u || (s & 15u) == 12u);
            if (mtn_rng_unif(rng) < (anchor ? mut_prob * 0.35f : mut_prob)) {
                sc->drums[s] = candidate.drums[s];
            }
        }
        /* Guarantee kick on step 0 unless extreme chaos */
        if (proj->chaos < 85u) sc->drums[0].mask |= MTN_DRUM_BIT_KICK;
    } else if (track_id == MTN_TRK_BASS) {
        build_bass_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
            bool existing = (sc->bass[s].flags & 1u) != 0u;
            if (!existing || mtn_rng_unif(rng) < mut_prob) {
                sc->bass[s] = candidate.bass[s];
            } else if (mtn_rng_unif(rng) < 0.35f + 0.35f * c) {
                /* Harmonic variation of existing note: octave/5th/scale neighbor */
                int8_t shift = (mtn_rng_next(rng) & 1u) ? 7 : ((mtn_rng_next(rng) & 1u) ? 12 : -5);
                int n = (int)sc->bass[s].note + shift;
                while (n < 28) n += 12;
                while (n > 46) n -= 12;
                sc->bass[s].note = mtn_quantize_to_scale((uint8_t)n, h.root_pc, h.scale);
            }
        }
    } else if (track_id == MTN_TRK_MID) {
        build_mid_pattern(&candidate, &h, st, proj->chaos, rng);
        float mid_mut = 0.65f + 0.30f * c;
        for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
            if (mtn_rng_unif(rng) < mid_mut) {
                sc->mid[s] = candidate.mid[s];
            }
        }
    } else { /* MTN_TRK_HI */
        build_hi_pattern(&candidate, &h, st, proj->chaos, rng);
        float hi_mut = 0.72f + 0.25f * c;
        for (uint8_t s = 0u; s < MTN_MAX_STEPS; ++s) {
            if (mtn_rng_unif(rng) < hi_mut) {
                sc->hi[s] = candidate.hi[s];
            } else if ((sc->hi[s].flags & 1u) && sc->hi[s].note > 0u) {
                uint8_t bar = (uint8_t)((s / 16u) & 3u);
                sc->hi[s].note = guard_anti_b9(mtn_quantize_to_scale(sc->hi[s].note, h.root_pc, h.scale),
                                               h.bar_roots[bar], h.bar_qual[bar], h.root_pc, h.scale);
            }
        }
    }
    /* Note: proj->tracks[track_id].preset and .p[0..3] are strictly UNTOUCHED! */
}

void mtn_gen_mutate_track_params(mtn_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MTN_NUM_TRACKS;
    mtn_track_cfg_t *tc = &proj->tracks[track_id];

    /* Safe truncated-normal mutation around current timbre values scaled by CAOS */
    float spread = 8.0f + 0.42f * (float)proj->chaos; /* 8..50 units */
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mtn_rng_gauss_approx(rng) * spread);
        /* Avoid zero no-op mutation on tap */
        if (delta == 0) delta = (mtn_rng_next(rng) & 1u) ? 4 : -4;
        int nv = (int)tc->p[i] + delta;
        /* Guard musical safe bounds (never mute cutoff to 0 or blow out tune) */
        int lo = (i == 0u && track_id == MTN_TRK_DRUMS) ? 20 : 12;
        int hi = (i == 0u && track_id == MTN_TRK_DRUMS) ? 80 : 94;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mtn_gen_new_track_preset(mtn_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MTN_NUM_TRACKS;
    mtn_track_cfg_t *tc = &proj->tracks[track_id];

    /* Pick a DIFFERENT preset from current one */
    uint8_t cur = tc->preset % MTN_NUM_PRESETS;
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

/* ==================== AUTONOMOUS HIP-HOP DJ AUTO-MIX ARRANGER (6 GLO TAP) ==================== */

const char *mtn_autojam_phase_short(uint8_t phase)
{
    static const char *k_ph[7] = { "GRV", "BLD", "DRP", "HOK", "SWP", "DUB", "VAR" };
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
        /* Preserve user's existing composition, mutes & FX as exact starting point! */
        aj->bar_count = 0u;
        aj->phase = 0u;
        for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
            aj->saved_mutes[t] = proj->tracks[t].mute;
            aj->saved_volumes[t] = proj->tracks[t].volume;
            aj->target_volumes[t] = (proj->tracks[t].volume >= 55u) ? proj->tracks[t].volume : 80u;
        }
        aj->saved_flt_mix = proj->fx.flt_mix;
        aj->saved_flt_cut = proj->fx.flt_cutoff;
        aj->saved_dly_mix = proj->fx.dly_mix;
        aj->saved_dly_fb  = proj->fx.dly_fb;
        aj->has_snapshot = true;
    } else if (aj->has_snapshot) {
        for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = aj->saved_mutes[t];
            proj->tracks[t].volume = aj->saved_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        aj->has_snapshot = false;
    }
}

void mtn_autojam_on_bar(mtn_autojam_t *aj, mtn_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng || !proj->auto_mode) return;
    aj->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = aj->bar_count & 15u; /* 16-bar Hip-Hop DJ phrasing cycle */

    /* Restore clean FX & mutes on phrase downbeats */
    if (cycle == 0u || cycle == 8u) {
        aj->phase = (cycle == 0u) ? 0u : 3u; /* GRV / HOK */
        for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            proj->tracks[t].volume = aj->target_volumes[t];
        }
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        /* Hook entry: evolve 1 melodic/drum track harmonically scaled by CAOS */
        if (cycle == 8u && mtn_rng_unif(rng) < 0.45f + 0.50f * c) {
            uint8_t t = (uint8_t)(mtn_rng_next(rng) % MTN_NUM_TRACKS);
            mtn_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 3u) {
        /* Bar 4: Hip-Hop Pre-Phrase DJ Filter Build + Dub Echo accent */
        aj->phase = 1u; /* BLD */
        if (c > 0.15f) {
            proj->fx.flt_mix = (uint8_t)(30u + (uint8_t)(c * 40.0f));
            proj->fx.flt_cutoff = (mtn_rng_next(rng) & 1u) ? 62u : 36u;
        }
    } else if (cycle == 4u) {
        /* Bar 5: Bass Swap / Stripped Verse Pocket (drop Hi so Drums+Bass+Mid punch) */
        aj->phase = 4u; /* SWP */
        proj->fx.flt_mix = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        if (mtn_rng_unif(rng) < 0.55f + 0.30f * c) {
            proj->tracks[MTN_TRK_HI].mute = 1u;
        }
    } else if (cycle == 7u) {
        /* Bar 8: Classic 1-Bar Hip-Hop Kick/Bass Drop-Out + Post-Fader Dub Echo Throw! */
        aj->phase = 2u; /* DRP */
        proj->tracks[MTN_TRK_HI].mute = 0u;
        proj->tracks[MTN_TRK_BASS].mute = 1u;
        if (c > 0.35f) proj->tracks[MTN_TRK_DRUMS].mute = 1u;
        proj->fx.dly_mix = (uint8_t)(28u + (uint8_t)(c * 32.0f));
        proj->fx.dly_fb  = (uint8_t)(48u + (uint8_t)(c * 24.0f));
    } else if (cycle == 11u) {
        /* Bar 12: Dub Echo Throw on Mid/Hi while Drums+Bass roll */
        aj->phase = 5u; /* DUB */
        if (c > 0.20f) {
            proj->fx.dly_mix = (uint8_t)(24u + (uint8_t)(c * 34.0f));
            proj->fx.dly_fb  = (uint8_t)(42u + (uint8_t)(c * 28.0f));
        }
    } else if (cycle == 12u) {
        /* Bar 13: Clean return + CAOS-guided timbre morph */
        aj->phase = 6u; /* VAR */
        proj->fx.dly_mix = aj->saved_dly_mix;
        proj->fx.dly_fb  = aj->saved_dly_fb;
        if (c > 0.20f && mtn_rng_unif(rng) < 0.45f + 0.50f * c) {
            uint8_t t = (uint8_t)(1u + (mtn_rng_next(rng) % 3u));
            mtn_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 15u) {
        /* Bar 16: Turnaround HPF rise + subtle Drum variation before next 16-bar cycle */
        aj->phase = 1u; /* BLD */
        proj->fx.flt_mix = (uint8_t)(35u + (uint8_t)(c * 42.0f));
        proj->fx.flt_cutoff = 66u;
        if (mtn_rng_unif(rng) < 0.40f + 0.50f * c) {
            mtn_gen_vary_track_pattern(proj, MTN_TRK_DRUMS, rng);
        }
    }

    /* Smoothly swell any manually lowered active channel back up to target mix volume */
    for (uint8_t t = 0u; t < MTN_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < aj->target_volumes[t]) {
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + 20u);
            proj->tracks[t].volume = (next_v > aj->target_volumes[t]) ? aj->target_volumes[t] : next_v;
        }
    }
}
