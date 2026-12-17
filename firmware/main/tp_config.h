// tp_config.h - settings saved in flash (sound per pad, volume) and the setup-mode flag.
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define TP_PADS 8
#define TP_VOL_MAX 10
#define TP_VOL_DEFAULT 5

typedef struct {
    uint8_t sound[TP_PADS];   // voice index (0..7) played by each pad
    uint8_t volume;           // 1..10
} tp_config_t;

void tp_config_load(tp_config_t *c);          // defaults if nothing saved yet
void tp_config_save(const tp_config_t *c);
bool tp_setup_flag_get(void);
void tp_setup_flag_set(bool on);

#define TP_SLOTS 6
bool tp_slot_load(int slot, uint8_t sound[TP_PADS]);       // false = slot empty
void tp_slot_save(int slot, const uint8_t sound[TP_PADS]);
