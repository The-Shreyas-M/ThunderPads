# WIRING — ThunderPads

Board: classic ESP32 DevKit V1 (30-pin, ESP-WROOM-32). Pin names below are the labels printed on the board edge (`D34`, `VP`, `GND`...). The number after `D` is the GPIO number. **Unconfirmed until the bench list item 1 is done** (the board's printed labels and pin count are checked there).

Schematic of one pad: `docs/pad_schematic.svg` (open it in a browser).

## 1. Parts per pad (all from Shopping list v2)

| Part | Printed / visible marking | Count | What it does |
|---|---|---|---|
| Piezo disc, about 27 mm | brass disc, red + black wire (after you solder them) | 1 | the sensor |
| Resistor 1 MΩ | bands: brown, black, green, gold (5-band: brown black black yellow brown) | 1 | bleeder: lets the charge drain so the signal returns to zero |
| Resistor 2.2 kΩ | bands: red, red, red, gold (5-band: red red black brown brown) | 1 | series: limits the current into the pin |
| Zener diode 3.3 V | `BZX55C3V3` or `1N4728A` (or `1N5226B`) on the glass body, one **black band** at one end | 1 | clamp: stops node B going above about 3.3 V |

Read the resistors with the multimeter (20k and 2000k ranges) if the bands are hard to tell apart: 2.2 kΩ reads about 2.2, 1 MΩ reads about 1000 on the 2000k range.

**Read the diode print before using it:** it must say `3V3` / `4728A` / `5226B`. A 1N4148 looks the same (red glass, black band) but does NOT clamp.

**The zener band is the cathode.** The band end goes to the signal side (node B), the plain end goes to GND. The wrong way round it acts as a normal diode and the pad reads about 0.6 V maximum.

## 2. Nodes (what is joined to what)

| Node | Connected together |
|---|---|
| **A** | piezo red wire, one leg of the 1 MΩ, one leg of the 2.2 kΩ |
| **B** | other leg of the 2.2 kΩ, zener **band** end, ESP32 **D34** |
| **GND** | piezo black wire, other leg of the 1 MΩ, zener plain end, ESP32 **GND** |

Wiring table (Sprint 1, pad 1):

| # | From | To | Check before power |
|---|---|---|---|
| 1 | piezo red wire | node A | |
| 2 | 1 MΩ leg 1 | node A | |
| 3 | 1 MΩ leg 2 | GND | multimeter A to GND reads about 1 MΩ (piezo in parallel can make it read lower while it settles) |
| 4 | 2.2 kΩ leg 1 | node A | |
| 5 | 2.2 kΩ leg 2 | node B | multimeter A to B reads about 2.2 kΩ |
| 6 | zener **band** end | node B | |
| 7 | zener plain end | GND | meter on diode test, red probe on GND, black on B: reads about 0.6-0.7 V (forward). Swap probes: OL |
| 8 | piezo black wire | GND | |
| 9 | node B | ESP32 **D34** (left side, 4th pin from the top, under VP and VN) | |
| 10 | GND | ESP32 **GND** (left side, second from the bottom, next to VIN) | continuity beep between ESP32 GND and piezo black |

Nothing goes to 3V3 or VIN in Sprint 1. USB powers the board.

## 3. Breadboard layout (mini breadboard, USB unplugged while wiring)

Use two free columns and the GND rail. Rows a-e of one column are joined together.

```
        column 10 (node A)          column 14 (node B)
   a    piezo red (clip/jumper)     jumper -> ESP32 D34
   b    1 MΩ leg 1 ───────────┐     zener BAND end
   c    2.2 kΩ leg 1 ─────────┼──── 2.2 kΩ leg 2   (spans columns 10 to 14)
   d                          │
   GND rail (blue -):  1 MΩ leg 2,  zener plain end,  piezo black,  jumper -> ESP32 GND
```

Keep the zener and the 2.2 kΩ close to the ESP32 end of the wiring, the piezo can be on a long wire (up to about 1 m is fine).

## 4. Soldering wires onto the piezo (you said this is next)

- Use thin flexible wire, red and black, about 20-30 cm.
- One wire goes on the brass rim, one on the ceramic centre (thin silver coat: under 2 s at about 300 C or it peels). Either colour on either side works; keep it the same on all pads.
- Tape a strain relief: a loop of wire stuck to the back so a pull never reaches the solder joint.
- Do not push bare stranded ends into a breadboard; see 4b.
- Which wire is which does not matter for the circuit. If the readings look weak, swap red and black and compare (bench list).

## 4b. Building it so taps do not break it

Picture: `docs/build_view.png`.

- Only the disc and its two wires are on the pad. Resistors and zener stay on the breadboard, which is never tapped, so their legs are bent once and never flex.
- Stick the disc's flat face (no solder on it) UNDER a stiff plate; put a soft layer on top of the plate. Foam under the plate's edges, gap around the disc. Foam, card and tape are household items, not on the parts list.
- Strain relief: tape each wire to the plate about 2 cm from the disc, with a little slack before the tape.
- Breadboard end: solder each stranded wire to one male header pin (or 3 cm of the single-core wire), cover the joint with tape.
- Crosstalk: every pad gets its own plate and foam, with a gap between neighbours. The rest is done in software (Sprint 3).

## 4c. Final build: 8 pads on cardboard (layout: `docs/layout_8pad.png`)

Each pad is its own little stack, bottom to top:

1. soft polyester foam (damping)
2. a cut piece of the stiff plastic wire-cover strip
3. the black HVAC foam
4. the piezo, ceramic face down on the foam

- Tape, don't glue: tape only the foam/strip edges and the piezo rim, never across the middle of the disc.
- Test: press one pad; the neighbour must not move. Keep at least 2 cm between stacks.
- Pads can go on the top, sides and front of the box. Every pad keeps its own stack, whatever face it is on.
- Do not stick pads on a bare box lid (it rings like a drum skin). Put them on a stiff layer (2-3 cardboard layers) or on the box walls.
- Each pad sends out only two wires: signal (the junction with 2.2 kOhm + zener band) and ground. Leave slack and tape both to the box so a bump never pulls on a joint.
- Ground: join all 8 pad ground wires at one point (bare wire or one breadboard rail), then ONE wire to the ESP32 GND pin.
- Signal wires go straight to the labelled pins (table below); keep them away from the speaker and power wires.
- Speaker on its own surface, not on the pad base.
- Pad 6 (VN) was seen triggering pad 8 (D13). Keep their wires apart; if it continues, swap the two GPIO wires to find out whether the cause is the pad or the pin.

## 5. The 8-pad pin plan (one side of the board only)

Decision: **8 pads**, no mux. Every connection below is on the ESP32 side labelled (from the USB end upward) `VIN, GND, D13, D12, D14, D27, D26, D25, D33, D32, D35, D34, VN, VP, EN`. Nothing is wired to the other side. Pads 7-8 are on ADC2 pins; that is fine because Wi-Fi stays off.

**Pin table, in the order the pins sit on the board (USB end at the bottom):**

| Board label | Goes to | Note |
|---|---|---|
| EN | nothing | reset pin, do not use |
| VP | **Pad 5** output | input-only |
| VN | **Pad 6** output | input-only |
| D34 | **Pad 1** output | input-only (already tested) |
| D35 | **Pad 2** output | input-only |
| D32 | **Pad 3** output | |
| D33 | **Pad 4** output | |
| D25 | audio: 10 uF + leg | to amp (section 6) |
| D26 | nothing | spare |
| D27 | **Pad 7** output | ADC2 |
| D14 | **Setup switch** (later) | tactile switch between D14 and GND; hold 1 s = setup mode (section 8) |
| D12 | nothing | boot-strapping pin, leave empty |
| D13 | **Pad 8** output | ADC2 |
| GND | ground rail | all pad GND wires + amp GND (see below) |
| VIN | amp + (5V) | |

"Pad output" = the junction with 2.2 kOhm + zener band + the GPIO wire (no piezo wire).

**Ground:** the GND pin on this side is one hole. Put a jumper from it to a breadboard rail, then connect all 8 pad GND wires (piezo black + 1 MOhm + zener plain end) and the amp ground wires to that rail.

Reserved: D25 audio (DAC1). Avoided: D0, D2, D12, D15 (boot pins), D6-D11 (flash), D1/D3 (serial). D4 is on the other side, so it is not used.

Meter check per pad before connecting: output to red-wire junction about 2.2 kOhm; red-wire junction to black-wire junction about 1 MOhm; output to GND about 1 MOhm; none reads 0 ohm.

## 6. Sound output: PAM8403 + speaker (USB unplugged while wiring)

Labels read from the owner's module (CA-8403, photo 2026-12-08). Input end, left to right with text upright: `L`, ground symbol, `R`, then `+` `-` marked `5V`. Output end `L OUT R`: left pair = left speaker.

| # | From | To |
|---|---|---|
| 1 | ESP32 **VIN** (bottom pin, this side) | module **+** (5V) |
| 2 | ground rail (from ESP32 **GND**, next pin up from VIN) | module **-** (5V) |
| 3 | 470 uF capacitor | across module + and -: striped (short) leg to **-** |
| 4 | ESP32 **D25** | 10 uF, unstriped (+) leg |
| 5 | 10 uF striped (-) leg | module input **R** (this module has a dead L input) |
| 6 | ground rail | module input **ground** (middle pin) |
| 7 | module input **L** | nothing: leave it empty |
| 8 | speaker, both wires | the two output pins on the **L** side (never to GND) |

If the module has a volume knob start at minimum. If the board resets on loud hits, the 4 Ω speaker is drawing too much from USB: turn it down.

## 7. Known risks

- The zener also conducts when the piezo swings negative (about -0.7 V at node B; the 2.2 kΩ limits the current to a few mA even for a -20 V spike). The ESP32 ADC pin is only rated to about -0.3 V, so this is outside the datasheet. It is the standard hobby circuit and fine for a prototype. A Schottky diode (about -0.3 V) would be gentler, but none was bought; revisit only if a pad misbehaves after many hits.
- Never power the PAM8403 from a GPIO.

## 8. Setup mode (sounds per pad, over Wi-Fi)

- Normal start = play mode: Wi-Fi off, all 8 pads read.
- Hold a switch between **D14 and GND** for 1 s (or touch a jumper there): the board restarts into setup mode, blue LED on.
- On a phone join the open Wi-Fi **ThunderPads**, open **http://192.168.4.1**.
- Pick a kit (Acoustic, 808, 909, Retro chip, Tabla, Dholak, Electro mix, Latin) or set each pad's sound, set volume 1-10, press **Save & start playing**. The board restarts into play mode.
- 6 custom slots: set the pads, press **Store**, then the slot number. Tap a slot later to load it.
- To leave setup without saving, hold the switch for 1 s again.
- Setup mode cannot play (ADC2 and Wi-Fi do not mix): pads are read only in play mode.
