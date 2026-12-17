# ThunderPads

An 8-pad electronic drum kit on a classic ESP32. Each pad is a cheap piezo disc. The firmware measures how hard you hit it (velocity 1-127) and plays a synthesised drum sound through a small amplifier and speaker. Sounds are assigned to pads from your phone over Wi-Fi.

> Full build video: https://youtu.be/lTiuPYgelP8 · Shorts: [build](https://youtube.com/shorts/k4oR2Tx4PlE) · [no ghosting](https://youtube.com/shorts/JaxNYvjhTs8) · [Wi-Fi setup](https://youtube.com/shorts/pQC-rPfFe3Q)

## What it does

- 8 velocity-sensitive pads, no multiplexer (6 on ADC1, 2 on ADC2).
- 34 built-in synthesised sounds: acoustic kit, 808, 909, retro chip, tabla, dholak, conga, bongo and more. No samples, so there is nothing to load.
- Hit detection tuned for fast playing (tabla-speed rolls): peak window, double-trigger rejection, echo rule, per-pad calibration at boot.
- Crosstalk guard: if neighbouring pads shake, only the strongest hit plays.
- Setup mode: hold a switch for 1 second, join the `ThunderPads` Wi-Fi network, open `192.168.4.1`, pick a kit or choose a sound for each pad, set the volume, and save. Eight preset kits and six custom slots are stored in flash. In play mode Wi-Fi is off.
- Output: 22 050 Hz DAC audio with a soft clipper and a low-pass filter to tame the 8-bit DAC.

## Parts

| Part | Count |
|---|---|
| ESP32 DevKit V1 (classic ESP32, 30 pin) | 1 |
| Piezo disc, about 27 mm | 8 |
| 1 MΩ resistor (bleeder) | 8 |
| 2.2 kΩ resistor (series) | 8 |
| 3.3 V zener diode (BZX55C3V3 or 1N4728A) | 8 |
| PAM8403 amplifier module | 1 |
| 4 Ω speaker, up to 10 W | 1 |
| 470 µF and 10 µF capacitors | 1 each |
| Tactile switch (setup mode) | 1 |

## Pin map

| Pad / function | ESP32 pin |
|---|---|
| Pad 1 | D34 |
| Pad 2 | D35 |
| Pad 3 | D32 |
| Pad 4 | D33 |
| Pad 5 | VP (GPIO36) |
| Pad 6 | VN (GPIO39) |
| Pad 7 | D27 (ADC2) |
| Pad 8 | D13 (ADC2) |
| Audio out (DAC1) | D25 |
| Setup switch to GND | D14 |

Each pad has the same front end: piezo across a 1 MΩ resistor, then a 2.2 kΩ series resistor to the GPIO, with a 3.3 V zener from the GPIO to ground. Full circuit, build notes (pads on cardboard with foam isolation), and the amplifier wiring are in [docs/WIRING.md](docs/WIRING.md). Images: [docs/layout_8pad.png](docs/layout_8pad.png), [docs/pad_schematic.svg](docs/pad_schematic.svg).

Amplifier note: audio goes from D25 through the 10 µF capacitor into the amp's **R** input in this build, because the L input on the module used here was dead. Either input works on a good module.

## Download and flash

No build needed: download `thunderpads_full.bin` from the [latest release](https://github.com/The-Shreyas-M/ThunderPads/releases/latest) and flash it (replace `COM4` with your port):

```sh
python -m esptool --chip esp32 -p COM4 -b 460800 write_flash 0x0 thunderpads_full.bin
```

## Build from source

Needs [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) v5.5.x.

```powershell
. $env:USERPROFILE\esp\esp-idf\export.ps1
cd firmware
idf.py build
idf.py merge-bin -o thunderpads_full.bin
cd build
python -m esptool --chip esp32 -p COM4 -b 460800 write_flash 0x0 thunderpads_full.bin
```

Change `COM4` to your port. On Linux or macOS use `source ~/esp/esp-idf/export.sh` and a port like `/dev/ttyUSB0`.

Serial output (115200 baud) prints one `HIT pad=<n> vel=<1-127>` line per hit and a status line every 5 seconds.

## Tests

The hit-detection and synth code are plain C and are tested on the PC:

```sh
sh tests/host/run.sh
```

Checks that need the real board are listed in [tests/PENDING.md](tests/PENDING.md), with results in [tests/BENCH_LOG.md](tests/BENCH_LOG.md).

## Layout

| Path | What |
|---|---|
| `firmware/components/pad_core` | Hit detection: baseline, threshold, peak window, mask, echo rule, velocity |
| `firmware/components/drum_synth` | 34 synthesised voices and the mixer |
| `firmware/main` | ADC sampler, audio output, setup mode (Wi-Fi AP, web page, flash storage) |
| `docs` | Spec, wiring, schematic, decisions |
| `tests/host` | PC tests |

## Status

| Part | State |
|---|---|
| Hit detection, synth | host-tested |
| 8 pads, sounds, setup mode, kits | works on the board |
| Hit-to-sound latency | not measured yet |
| Pad crosstalk | fixed by the double-foam pad mounting |

## License

No license file has been added yet, so all rights are reserved by default. Ask before reusing the code.
