#include "drum_synth.h"
#include <math.h>

#define TWO_PI      6.2831853f
#define BASE_HZ     60.0f     // pitch the kick settles to (a small speaker cannot go much lower)
#define SWEEP_HZ    140.0f    // starts this much higher
#define AMP_TAU_S   0.09f     // loudness decay
#define SWEEP_TAU_S 0.025f    // pitch drop

void kick_init(kick_t *k, uint32_t rate_hz)
{
    k->rate = (float)rate_hz;
    k->phase = 0.0f;
    k->amp = 0.0f;
    k->sweep = 0.0f;
    k->amp_decay = expf(-1.0f / (AMP_TAU_S * k->rate));
    k->sweep_decay = expf(-1.0f / (SWEEP_TAU_S * k->rate));
}

void kick_trigger(kick_t *k, uint8_t velocity)
{
    k->phase = 0.0f;
    k->sweep = SWEEP_HZ;
    k->amp = (float)KICK_MAX_AMP * (0.2f + 0.8f * (float)velocity / 127.0f);
}

void kick_render(kick_t *k, uint8_t *out, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        if (k->amp < 0.5f) {
            k->amp = 0.0f;
            out[i] = 128;
            continue;
        }
        out[i] = (uint8_t)(128 + (int)(k->amp * sinf(k->phase)));
        k->phase += TWO_PI * (BASE_HZ + k->sweep) / k->rate;
        if (k->phase >= TWO_PI) k->phase -= TWO_PI;
        k->amp *= k->amp_decay;
        k->sweep *= k->sweep_decay;
    }
}

// ---- voices ----
// Approximations built from a swept tone, a second partial and filtered noise. They suggest the
// real instruments on a small speaker; they are not samples.
static const voice_def_t VOICES[NUM_VOICES] = {
 //  name           base sweep swTau  toneTau tone  ratio2 lvl2  nTau   noise hp sq
 // --- acoustic kit (0-7) ---
 { "Kick",          60, 140, 0.025f, 0.090f, 1.0f, 0,    0,    0.000f, 0.0f, 0, 0 },
 { "Snare",        180,  60, 0.020f, 0.080f, 0.5f, 0,    0,    0.110f, 0.7f, 1, 0 },
 { "Tom low",      100,  70, 0.040f, 0.200f, 1.0f, 0,    0,    0.000f, 0.0f, 0, 0 },
 { "Tom high",     170,  90, 0.035f, 0.160f, 1.0f, 0,    0,    0.000f, 0.0f, 0, 0 },
 { "Hat closed",     0,   0, 0.010f, 0.000f, 0.0f, 0,    0,    0.030f, 1.0f, 1, 0 },
 { "Hat open",       0,   0, 0.010f, 0.000f, 0.0f, 0,    0,    0.220f, 1.0f, 1, 0 },
 { "Clap",           0,   0, 0.010f, 0.000f, 0.0f, 0,    0,    0.075f, 1.0f, 1, 0 },
 { "Rim",          560,   0, 0.010f, 0.045f, 0.8f, 0,    0,    0.020f, 0.4f, 1, 0 },
 // --- 808 (8-13) ---
 { "808 Kick",      45,  90, 0.030f, 0.450f, 1.0f, 0,    0,    0.000f, 0.0f, 0, 0 },
 { "808 Snare",    190,  40, 0.020f, 0.090f, 0.6f, 0,    0,    0.160f, 0.6f, 1, 0 },
 { "808 Hat",     5200,   0, 0.010f, 0.050f, 0.6f, 1.504f, 0.7f, 0.050f, 0.4f, 1, 1 },
 { "808 Clap",       0,   0, 0.010f, 0.000f, 0.0f, 0,    0,    0.090f, 1.0f, 1, 0 },
 { "808 Cowbell",  540,   0, 0.010f, 0.150f, 1.0f, 1.48f,  0.9f, 0.000f, 0.0f, 0, 1 },
 { "808 Tom",      110,  50, 0.040f, 0.300f, 1.0f, 0,    0,    0.000f, 0.0f, 0, 0 },
 // --- 909 (14-19) ---
 { "909 Kick",      55, 160, 0.020f, 0.250f, 1.0f, 0,    0,    0.008f, 0.3f, 1, 0 },
 { "909 Snare",    200,  50, 0.015f, 0.100f, 0.5f, 0,    0,    0.130f, 0.9f, 1, 0 },
 { "909 Hat closed",7000, 0, 0.010f, 0.035f, 0.3f, 1.35f, 0.8f, 0.035f, 1.0f, 1, 1 },
 { "909 Hat open", 7000,  0, 0.010f, 0.250f, 0.3f, 1.35f, 0.8f, 0.250f, 1.0f, 1, 1 },
 { "909 Clap",       0,   0, 0.010f, 0.000f, 0.0f, 0,    0,    0.110f, 1.0f, 1, 0 },
 { "909 Rim",      480,   0, 0.010f, 0.030f, 0.8f, 2.1f,  0.5f, 0.010f, 0.3f, 1, 0 },
 // --- retro / chip (20-23) ---
 { "Chip Kick",     50, 200, 0.030f, 0.150f, 1.0f, 0,    0,    0.000f, 0.0f, 0, 1 },
 { "Chip Snare",   220,   0, 0.010f, 0.060f, 0.4f, 0,    0,    0.120f, 0.8f, 0, 1 },
 { "Chip Blip",    880, 400, 0.030f, 0.080f, 1.0f, 0,    0,    0.000f, 0.0f, 0, 1 },
 { "Laser",        300,1500, 0.100f, 0.250f, 1.0f, 0,    0,    0.000f, 0.0f, 0, 0 },
 // --- tabla (24-28) ---
 { "Tabla Ge",      85,  70, 0.090f, 0.350f, 1.0f, 1.5f,  0.15f,0.000f, 0.0f, 0, 0 },
 { "Tabla Na",     440,   0, 0.010f, 0.220f, 0.9f, 2.0f,  0.45f,0.012f, 0.3f, 1, 0 },
 { "Tabla Tin",    380,   0, 0.010f, 0.450f, 0.9f, 2.0f,  0.6f, 0.008f, 0.2f, 1, 0 },
 { "Tabla Tun",    300,   0, 0.010f, 0.500f, 1.0f, 3.0f,  0.3f, 0.000f, 0.0f, 0, 0 },
 { "Tabla Dha",     90,  70, 0.090f, 0.300f, 1.0f, 4.9f,  0.7f, 0.010f, 0.2f, 1, 0 },
 // --- Indian percussion (29-33) ---
 { "Dholak Bass",   70,  60, 0.060f, 0.300f, 1.0f, 0,    0,    0.010f, 0.1f, 0, 0 },
 { "Dholak Tak",   700, 200, 0.020f, 0.080f, 0.6f, 0,    0,    0.040f, 0.6f, 1, 0 },
 { "Ghungroo",       0,   0, 0.010f, 0.000f, 0.0f, 0,    0,    0.120f, 0.7f, 1, 0 },
 { "Conga",        220,  60, 0.020f, 0.220f, 1.0f, 2.1f,  0.15f,0.005f, 0.2f, 1, 0 },
 { "Bongo",        330,  80, 0.020f, 0.160f, 1.0f, 2.1f,  0.15f,0.005f, 0.2f, 1, 0 },
};

