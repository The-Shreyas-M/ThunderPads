# PENDING — hardware checks owed

Status words: **built** = compiles. **host-tested** = PC test passes. **works** = seen on the real board. Nothing below is "works" yet.

## Sprint 1 bench list (do in order, report each result)

Needs: ESP32 DevKit, micro-USB data cable (a charge-only cable shows no port), 1 piezo with wires, 1 MΩ, 2.2 kΩ, zener, breadboard, multimeter.

1. **Board check, USB unplugged.** Read the silkscreen on the board edge. Report: are the left-side labels `EN VP VN D34 D35 D32 D33 D25 D26 D27 D14 D12 D13 GND VIN` and the right-side `D23 D22 TX0 RX0 D21 D19 D18 D5 TX2 RX2 D4 D2 D15 GND 3V3`? Also the text on the silver module can (`ESP32-WROOM-32`?). If it differs, stop and tell me.
2. **Plug the board in alone (no pad wired).** Windows Device Manager → Ports: report the COM number and the name (CP210x or CH340).
3. **Flash.** From `firmware/build` run: `python -m esptool --chip esp32 -p COMx -b 460800 write_flash 0x0 thunderpads_full.bin` (replace COMx). If it says "Connecting......" and fails: hold the BOOT button on the board while it connects. Report the last 5 lines.
4. **Serial log.** Open a serial monitor at 115200 (`python -m serial.tools.miniterm COMx 115200`). Press EN. Report: the boot lines, 3 blinks of the blue LED, then "ThunderPads Sprint 1 boot. 1 pad(s) configured". With no pad wired, report the `STATUS` line (idle, rawmax, loops/s). Expect idle near 0 and rawmax small, because pin D34 floats; random HIT lines here are expected and not a fault.
5. **Wire the pad (USB unplugged)** exactly as `docs/WIRING.md` section 2 table, rows 1-10. Before power, do the multimeter checks in the right column of that table. Report any that do not match.
6. **Idle with the pad wired.** Plug in, do not touch the pad. Report two STATUS lines: `idle=`, `rawmax=`, and `loops/s=`. Good: no HIT lines while untouched, idle under about 100, loops/s above 5000. If random hits appear, tell me the idle and rawmax numbers.
7. **Hit tests.** Put the piezo disc on a table, brass side up (or taped to a pad). Tap with a finger: report the HIT line for a soft tap, a medium tap, a hard stick hit (3 each). Good: vel rises with force, one HIT per tap, 1-127 range used.
8. **Polarity.** Swap the red and black piezo wires at the breadboard and repeat 3 medium taps. Report which way gives the larger `peak=` numbers (I'll record it and keep that way).

Reply with the numbered results. Anything marked "works" in the repo only after you report them here.

- [ ] Setup mode: D14 to GND 1 s -> LED on, join `ThunderPads`, page loads at 192.168.4.1, Save restarts into play mode, sounds changed.
- [ ] Custom slots: Store then tap slot number; reload after reboot.
- [ ] 34 sounds: listen to each; note ones that sound wrong (tabla, 808 hat, dholak).
- [ ] Velocity: soft vs hard taps clearly differ; distortion at volume 5 and 10.
- [ ] Pad 6 vs pad 8 ghosting after the new mounting.
