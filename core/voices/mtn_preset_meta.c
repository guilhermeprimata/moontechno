/* MOONTECHNO Preset Metadata — 4 Tracks x 18 Curated Techno Presets (72 total) */
#include "mtn/voices.h"

static const char *k_trk_names[MTN_NUM_TRACKS] = {
    "1:909 DRUM", "2:ROLL BAS", "3:FM STAB", "4:NOISE FX"
};

static const char *k_trk_short[MTN_NUM_TRACKS] = {
    "909", "ROL", "STB", "NSX"
};

static const char *k_presets[MTN_NUM_TRACKS][MTN_NUM_PRESETS] = {
    {
        "DETROIT 909",  "MINIMAL CLK",  "PEAK RUMBLE",  "HYPNO KICK",   "BERLIN RAW",   "ACID TECH K",
        "TANH 150HZ",   "MICRO PERC",   "WAREHOUSE K",  "DARK 909 KT",  "INDUSTRIAL",   "CRISP HAT 9",
        "DUB TECH KT",  "CLICK RIM K",  "HARD PEAK K",  "SUB THUMP K",  "STEEL 909",    "RAW ANALOG"
    },
    {
        "ROLLING 16T",  "MINIMAL SUB",  "PEAK RUMBLE",  "HYPNO PULSE",  "ACID ROLL B",  "DETROIT SUB",
        "DARK SAW 16",  "CLEAN 55HZ",   "BERLIN BASS",  "SIDECH SUB",   "RAW SQUARE",   "DEEP OCT B",
        "RESO 16TH B",  "SUB KNOCK",    "DRIVE ROLL",   "MODULAR BAS",  "WAREHOUSE B",  "TIGHT PULSE"
    },
    {
        "FM 1:1.41",    "FM 1:2.71",    "FM 1:3.70",    "DETROIT CHD",  "DUB STAB 3",   "METAL PING",
        "MOD3 HYPNO",   "BELL CLANG",   "RAW CHORD 3",  "INDUSTRIAL",   "ECHO STAB",    "TINY CLICK",
        "RESO METAL",   "COLD FM 2.7",  "WAREHOUSE S",  "BERLIN CHRD",  "MODULAR FM",   "STEEL STAB"
    },
    {
        "SWEEP RISER",  "SHORT JET X",  "DRONE NOISE",  "BANDPASS N",   "STEAM HISS",   "DARK WIND",
        "BAR SWEEP",    "PNEUMATIC X",  "PINK DRONE",   "RESO FILTER",  "WHITE BURST",  "INDUSTRIAL",
        "HIGH SWEEP",   "TIGHT JET",    "LOW RUMBLE",   "CYBER HISS",   "BUILD UP 16",  "STATIC AIR"
    }
};

static const char *k_param_labels[MTN_NUM_TRACKS][4] = {
    { "TUNE", "TAIL", "DRIV", "GRIT" },
    { "CUTF", "GLID", "DRIV", "DCAY" },
    { "CUTF", "FMIX", "ENV ", "MOD " },
    { "FREQ", "RESO", "SWP ", "AIR " }
};

static const uint8_t k_preset_def[MTN_NUM_TRACKS][MTN_NUM_PRESETS][4] = {
    /* T1: 909 Techno Kick & Hats */
    {
        { 50u, 52u, 88u, 38u }, { 56u, 34u, 72u, 22u }, { 44u, 68u, 95u, 60u },
        { 48u, 48u, 86u, 42u }, { 46u, 58u, 92u, 55u }, { 52u, 46u, 84u, 36u },
        { 48u, 56u, 94u, 58u }, { 60u, 28u, 70u, 18u }, { 42u, 72u, 96u, 64u },
        { 46u, 50u, 88u, 44u }, { 44u, 62u, 96u, 70u }, { 54u, 42u, 80u, 30u },
        { 48u, 54u, 82u, 34u }, { 58u, 32u, 74u, 24u }, { 42u, 70u, 98u, 66u },
        { 46u, 60u, 86u, 38u }, { 50u, 44u, 90u, 52u }, { 52u, 50u, 84u, 40u }
    },
    /* T2: Rolling 16th Techno Bass */
    {
        { 48u, 12u, 38u, 36u }, { 38u, 10u, 22u, 44u }, { 54u, 14u, 58u, 48u },
        { 44u, 12u, 34u, 32u }, { 62u, 16u, 46u, 38u }, { 42u, 10u, 28u, 42u },
        { 56u, 14u, 54u, 40u }, { 34u, 8u,  18u, 50u }, { 58u, 16u, 62u, 44u },
        { 40u, 10u, 30u, 46u }, { 60u, 12u, 50u, 34u }, { 46u, 14u, 36u, 40u },
        { 64u, 16u, 48u, 36u }, { 36u, 8u,  24u, 48u }, { 58u, 14u, 66u, 42u },
        { 52u, 18u, 44u, 38u }, { 50u, 12u, 56u, 46u }, { 44u, 10u, 32u, 34u }
    },
    /* T3: Inharmonic Detroit FM Metal Stabs */
    {
        { 62u, 68u, 32u, 30u }, { 68u, 76u, 28u, 36u }, { 74u, 82u, 26u, 40u },
        { 56u, 54u, 38u, 34u }, { 52u, 48u, 42u, 44u }, { 78u, 84u, 22u, 28u },
        { 66u, 72u, 30u, 38u }, { 72u, 78u, 24u, 32u }, { 58u, 58u, 36u, 40u },
        { 70u, 86u, 28u, 48u }, { 54u, 52u, 44u, 46u }, { 80u, 64u, 18u, 24u },
        { 64u, 74u, 34u, 36u }, { 76u, 80u, 26u, 30u }, { 60u, 66u, 36u, 42u },
        { 56u, 60u, 40u, 38u }, { 68u, 76u, 32u, 44u }, { 72u, 82u, 28u, 34u }
    },
    /* T4: Filtered Noise Texture (300Hz HPF -> Resonant BPF: N / X / Sweep) */
    {
        { 54u, 68u, 74u, 60u }, { 66u, 58u, 24u, 50u }, { 46u, 52u, 86u, 66u },
        { 58u, 76u, 64u, 56u }, { 72u, 62u, 32u, 72u }, { 42u, 48u, 82u, 62u },
        { 60u, 72u, 78u, 64u }, { 70u, 64u, 20u, 54u }, { 48u, 44u, 88u, 68u },
        { 62u, 80u, 58u, 58u }, { 76u, 56u, 28u, 76u }, { 52u, 70u, 68u, 60u },
        { 68u, 74u, 76u, 66u }, { 64u, 60u, 18u, 48u }, { 38u, 54u, 84u, 52u },
        { 74u, 78u, 46u, 70u }, { 56u, 72u, 80u, 62u }, { 62u, 50u, 40u, 74u }
    }
};

const char *mtn_track_name(uint8_t track_id) { return k_trk_names[track_id % MTN_NUM_TRACKS]; }
const char *mtn_track_short(uint8_t track_id) { return k_trk_short[track_id % MTN_NUM_TRACKS]; }
const char *mtn_preset_name(uint8_t track_id, uint8_t preset_idx) { return k_presets[track_id % MTN_NUM_TRACKS][preset_idx % MTN_NUM_PRESETS]; }
const char *mtn_param_label(uint8_t track_id, uint8_t param_idx) { return k_param_labels[track_id % MTN_NUM_TRACKS][param_idx & 3u]; }
void mtn_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MTN_NUM_TRACKS;
    uint8_t pr = preset_idx % MTN_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) out_p[i] = k_preset_def[t][pr][i];
}
