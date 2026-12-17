# HANDOFF — ThunderPads

Keep under 60 lines. Replace old content; git keeps the history.

## Start line (owner pastes this to run a sprint unattended)

```
/goal Every task in the current sprint of TODO.md is ticked with evidence and the sprint's Done-when checks pass in shown output, or a CHECKPOINT or BLOCKED entry for the owner is at the top of HANDOFF.md. Stop after 40 turns.
```

**Open a new session for every sprint, on Sonnet or Opus (not the top model).** A long session re-reads itself every turn and is the biggest cost.

If `/goal` is not available: type `/sprint` (this repo's own skill — works in cloud sessions too).

## State (2026-12-06)

- Sprint: 1 · Last finished task: T4 (software). T5 = owner bench list
- Builds: yes (`firmware/build/thunderpads.bin`, no warnings) · Tests: host pass · Flashed: no

## Next step

Owner solders wires on the piezo, then does the numbered bench list in `tests/PENDING.md` and pastes the results. Then: log them in `tests/BENCH_LOG.md`, tune `pad_default_cfg()` in `firmware/components/pad_core/pad_core.c` from the numbers, and start Sprint 2 (10 pads, ADC2 for pads 7-10).

## Blocked / waiting on owner

- Bench list items 1-8 (hardware, owner only).

## Gotchas found so far

- IDF needs `export.ps1` in each PowerShell session; the full build takes about 3 min.
- BOM says 8 usable ADC1 pins; the 30-pin devkit only exposes 6 (see `docs/DECISIONS.md`).
- The sampler task busy-loops on core 1; idle watchdog for CPU1 is off in `sdkconfig.defaults`.

## Update 2026-12-08
- Pad 1 works on D34. Firmware now has envelope + echo-ratio double-trigger rejection and a synth kick on D25 (owner asked for sound early).
- Next: owner wires PAM8403 (docs/WIRING.md section 6) and tests fast tabla-style strokes; then 8 pads (D34 D35 D32 D33 VP VN D27 D13): ADC2 support, per-pad calibration, crosstalk rejection.
- Open with owner: set SPEC to 8 pads; add Wi-Fi sound-assignment setup mode (later sprint).

## Update 2026-12-09
- Decision: 8 pads, one-side wiring (WIRING.md section 5). Spec updated.
- Next: owner wires pads+amp; then Sprint 2 firmware (8 PADS entries, ADC2 on D27/D13, per-pad calibration, crosstalk rejection).

## Update 2026-12-10
- Built, host-tested, NOT flashed: 34 voices (acoustic, 808, 909, retro, tabla, Indian percussion), 8 kits + 6 custom slots, neumorphic setup page (embedded firmware/main/setup_page.html), setup mode on D14 switch, per-pad calibration, soft-clip + low-pass output, strongest-pad window against ghost hits.
- Owner flashes tomorrow and tests: sounds, velocity, pad 6 vs 8 ghosting, distortion at volume 5, setup page on phone, slots.
- Audio goes into the module's R input (L input dead).