const voice_def_t *voice_def(int index) { return &VOICES[index]; }

void voice_init(voice_t *v, int index, uint32_t rate_hz)
{
    const voice_def_t *d = &VOICES[index];
    v->def = d;
    v->rate = (float)rate_hz;
    v->phase = v->phase2 = v->tone_amp = v->noise_amp = v->sweep = v->prev_noise = 0.0f;
    v->tone_decay  = d->tone_tau_s  > 0 ? expf(-1.0f / (d->tone_tau_s  * v->rate)) : 0.0f;
    v->noise_decay = d->noise_tau_s > 0 ? expf(-1.0f / (d->noise_tau_s * v->rate)) : 0.0f;
    v->sweep_decay = expf(-1.0f / (d->sweep_tau_s * v->rate));
    v->rng = 0x1234567u + (uint32_t)index * 7919u;
}

void voice_trigger(voice_t *v, uint8_t velocity)
{
    // squared curve: a soft tap is clearly quieter, a hard hit is full scale
    float x = (float)velocity / 127.0f;
    float g = (float)KICK_MAX_AMP * (0.08f + 0.92f * x * x);
    v->phase = v->phase2 = 0.0f;
    v->sweep = v->def->sweep_hz;
    v->tone_amp = g * v->def->tone_level / (1.0f + v->def->level2);
    v->noise_amp = g * v->def->noise_level;
}

static inline float wave(float ph, int square)
{
    if (square) return ph < 3.1415927f ? 0.6f : -0.6f;
    return sinf(ph);
}

void voice_mix(voice_t *v, int32_t *acc, size_t n)
{
    const voice_def_t *d = v->def;
    for (size_t i = 0; i < n; i++) {
        if (v->tone_amp < 0.3f && v->noise_amp < 0.3f) {
            v->tone_amp = v->noise_amp = 0.0f;
            return;   // silent: nothing more to add in this chunk
        }
        float s = 0.0f;
        if (v->tone_amp >= 0.3f) {
            float f = d->base_hz + v->sweep;
            s += v->tone_amp * wave(v->phase, d->square);
            v->phase += TWO_PI * f / v->rate;
            if (v->phase >= TWO_PI) v->phase -= TWO_PI;
            if (d->level2 > 0.0f) {
                s += v->tone_amp * d->level2 * wave(v->phase2, d->square);
                v->phase2 += TWO_PI * f * d->ratio2 / v->rate;
                if (v->phase2 >= TWO_PI) v->phase2 -= TWO_PI;
            }
            v->tone_amp *= v->tone_decay;
            v->sweep *= v->sweep_decay;
        }
        if (v->noise_amp >= 0.3f) {
            v->rng = v->rng * 1664525u + 1013904223u;
            float nz = ((float)(int32_t)(v->rng >> 16 & 0xFF) - 127.5f) / 127.5f;
            if (d->highpass) { float h = nz - v->prev_noise; v->prev_noise = nz; nz = h * 0.7f; }
            s += v->noise_amp * nz;
            v->noise_amp *= v->noise_decay;
        }
        acc[i] += (int32_t)s;
    }
}

void mix_to_u8_ex(const int32_t *acc, uint8_t *out, size_t n, int limit, float *lp)
{
    const float full = (float)KICK_MAX_AMP;     // one voice at full velocity just fits
    for (size_t i = 0; i < n; i++) {
        float u = (float)acc[i] / full;
        if (u > 1.0f) u = 1.0f;
        if (u < -1.0f) u = -1.0f;
        float y = (float)limit * (1.5f * u - 0.5f * u * u * u);   // smooth saturation, no hard edge
        if (lp) { *lp += 0.75f * (y - *lp); y = *lp; }            // ~6 kHz low-pass at 22 kHz
        int v = 128 + (int)(y + (y >= 0 ? 0.5f : -0.5f));
        out[i] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
    }
}

void mix_to_u8(const int32_t *acc, uint8_t *out, size_t n)
{
    mix_to_u8_ex(acc, out, n, 120, NULL);
}
