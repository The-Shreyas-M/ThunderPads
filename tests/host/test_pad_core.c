// Host test for pad_core. Build + run: see tests/host/run.sh
#include <stdio.h>
#include <stdlib.h>
#include "pad_core.h"
#include "drum_synth.h"

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); fails++; } else printf("ok:   %s\n", msg); } while (0)

// Feed a synthetic hit: idle level `idle`, then a decaying ring starting at idle+amp, 50 us per sample.
static int run_hit(pad_state_t *s, const pad_cfg_t *c, uint32_t *t, int idle, int amp, int *hits, pad_hit_t *last)
{
    int n = 0;
    for (int i = 0; i < 20000; i++) {           // 1 s at 50 us
        int v = idle;
        if (i >= 100 && i < 100 + 600) {        // 30 ms ring, decaying linearly
            v = idle + amp * (600 - (i - 100)) / 600;
            if (i % 2) v = idle;                // alternate swings: piezo rings both ways
        }
        *t += 50;
        pad_hit_t h;
        if (pad_feed(s, c, (uint16_t)v, *t, &h)) { n++; *last = h; }
    }
    *hits += n;
    return n;
}

// One tap: 4 ms of ringing at 50 us per sample, then quiet until `gap_us` has passed.
static int tap(pad_state_t *s, const pad_cfg_t *c, uint32_t *t, int amp, uint32_t gap_us)
{
    int n = 0;
    for (uint32_t i = 0; i < gap_us / 50; i++) {
        int v = (i < 80 && !(i % 2)) ? amp * (int)(80 - i) / 80 : 0;
        pad_hit_t h;
        *t += 50;
        if (pad_feed(s, c, (uint16_t)v, *t, &h)) n++;
    }
    return n;
}

static void test_speed_and_echo(void)
{
    pad_cfg_t c = pad_default_cfg();
    pad_state_t s; pad_init(&s);
    uint32_t t = 0;
    tap(&s, &c, &t, 0, 10000);

    int n = 0;
    for (int i = 0; i < 20; i++) n += tap(&s, &c, &t, 2000, 30000);
    CHECK(n == 20, "20 equal strokes 30 ms apart are all counted");

    tap(&s, &c, &t, 0, 500000);
    n = tap(&s, &c, &t, 2200, 100000);
    n += tap(&s, &c, &t, 480, 400000);
    CHECK(n == 1, "22 % echo 100 ms after a hit is ignored");

    n = tap(&s, &c, &t, 2200, 60000);
    n += tap(&s, &c, &t, 1100, 400000);
    CHECK(n == 2, "half-strength stroke 60 ms after a hit is counted");

    n = tap(&s, &c, &t, 2200, 350000);
    n += tap(&s, &c, &t, 250, 400000);
    CHECK(n == 2, "soft stroke 350 ms after a hard one is counted");

    n = 0;
    for (int i = 0; i < 20000; i++) {            // long exponential-ish ring, 30 ms per halving
        int amp = 3000 >> (i / 600 > 15 ? 15 : i / 600);
        pad_hit_t h;
        t += 50;
        if (pad_feed(&s, &c, (uint16_t)(i % 2 ? 0 : amp), t, &h)) n++;
    }
    CHECK(n == 1, "a long ring-down gives one hit");
}

static void test_voices(void)
{
    for (int i = 0; i < NUM_VOICES; i++) {
        voice_t v; voice_init(&v, i, 22050);
        int32_t acc[64]; uint8_t out[64];
        int peak = 0, ok = 1;
        for (int j = 0; j < 64; j++) acc[j] = 0;
        voice_mix(&v, acc, 64); mix_to_u8(acc, out, 64);
        for (int j = 0; j < 64; j++) if (out[j] != 128) ok = 0;
        CHECK(ok, "voice silent before trigger");
        voice_trigger(&v, 127);
        for (int k = 0; k < 40; k++) {
            for (int j = 0; j < 64; j++) acc[j] = 0;
            voice_mix(&v, acc, 64); mix_to_u8(acc, out, 64);
            for (int j = 0; j < 64; j++) { int d = out[j] > 128 ? out[j] - 128 : 128 - out[j]; if (d > peak) peak = d; }
        }
        CHECK(peak > 10 && peak <= 125, "voice makes sound within limit");
        for (int k = 0; k < 1800; k++) { for (int j = 0; j < 64; j++) acc[j] = 0; voice_mix(&v, acc, 64); }
        int tail = 0; for (int j = 0; j < 64; j++) tail |= acc[j];
        CHECK(tail == 0, "voice fades to silence");
    }
}

static void test_kick(void)
{
    kick_t k; kick_init(&k, 22050);
    uint8_t buf[64];
    kick_render(&k, buf, 64);
    int quiet = 1;
    for (int i = 0; i < 64; i++) quiet &= buf[i] == 128;
    CHECK(quiet, "kick is silent before a trigger");
    kick_trigger(&k, 127);
    int lo = 255, hi = 0;
    for (int j = 0; j < 20; j++) {
        kick_render(&k, buf, 64);
        for (int i = 0; i < 64; i++) { if (buf[i] < lo) lo = buf[i]; if (buf[i] > hi) hi = buf[i]; }
    }
    CHECK(hi > 150 && lo < 106 && hi <= 128 + KICK_MAX_AMP && lo >= 128 - KICK_MAX_AMP, "kick swings within its volume limit");
    for (int j = 0; j < 400; j++) kick_render(&k, buf, 64);
    CHECK(buf[63] == 128, "kick fades back to silence");
}

int main(void)
{
    pad_cfg_t c = pad_default_cfg();
    pad_state_t s; pad_init(&s);
    uint32_t t = 0; int hits = 0; pad_hit_t last = {0};

    // idle noise must not trigger
    for (int i = 0; i < 5000; i++) { t += 50; pad_hit_t h; if (pad_feed(&s, &c, (uint16_t)(100 + rand() % 20), t, &h)) hits++; }
    CHECK(hits == 0, "idle noise (+-20 counts) gives no hit");

    run_hit(&s, &c, &t, 110, 3000, &hits, &last);
    CHECK(hits == 1, "one hard hit gives exactly one report (ring-down does not double trigger)");
    CHECK(last.velocity >= 120, "hard hit velocity near 127");

    int before = hits; pad_hit_t soft = {0};
    run_hit(&s, &c, &t, 110, 300, &hits, &soft);
    CHECK(hits == before + 1, "soft hit is detected");
    CHECK(soft.velocity >= 1 && soft.velocity < 40, "soft hit has a low velocity");

    CHECK(pad_velocity(&c, 1) == 1 && pad_velocity(&c, 5000) == 127, "velocity clamps to 1 and 127");
    CHECK(pad_velocity(&c, 400) > pad_velocity(&c, 200), "velocity rises with peak");

    test_speed_and_echo();
    test_kick();
    test_voices();

    printf(fails ? "RESULT: %d FAILED\n" : "RESULT: all passed\n", fails);
    return fails ? 1 : 0;
}
