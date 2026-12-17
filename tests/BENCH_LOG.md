# BENCH LOG — results from the real board

Newest first. One entry per bench session: date, item numbers from `PENDING.md`, what was seen.

## 2026-12-08 - pad 1 breadboard, photo review (not powered)
- Owner soldered wires on all pads (red on ceramic centre, black on brass rim). Multimeter on a pad shows positive and negative voltage when pressed/hit, peaks a bit above 3 V (where measured: not recorded).
- Seen in photo: 1 M (brown-black-green-gold) and 2.2 k (5-band) correct; zener band on the node B side; node A and GND rows correct.
- To fix: black wire looks detached from the brass solder blob; red and black stranded ends are not in breadboard holes; confirm zener marking is 3V3 and not 4148; confirm zener top leg is in its hole; no jumpers to D34/GND yet.

- 2026-12-08: owner reports 8 piezos soldered and showing voltage on a multimeter (not yet tested on the ESP32).

## 2026-12-08 - first flash (pad 1 on D34)
- Board: ESP32-D0WD-V3 rev 3.1, 4 MB flash, CP210x on COM4. 30-pin labels read from photo: VIN GND D13 D12 D14 D27 D26 D25 D33 D32 D35 D34 VN VP EN (one side).
- Flashed thunderpads_full.bin at 0x0 (owner asked); hash verified. Boots; 3 STATUS lines: idle=0, rawmax 0-35, loops/s about 22400, no HITs. No taps tested yet.
- Photo review: pad circuit rows, resistor values and zener direction look right. OPEN: from the camera angle the ESP32 jumpers appear one pin low (signal in VN instead of D34, ground in D13 instead of GND). Could be parallax; owner to confirm by continuity. Zener print still unconfirmed.

## 2026-12-08 - pad 1 tap test: WORKS (bare disc, ceramic side up, finger taps)
- First 60 s capture: rawmax 0 (nothing registered). Second 60 s capture: hits register on D34, so the wiring is correct; the earlier photo doubt about the jumpers was wrong.
- idle 0-10, loops/s about 22400. Strong taps peak about 2000-2700 raw, largest 3583 (vel 127); never reached 4095.
- PROBLEM: double triggers. Most strong hits are followed 50-250 ms later by a weak one (peak 80-450, mostly under 25% of the hit). 40 ms lockout is too short for this. Owner did not report tap count or timing, so echo vs. real soft tap is inferred.

## 2026-12-08 - new hit detection + kick on D25 flashed
- Host tests 15/15 pass; build clean; flashed to COM4, boots, idle=0, no false hits in 12 s untouched.
- NOT yet checked on hardware: double triggers gone, fast strokes counted, sound from speaker, latency (estimate about 11 ms, not measured).

## 2026-12-09 8-pad firmware flashed
- Built and flashed to COM4: 8 pads (D34 D35 D32 D33 VP VN D27 D13), 8 voices (kick, snare, tom-low, tom-high, hat-closed, hat-open, clap, rim), neighbour guard (12 ms / 60 %). Host tests pass. NOT yet checked on hardware: each pad number, ADC2 pads, sound, crosstalk.

## 2026-12-09 speaker
- No sound from module L input (static only); a plain A-B-C-D tone test on D25 was audible via the R input. Module L input is dead or badly soldered: audio goes into R. Normal 8-pad firmware reflashed (AUDIO_TEST 0). Drum sounds and 3 pads firing together still to be checked.
- Reflashed normal 8-pad kit to COM4 after replug (port had dropped).

## 2026-12-13 flashed v2 (34 voices, kits, setup mode, calibration) to COM4. Not yet hardware-checked: see tests/PENDING.md.
