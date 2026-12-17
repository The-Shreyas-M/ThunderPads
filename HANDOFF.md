# HANDOFF — ThunderPads

## State (2026-12-18)

- **Finished.** 8-pad kit built, flashed and working: 34 synth voices, 8 kits + 6 custom slots, Wi-Fi setup page (D14 switch hold 1 s, AP "ThunderPads", 192.168.4.1), per-pad calibration.
- Pad 6/8 ghost-trigger fixed mechanically by the double-foam pad mounting.
- Published: https://github.com/The-Shreyas-M/ThunderPads (public), release v1.0.0 with `thunderpads_full.bin`.
- Demo: build video https://youtu.be/lTiuPYgelP8 plus 3 Shorts (links in README).

## Next step

None required. Ideas if work resumes are in `TODO.md` → Parking lot.

## Gotchas

- IDF needs `export.ps1` in each PowerShell session; full build takes about 3 min.
- Audio goes into the PAM8403 R input (L input dead).
- Only ADC1 pins plus ADC2 on D27/D13; Wi-Fi is only on in setup mode.
- Hardware results: `tests/BENCH_LOG.md`; open bench checks: `tests/PENDING.md`.
