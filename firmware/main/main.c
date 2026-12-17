// ThunderPads: 8 piezo pads on a classic ESP32. Every hit plays that pad's drum voice on D25 and is printed on serial.
//
// Core 1: tight loop reading the pad ADC and running pad_core (hit detection).
// Core 0: audio task (synth -> DAC on GPIO25), plus printing hits and a status line every 5 s.
// Pin plan and wiring: docs/WIRING.md. All tunables: pad_core.c pad_default_cfg().
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "driver/dac_continuous.h"
#include "driver/dac_oneshot.h"
#include "esp_rom_sys.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "pad_core.h"
#include "drum_synth.h"
#include "nvs_flash.h"
#include "esp_system.h"
#include "tp_config.h"
#include "setup_mode.h"

#define AUDIO_TEST 0   // 1 = endless A-B-C-D tone test, no pads; 0 = normal drum kit
#define AUDIO_RATE_HZ 22050
#define AUDIO_CHUNK   64      // samples per DMA buffer = 2.9 ms

static const char *TAG = "thunderpads";

// ---- pad table. Sprint 1 = one entry. Sprint 2 adds the other nine (see docs/WIRING.md). ----
#define LED_GPIO 2   // onboard LED on most ESP32 DevKit V1 boards (silkscreen D2)

typedef struct {
    int gpio;        // GPIO number = the number after "D" on the board silkscreen
    const char *label;
} pad_def_t;

static const pad_def_t PADS[] = {
    { 34, "D34" },   // pad 1 kick       ADC1
    { 35, "D35" },   // pad 2 snare      ADC1
    { 32, "D32" },   // pad 3 tom low    ADC1
    { 33, "D33" },   // pad 4 tom high   ADC1
    { 36, "VP"  },   // pad 5 hat closed ADC1
    { 39, "VN"  },   // pad 6 hat open   ADC1
    { 27, "D27" },   // pad 7 clap       ADC2 (fine: Wi-Fi is off)
    { 13, "D13" },   // pad 8 rim        ADC2
};
#define NUM_PADS ((int)(sizeof(PADS) / sizeof(PADS[0])))

typedef struct {
    uint8_t pad;     // 0-based index into PADS
    uint16_t peak;
    uint8_t velocity;
    uint32_t t_ms;
} hit_msg_t;

static QueueHandle_t s_hits;
typedef struct { uint8_t pad; uint8_t velocity; } note_msg_t;
static QueueHandle_t s_notes;    // (pad, velocity) for the audio task
static adc_oneshot_unit_handle_t s_adc[2];   // [0] = ADC1, [1] = ADC2
static uint8_t s_unit[NUM_PADS];
static adc_channel_t s_chan[NUM_PADS];
static pad_state_t s_state[NUM_PADS];
static pad_cfg_t s_cfg;
static pad_cfg_t s_cfgp[NUM_PADS];   // per-pad copy: threshold raised to the measured noise
static tp_config_t s_tp;

static volatile uint32_t s_dropped;
static volatile uint32_t s_samples;              // for the samples-per-second status line
static volatile uint16_t s_raw_max[NUM_PADS];    // highest raw value since last status
static volatile float s_baseline[NUM_PADS];

static void adc_setup(void)
{
    adc_oneshot_unit_init_cfg_t u1 = { .unit_id = ADC_UNIT_1 };
    adc_oneshot_unit_init_cfg_t u2 = { .unit_id = ADC_UNIT_2 };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&u1, &s_adc[0]));
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&u2, &s_adc[1]));
    for (int i = 0; i < NUM_PADS; i++) {
        adc_unit_t unit;
        ESP_ERROR_CHECK(adc_oneshot_io_to_channel(PADS[i].gpio, &unit, &s_chan[i]));
        s_unit[i] = (unit == ADC_UNIT_1) ? 0 : 1;
        adc_oneshot_chan_cfg_t ch_cfg = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };
        ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc[s_unit[i]], s_chan[i], &ch_cfg));
    }
}

// Neighbour guard: a bump travelling through the plate/foam (or a ghost reading from the
// previous ADC channel) makes similar hits on other pads within a few ms of the real one.
// Hits are held for XTALK_HOLD_US and only the strongest one in that window is played.
#define XTALK_HOLD_US 6000
#define XTALK_KEEP_PCT 85    // a second pad also plays only if it reaches this % of the strongest
static bool s_pend;
static uint32_t s_pend_t;
static hit_msg_t s_pend_hit;

static void emit_pending(void)
{
    note_msg_t n = { .pad = s_pend_hit.pad, .velocity = s_pend_hit.velocity };
    xQueueSend(s_notes, &n, 0);
    xQueueSend(s_hits, &s_pend_hit, 0);
    s_pend = false;
}

