# TODO — ThunderPads

Rules: top to bottom. Every task cites an R-id and has a check. Tick with one line of evidence.
Tags: `[oc]` free model via opencode, `[me]` orchestrator, `[tool]` orchestrator with own tool. See `docs/WORKFLOW.md`.

## Sprint 1 — one pad prints hits with velocity  ← current (software done, waiting on bench)

- [x] T1 [me] (R1) Wiring table + schematic using the printed labels — evidence: `docs/WIRING.md`, `docs/pad_schematic.svg`
- [x] T2 [me] (R2) `pad_core` hit detection + host test — evidence: `sh tests/host/run.sh` → "RESULT: all passed"
- [x] T3 [me] (R2) Firmware: boot log, LED blinks, ADC read of D34, HIT/STATUS lines — evidence: `idf.py build` ok, `thunderpads.bin` 0x2acd0 bytes, no warnings
- [x] T4 [me] (R2) Single flashable image — evidence: `firmware/build/thunderpads_full.bin` (flash at offset 0x0)
- [ ] T5 [tool] (R1, R2) Bench list in `tests/PENDING.md` — owner solders wires, wires one pad, flashes, reports

**Done when:** bench list items 1-8 pass (owner reports in `tests/BENCH_LOG.md`).

## Sprint 2 — all 10 pads
Add pads 2-10 (ADC2 one-shot for 7-10), measure loop rate, per-pad config table.

## Later milestones
- Sprint 3: crosstalk and double-trigger rejection tuning with real pads.
- Sprint 4: DAC drum synth through PAM8403.

## Parking lot
- BLE-MIDI, USB-MIDI via a second board
