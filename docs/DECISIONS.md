# DECISIONS — ThunderPads

One line each, newest first: `date — decision or change — why`.

- 2026-12-06 — Pads 7-10 on ADC2 pins (D27, D13, D14, D4); the BOM's "8 usable ADC1 pins" is not true for the 30-pin devkit (only 6 broken out), and no mux was bought — Wi-Fi stays off so ADC2 works.
- 2026-12-06 — D25 (DAC1) reserved as audio out; sound via PAM8403 + speaker — owner's choice.
- 2026-12-06 — ESP-IDF v5.5.5 over Arduino — installed, preferred for new work.
- 2026-12-06 — Sampler = tight loop on core 1 with idle watchdog for CPU1 off — lowest latency for one-shot ADC.
- 2026-12-06 — Project started from /new-project:iot-hardware interview — see SPEC.