static void sampler_task(void *arg)
{
    (void)arg;
    for (;;) {
        for (int i = 0; i < NUM_PADS; i++) {
            int raw = 0;
            // The ESP32 ADC holds a charge from the previous channel when the source is
            // high-impedance (1 MOhm bleeder). Read once and throw it away, then read for real.
            adc_oneshot_read(s_adc[s_unit[i]], s_chan[i], &raw);
            if (adc_oneshot_read(s_adc[s_unit[i]], s_chan[i], &raw) != ESP_OK) continue;
            uint32_t now = (uint32_t)esp_timer_get_time();
            if ((uint16_t)raw > s_raw_max[i]) s_raw_max[i] = (uint16_t)raw;
            pad_hit_t hit;
            if (pad_feed(&s_state[i], &s_cfgp[i], (uint16_t)raw, now, &hit)) {
                hit_msg_t m = { .pad = (uint8_t)i, .peak = hit.peak, .velocity = hit.velocity,
                                .t_ms = now / 1000u };
                if (!s_pend) {
                    s_pend = true; s_pend_t = now; s_pend_hit = m;
                } else if (m.peak > s_pend_hit.peak) {
                    // stronger hit in the window: it replaces the held one (the held one was a ghost)
                    s_pend_hit = m; s_dropped++;
                } else if ((uint32_t)m.peak * 100u >= (uint32_t)s_pend_hit.peak * XTALK_KEEP_PCT &&
                           m.pad != s_pend_hit.pad) {
                    emit_pending(); s_pend = true; s_pend_t = now; s_pend_hit = m;
                } else {
                    s_dropped++;
                }
            }
            s_baseline[i] = s_state[i].baseline;
        }
        if (s_pend && (uint32_t)esp_timer_get_time() - s_pend_t >= XTALK_HOLD_US) emit_pending();
        s_samples++;
    }
}

static void audio_task(void *arg)
{
    (void)arg;
    dac_continuous_handle_t dac;
    dac_continuous_config_t cfg = {
        .chan_mask = DAC_CHANNEL_MASK_CH0,        // CH0 = GPIO25 = board label D25
        .desc_num = 3,                            // 3 buffers: under 9 ms queued
        .buf_size = AUDIO_CHUNK * 2,              // ESP32 DMA uses 2 bytes per sample
        .freq_hz = AUDIO_RATE_HZ,
        .offset = 0,
        .clk_src = DAC_DIGI_CLK_SRC_DEFAULT,
        .chan_mode = DAC_CHANNEL_MODE_SIMUL,
    };
    ESP_ERROR_CHECK(dac_continuous_new_channels(&cfg, &dac));
    ESP_ERROR_CHECK(dac_continuous_enable(dac));

    voice_t voice[NUM_PADS];
    for (int i = 0; i < NUM_PADS; i++) voice_init(&voice[i], s_tp.sound[i] % NUM_VOICES, AUDIO_RATE_HZ);
    float lp = 0.0f;
    const int limit = 12 * s_tp.volume;      // volume 1..10 -> swing 12..120 around mid-scale
    uint8_t buf[AUDIO_CHUNK];
    int32_t acc[AUDIO_CHUNK];
    for (;;) {
        note_msg_t n;
        while (xQueueReceive(s_notes, &n, 0) == pdTRUE) voice_trigger(&voice[n.pad], n.velocity);
        for (int j = 0; j < AUDIO_CHUNK; j++) acc[j] = 0;
        for (int i = 0; i < NUM_PADS; i++) voice_mix(&voice[i], acc, AUDIO_CHUNK);
        mix_to_u8_ex(acc, buf, AUDIO_CHUNK, limit, &lp);
        dac_continuous_write(dac, buf, AUDIO_CHUNK, NULL, -1);   // blocks until a buffer is free
    }
}

// Switch between D14 and GND: hold 1 s to restart into setup mode (Wi-Fi page).
static void button_task(void *arg)
{
    (void)arg;
    gpio_reset_pin(14);
    gpio_set_direction(14, GPIO_MODE_INPUT);
    gpio_set_pull_mode(14, GPIO_PULLUP_ONLY);
    int held = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(50));
        held = gpio_get_level(14) == 0 ? held + 1 : 0;
        if (held >= 20) {
            tp_setup_flag_set(true);
            ESP_LOGI(TAG, "switch held: restarting into SETUP mode");
            esp_restart();
        }
    }
}

