// pad_core.h - hit detection for ONE piezo pad. Pure C, no ESP-IDF includes,
// so it can be unit-tested on the PC (tests/host).
//
// Feed it one ADC sample at a time (12-bit raw, 0..4095) with a microsecond
// timestamp. It tracks the idle level, spots the start of a hit, keeps the
// highest value for a short window, then reports ONE hit with a velocity 1..127.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t threshold;       // counts above idle that start a hit (noise margin)
    uint16_t full_scale;      // counts above idle that give velocity 127
    uint32_t peak_window_us;  // how long to keep looking for the highest value after the start
    uint32_t mask_us;         // dead time after a hit is reported (shortest repeat we accept)
    uint32_t env_tau_us;      // how fast the ring-down envelope falls
    uint8_t  env_margin_pct;  // a new hit must beat the ring-down envelope by this much (130 = 1.3x)
    uint8_t  echo_pct;        // a new hit must reach this % of the last hit's peak ...
    uint32_t echo_hold_us;    // ... in full until this long after it,
    uint32_t echo_end_us;     // ... fading to nothing at this time
} pad_cfg_t;

typedef enum { PAD_IDLE = 0, PAD_PEAKING, PAD_MASKED } pad_phase_t;

typedef struct {
    pad_phase_t phase;
    float baseline;           // slow average of the idle ADC level
    bool baseline_ready;
    uint16_t peak;            // highest (raw - baseline) seen in this hit
    uint32_t t_start_us;      // when the hit started
    uint32_t t_hit_us;        // when the hit was reported
    uint32_t t_last_us;       // previous sample
    float env;                // ring-down envelope
    uint16_t last_peak;       // 0 = no recent hit
} pad_state_t;

typedef struct {
    uint16_t peak;            // counts above idle
    uint8_t velocity;         // 1..127
} pad_hit_t;

// Defaults for a 27 mm disc behind 2.2 kOhm + 3.3 V zener (starting values, tune on the bench).
pad_cfg_t pad_default_cfg(void);

void pad_init(pad_state_t *s);

// Returns true when a finished hit is written to *out.
bool pad_feed(pad_state_t *s, const pad_cfg_t *cfg, uint16_t raw, uint32_t now_us, pad_hit_t *out);

// Counts above idle -> velocity 1..127 (logarithmic: soft hits keep resolution).
uint8_t pad_velocity(const pad_cfg_t *cfg, uint16_t peak);
