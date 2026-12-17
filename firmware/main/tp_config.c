#include "tp_config.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "drum_synth.h"
#include <stdio.h>

static nvs_handle_t open_nvs(void)
{
    nvs_handle_t h = 0;
    if (nvs_open("tp", NVS_READWRITE, &h) != ESP_OK) h = 0;
    return h;
}

void tp_config_load(tp_config_t *c)
{
    for (int i = 0; i < TP_PADS; i++) c->sound[i] = (uint8_t)i;
    c->volume = TP_VOL_DEFAULT;
    nvs_handle_t h = open_nvs();
    if (!h) return;
    uint8_t s[TP_PADS]; size_t n = sizeof(s);
    if (nvs_get_blob(h, "sound", s, &n) == ESP_OK && n == sizeof(s)) {
        for (int i = 0; i < TP_PADS; i++) if (s[i] < NUM_VOICES) c->sound[i] = s[i];
    }
    uint8_t v;
    if (nvs_get_u8(h, "vol", &v) == ESP_OK && v >= 1 && v <= TP_VOL_MAX) c->volume = v;
    nvs_close(h);
}

void tp_config_save(const tp_config_t *c)
{
    nvs_handle_t h = open_nvs();
    if (!h) return;
    nvs_set_blob(h, "sound", c->sound, TP_PADS);
    nvs_set_u8(h, "vol", c->volume);
    nvs_commit(h);
    nvs_close(h);
}

bool tp_setup_flag_get(void)
{
    nvs_handle_t h = open_nvs();
    if (!h) return false;
    uint8_t v = 0;
    nvs_get_u8(h, "setup", &v);
    nvs_close(h);
    return v != 0;
}

void tp_setup_flag_set(bool on)
{
    nvs_handle_t h = open_nvs();
    if (!h) return;
    nvs_set_u8(h, "setup", on ? 1 : 0);
    nvs_commit(h);
    nvs_close(h);
}

bool tp_slot_load(int slot, uint8_t sound[TP_PADS])
{
    nvs_handle_t h = open_nvs();
    if (!h) return false;
    char key[8]; snprintf(key, sizeof(key), "slot%d", slot);
    uint8_t s[TP_PADS]; size_t n = sizeof(s);
    bool ok = nvs_get_blob(h, key, s, &n) == ESP_OK && n == sizeof(s);
    nvs_close(h);
    if (!ok) return false;
    for (int i = 0; i < TP_PADS; i++) { if (s[i] >= NUM_VOICES) return false; sound[i] = s[i]; }
    return true;
}

void tp_slot_save(int slot, const uint8_t sound[TP_PADS])
{
    nvs_handle_t h = open_nvs();
    if (!h) return;
    char key[8]; snprintf(key, sizeof(key), "slot%d", slot);
    nvs_set_blob(h, key, sound, TP_PADS);
    nvs_commit(h);
    nvs_close(h);
}