// Calibration: measure each idle pad for 0.8 s; the trigger threshold is never below 2x its noise.
static void calibrate(void)
{
    uint16_t noise[NUM_PADS] = { 0 };
    int64_t end = esp_timer_get_time() + 800000;
    while (esp_timer_get_time() < end) {
        for (int i = 0; i < NUM_PADS; i++) {
            int raw = 0;
            adc_oneshot_read(s_adc[s_unit[i]], s_chan[i], &raw);
            adc_oneshot_read(s_adc[s_unit[i]], s_chan[i], &raw);
            if ((uint16_t)raw > noise[i]) noise[i] = (uint16_t)raw;
        }
    }
    for (int i = 0; i < NUM_PADS; i++) {
        s_cfgp[i] = s_cfg;
        uint16_t t = (uint16_t)(noise[i] * 2u);
        if (t > s_cfg.threshold) s_cfgp[i].threshold = t;
        printf("CAL pad=%d noise=%u threshold=%u\n", i + 1, noise[i], s_cfgp[i].threshold);
    }
}

void app_main(void)
{
    esp_err_t nv = nvs_flash_init();
    if (nv == ESP_ERR_NVS_NO_FREE_PAGES || nv == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
    if (tp_setup_flag_get()) {          // set by the switch: one visit to setup, then back to play
        tp_setup_flag_set(false);
        setup_mode_run();               // never returns
    }
    tp_config_load(&s_tp);

    ESP_LOGI(TAG, "ThunderPads boot (8 voices on D25). %d pad(s) configured", NUM_PADS);

    // alive check: 3 blinks on the onboard LED
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
    for (int i = 0; i < 3; i++) {
        gpio_set_level(LED_GPIO, 1); vTaskDelay(pdMS_TO_TICKS(150));
        gpio_set_level(LED_GPIO, 0); vTaskDelay(pdMS_TO_TICKS(150));
    }

#if AUDIO_TEST
    {   // endless A B C D test on D25, full swing, nothing else runs
        dac_oneshot_handle_t d;
        dac_oneshot_config_t dc = { .chan_id = DAC_CHAN_0 };
        ESP_ERROR_CHECK(dac_oneshot_new_channel(&dc, &d));
        const int half_us[4] = { 1136, 1012, 956, 852 };   // 440, 494, 523, 587 Hz
        for (;;) {
            for (int n = 0; n < 4; n++) {
                int cycles = 500000 / (2 * half_us[n]);
                for (int c = 0; c < cycles; c++) {
                    dac_oneshot_output_voltage(d, 255); esp_rom_delay_us(half_us[n]);
                    dac_oneshot_output_voltage(d, 0);   esp_rom_delay_us(half_us[n]);
                }
                vTaskDelay(1);
            }
        }
    }
#endif
    s_cfg = pad_default_cfg();
    for (int i = 0; i < NUM_PADS; i++) s_cfgp[i] = s_cfg;
    for (int i = 0; i < NUM_PADS; i++) pad_init(&s_state[i]);
    s_hits = xQueueCreate(32, sizeof(hit_msg_t));
    adc_setup();
    s_notes = xQueueCreate(16, sizeof(note_msg_t));
    xTaskCreatePinnedToCore(audio_task, "audio", 4096, NULL, configMAX_PRIORITIES - 3, NULL, 0);

    ESP_LOGI(TAG, "cfg: threshold=%u full_scale=%u peak_window=%luus mask=%luus echo=%u%%",
             s_cfg.threshold, s_cfg.full_scale,
             (unsigned long)s_cfg.peak_window_us, (unsigned long)s_cfg.mask_us, s_cfg.echo_pct);
    ESP_LOGI(TAG, "8 pads, volume %u. Leave them untouched for 1 s (calibrating).", s_tp.volume);

    calibrate();
    xTaskCreatePinnedToCore(button_task, "button", 3072, NULL, 3, NULL, 0);
    xTaskCreatePinnedToCore(sampler_task, "sampler", 4096, NULL, configMAX_PRIORITIES - 2, NULL, 1);

    uint32_t last_status_ms = 0;
    uint32_t last_samples = 0;
    for (;;) {
        hit_msg_t m;
        if (xQueueReceive(s_hits, &m, pdMS_TO_TICKS(100)) == pdTRUE) {
            printf("HIT pad=%d %s vel=%u peak=%u t=%lums\n",
                   m.pad + 1, voice_def(s_tp.sound[m.pad])->name, m.velocity, m.peak, (unsigned long)m.t_ms);
        }
        uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
        if (now_ms - last_status_ms >= 5000) {
            uint32_t n = s_samples;
            uint32_t per_s = (n - last_samples) * 1000u / (now_ms - last_status_ms);
            last_samples = n;
            last_status_ms = now_ms;
            for (int i = 0; i < NUM_PADS; i++) {
                printf("STATUS pad=%d idle=%.0f rawmax=%u loops/s=%lu xtalk_dropped=%lu\n",
                       i + 1, (double)s_baseline[i], s_raw_max[i], (unsigned long)per_s, (unsigned long)s_dropped);
                s_raw_max[i] = 0;
            }
        }
    }
}
