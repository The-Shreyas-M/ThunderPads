// drum_synth.h - synthesised kick drum, 8-bit unsigned output for the ESP32 DAC.
// Pure C, host-tested.
#pragma once
#include <stddef.h>
#include <stdint.h>

// Largest swing around mid-scale (128). Kept low: the DAC's full 3.3 V swing would
// overdrive the PAM8403 and a 4 Ohm speaker could pull more than USB can give.
#define KICK_MAX_AMP 110

typedef struct {
    float rate;       // samples per second
    float phase;      // radians
    float amp;        // current swing, 0 = silent
    float sweep;      // extra pitch above the base note, falls quickly
    float amp_decay;  // per-sample multipliers
    float sweep_decay;
} kick_t;

void kick_init(kick_t *k, uint32_t rate_hz);
void kick_trigger(kick_t *k, uint8_t velocity);        // velocity 1..127
void kick_render(kick_t *k, uint8_t *out, size_t n);

// ---- drum voices: one voice per pad, mixed into one 8-bit stream ----
#define NUM_VOICES 34

typedef struct {
    const char *name;
    float base_hz, sweep_hz, sweep_tau_s;   // tone: settles to base_hz, starts sweep_hz higher
    float tone_tau_s, tone_level;           // tone loudness decay and share (0..1)
    float ratio2, level2;                   // second partial (frequency ratio, share of the tone)
    float noise_tau_s, noise_level;         // noise loudness decay and share (0..1)
    int highpass;                           // 1 = bright noise (hats, clap)
    int square;                             // 1 = square-wave tone (retro, 808 cowbell/hat)
} voice_def_t;

typedef struct {
    const voice_def_t *def;
    float rate, phase, phase2, tone_amp, noise_amp, sweep, prev_noise;
    float tone_decay, noise_decay, sweep_decay;
    uint32_t rng;
} voice_t;

const voice_def_t *voice_def(int index);                 // 0..NUM_VOICES-1
void voice_init(voice_t *v, int index, uint32_t rate_hz);
void voice_trigger(voice_t *v, uint8_t velocity);        // 1..127
// Adds this voice into acc[0..n-1] (signed, around 0).
void voice_mix(voice_t *v, int32_t *acc, size_t n);
// Converts the mix to unsigned 8-bit around 128 with clipping.
void mix_to_u8(const int32_t *acc, uint8_t *out, size_t n);

// Soft-limits the mix (no hard clipping) to +-limit around 128 and smooths it with a one-pole
// low-pass (lp state, may be NULL) to take the edge off the 8-bit steps.
void mix_to_u8_ex(const int32_t *acc, uint8_t *out, size_t n, int limit, float *lp);
