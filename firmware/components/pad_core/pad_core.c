#include "pad_core.h"
#include <math.h>

pad_cfg_t pad_default_cfg(void)
{
    pad_cfg_t c = {
        .threshold = 150,         // about 0.12 V above idle: ignores handling noise; raise if movement triggers
        .full_scale = 3500,       // hardest finger tap seen on the bench was 3583
        .peak_window_us = 2000,   // piezo first peak arrives within about 1 ms
        .mask_us = 15000,         // 15 ms: repeats faster than this are not possible by hand
        .env_tau_us = 8000,
        .env_margin_pct = 130,
        .echo_pct = 30,           // bench echoes were 7..25 % of the hit, 50..250 ms later
        .echo_hold_us = 120000,
        .echo_end_us = 300000,
    };
    return c;
}

void pad_init(pad_state_t *s)
{
    s->phase = PAD_IDLE;
    s->baseline = 0.0f;
    s->baseline_ready = false;
    s->peak = 0;
    s->t_start_us = 0;
    s->t_hit_us = 0;
    s->t_last_us = 0;
    s->env = 0.0f;
    s->last_peak = 0;
}

uint8_t pad_velocity(const pad_cfg_t *cfg, uint16_t peak)
{
    if (peak <= cfg->threshold) return 1;
    if (peak >= cfg->full_scale) return 127;
    float x = logf((float)peak / (float)cfg->threshold) /
              logf((float)cfg->full_scale / (float)cfg->threshold);   // 0..1
    int v = 1 + (int)(126.0f * x + 0.5f);
    if (v < 1) v = 1;
    if (v > 127) v = 127;
    return (uint8_t)v;
}

// The level a new hit has to reach right now.
static float trigger_level(pad_state_t *s, const pad_cfg_t *cfg, uint32_t now_us)
{
    float level = (float)cfg->threshold;
    float ring = s->env * (float)cfg->env_margin_pct * 0.01f;
    if (ring > level) level = ring;
    if (s->last_peak) {
        uint32_t since = (uint32_t)(now_us - s->t_hit_us);
        if (since >= cfg->echo_end_us) {
            s->last_peak = 0;
        } else {
            float echo = (float)s->last_peak * (float)cfg->echo_pct * 0.01f;
            if (since > cfg->echo_hold_us) {
                echo *= (float)(cfg->echo_end_us - since) / (float)(cfg->echo_end_us - cfg->echo_hold_us);
            }
            if (echo > level) level = echo;
        }
    }
    return level;
}

bool pad_feed(pad_state_t *s, const pad_cfg_t *cfg, uint16_t raw, uint32_t now_us, pad_hit_t *out)
{
    if (!s->baseline_ready) {            // first sample sets the idle level
        s->baseline = (float)raw;
        s->baseline_ready = true;
        s->t_last_us = now_us;
        return false;
    }

    float d = (float)raw - s->baseline;
    uint16_t delta = d > 0.0f ? (uint16_t)d : 0;
    uint32_t dt = (uint32_t)(now_us - s->t_last_us);
    s->t_last_us = now_us;

    // trigger level is judged against the envelope BEFORE this sample is added to it
    float level = trigger_level(s, cfg, now_us);
    float fall = (float)dt / (float)cfg->env_tau_us;
    if (fall > 1.0f) fall = 1.0f;
    s->env -= s->env * fall;
    if ((float)delta > s->env) s->env = (float)delta;

    if (s->phase == PAD_MASKED && (uint32_t)(now_us - s->t_hit_us) >= cfg->mask_us) {
        s->phase = PAD_IDLE;
    }

    switch (s->phase) {
    case PAD_IDLE:
        if ((float)delta >= level) {
            s->phase = PAD_PEAKING;
            s->peak = delta;
            s->t_start_us = now_us;
        } else if (delta < cfg->threshold / 2u) {
            s->baseline += d * (1.0f / 512.0f);   // follow slow drift, only while quiet
        }
        return false;

    case PAD_PEAKING:
        if (delta > s->peak) s->peak = delta;
        if ((uint32_t)(now_us - s->t_start_us) >= cfg->peak_window_us) {
            out->peak = s->peak;
            out->velocity = pad_velocity(cfg, s->peak);
            s->phase = PAD_MASKED;
            s->t_hit_us = now_us;
            s->last_peak = s->peak;
            return true;
        }
        return false;

    case PAD_MASKED:
        return false;
    }
    return false;
}
