# Toolchain — ThunderPads

| Tool | Version | Install command | Why this project needs it | Added |
|---|---|---|---|---|
| ESP-IDF | v5.5.5 (already installed) | n/a, existing install; per shell: `. $env:USERPROFILE\esp\esp-idf\export.ps1` | firmware build, target esp32 | 2026-12-06 |
| esptool | 4.12.0 (inside the IDF Python env, run as `python -m esptool` after export) | n/a | flashing the .bin | 2026-12-06 |
| gcc (MinGW-w64, WinLibs) | already on PATH | n/a | host test of pad_core | 2026-12-06 |
| Serial monitor | `python -m serial.tools.miniterm` (pyserial, in the IDF env) | n/a | read serial log | 2026-12-06 |
