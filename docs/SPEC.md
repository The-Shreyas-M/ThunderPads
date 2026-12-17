# SPEC — ThunderPads

Living document. Always the current truth; history is in `DECISIONS.md` and git.

## 1. Summary
An 8-pad electronic drum kit on a classic ESP32. Each pad is a 27 mm piezo disc; the firmware measures how hard each hit is (velocity 1-127) and plays a drum sound through a PAM8403 amplifier and speaker with low latency. Personal project, built from parts already bought.

## 2. The 2-minute demo
Plug the kit into USB. Tap each of the 8 pads, soft and hard. Each tap makes a drum sound that is louder for a harder hit, with no noticeable delay, no sound from neighbouring pads, and no double sounds from one hit.

## 3. Requirements

| Id | Requirement (testable) | Priority | Done when |
|---|---|---|---|
| R1 | One pad on a breadboard with the documented front end (1 MΩ, 2.2 kΩ, 3.3 V zener) | Must | wiring table followed, bench checks pass |
| R2 | Each hit prints one serial line with a velocity 1-127 | Must | soft tap gives low vel, hard hit gives high vel, seen on serial |
| R3 | All 8 pads read (6 on ADC1, 2 on ADC2), no mux | Must | each pad prints hits with its own number |
| R4 | Crosstalk rejection: a hit on one pad does not trigger its neighbours | Must | bench test with all pads on one surface |
| R5 | Double-trigger rejection: one stick hit gives exactly one report | Must | 20 hard hits give 20 reports |
| R6 | Drum sound out of the PAM8403 and speaker, louder for higher velocity | Must | audible, velocity audible |
| R7 | Hit-to-sound latency 10 ms or less | Should | measured (phone slow-motion or logic of timestamps) |
| R8 | Per-pad threshold/gain tuning | Should | constants per pad in one table |
| R9 | MIDI over USB/BLE, Wi-Fi, display, presets | Later | not in v1 |

## 4. Non-goals
- No cloud, no phone app. Wi-Fi is used only in setup mode (play mode keeps it off so ADC2 works).
- No MIDI in v1 (the classic ESP32 has no native USB; BLE-MIDI is a later option).
- No custom PCB, no enclosure design in v1.
- No sample library playback from flash in v1 (synthesised sounds only).

## 5. Users and flows
One player. Power on: three LED blinks, then the pads are live. Hits print on serial in Sprint 1-3, make sound from Sprint 4.

## 6. Architecture and stack
- ESP-IDF v5.5.5, C, target `esp32`.
- `firmware/components/pad_core`: pure C hit detection (baseline, threshold, peak window, lockout, velocity). Host-tested on the PC.
- `firmware/main`: ADC sampler task pinned to core 1 (tight loop), print/sound task on core 0.
- Sound (Sprint 4): synthesised drum voices, DAC1 (D25) output into PAM8403.

## 7. Data and interfaces
Serial 115200 8N1. Lines: `HIT pad=<n> vel=<1-127> peak=<counts> t=<ms>ms` and `STATUS pad=<n> idle=<counts> rawmax=<counts> loops/s=<n>` every 5 s.

## 8. Hardware
Classic ESP32 DevKit V1 (30-pin). 8 piezo discs (about 27 mm). Per pad: 1 MΩ, 2.2 kΩ, 3.3 V zener (`BZX55C3V3`/`1N4728A`). PAM8403 amp module, speaker, 470 µF and 10 µF capacitors. No analog mux. Pin map and circuit: `docs/WIRING.md`.

## 9. Constraints
Personal project, free models allowed for tier-0 tasks. Parts already bought, no new purchases without asking. Prototype quality, host tests plus bench checks. Do not commit or push unless asked.

## 10. Milestones
| Version | Contains | Owner checks |
|---|---|---|
| v0.1 (Sprint 1) | one pad, serial hits with velocity | bench list in `tests/PENDING.md` |
| v0.2 (Sprint 2) | 8 pads | all pads print |
| v0.3 (Sprint 3) | crosstalk + double-trigger rejection | hit tests |
| v1.0 | sound out | demo in section 2 |

## 11. Assumptions
- Board is a 30-pin DevKit V1 (from the pinout picture the owner sent); confirmed at bench item 1.
- ESP-IDF over Arduino (installed, preferred for new work).
- Pads 7-8 on ADC2 pins; works because Wi-Fi is off.
- Start values: threshold 80 counts, full scale 3500, peak window 3 ms, lockout 40 ms. All to be tuned on the bench.
- Sampler uses one-shot ADC reads. If the loop rate is too low (bench item 6) switch to continuous DMA ADC for ADC1.

## 12. Open questions
- Do you have the small 8 Ω speaker, or only the 4 Ω 10 W one? (Sprint 4)
- Does the PAM8403 module show L R G / + - labels as expected? (Sprint 4)
