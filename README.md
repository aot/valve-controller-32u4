# Valve controller (Arduino Micro / ATmega32U4)

PlatformIO firmware for an Arduino Micro clone that reads two TTL GPIO inputs and drives three optocoupled MOSFET solenoid outputs.

## Pneumatics

- **Valves 1 and 2** (3/2): common port to a single-acting pinch-valve cylinder; NC to high pressure; NO to vacuum.
- **Valve 3** (2/2): drives a vacuum ejector feeding the NO ports of valves 1 and 2.
- While an input is asserted, the matching valve pressurizes its cylinder (pinch closed). On deactivation, valve 3 pulses vacuum so the piston retracts, then vacuum turns off.

## Pin map

| Signal | Pin | Notes |
| --- | --- | --- |
| Input 1 | D2 | `INPUT_PULLUP`, default active LOW |
| Input 2 | D3 | `INPUT_PULLUP`, default active LOW |
| Valve 1 | D4 | Active HIGH to MOSFET driver |
| Valve 2 | D5 | Active HIGH to MOSFET driver |
| Valve 3 | D6 | Active HIGH to MOSFET driver (vacuum) |

Change pins and defaults in `include/pins.h`.

## Serial commands (115200)

Single letter, optional value immediately after (no space required).

| Command | Example | Action |
| --- | --- | --- |
| `h` | `h` | Help |
| `s` | `s` | Status |
| `a` | `a0` / `a1` | Input 1 polarity (`0` active low, `1` active high) |
| `b` | `b0` / `b1` | Input 2 polarity |
| `v` | `v3000` | Vacuum pulse duration in ms (clamped 100–60000) |

Successful `a` / `b` / `v` writes are stored in EEPROM.

## Build / flash

```bash
pio run -e micro
pio run -e micro -t upload
pio device monitor -e micro
```

## Tests

Host-side Unity tests for the state machine and config helpers (no hardware required). Needs a host `gcc`/`g++` on `PATH` (e.g. LLVM MinGW on Windows):

```bash
pio test -e native
```
