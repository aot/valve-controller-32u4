# Valve controller (Arduino Micro / ATmega32U4)

## Purpose of this repository

This repository contains PlatformIO firmware for an Arduino Micro (ATmega32U4) clone used as a small valve controller. It documents the intended hardware, the firmware behaviour, how to build and flash the image, the tool versions known to work, and notes for further development.

## Intended hardware

The controller board provides:

- two TTL GPIO inputs from other equipment (default active low);
- three optocoupled MOSFET drivers for solenoid valves (outputs active high: each pin sources current into the optocoupler LED).

### Pneumatics

- Valves 1 and 2 are 3/2 solenoids. The common port of each valve feeds a single-acting pinch-valve cylinder. The normally closed (NC) port connects to high pressure. The normally open (NO) port connects to vacuum.
- Valve 3 is a 2/2 solenoid. When it is open, it drives a vacuum ejector that feeds the NO ports of valves 1 and 2.
- When a channel input is asserted, the matching valve pressurises its cylinder and closes the pinch. When the input deasserts, valve 3 pulses vacuum so the piston retracts. Vacuum then turns off.

Figure 1 shows how the inputs, valves, and pneumatics connect.

```mermaid
flowchart LR
  IN1[Input1] -->|level after polarity| V1[Valve1 3/2]
  IN2[Input2] -->|level after polarity| V2[Valve2 3/2]
  IN1 -->|deactivation edge| V3[Valve3 vacuum pulse]
  IN2 -->|deactivation edge| V3
  V1 --> P1[Pinch cylinder 1]
  V2 --> P2[Pinch cylinder 2]
  V3 --> Ejector[Vacuum ejector]
  Ejector --> NO1[V1 NO port]
  Ejector --> NO2[V2 NO port]
```

**Figure 1.** Hardware block diagram.

### Pin map

| Signal | Pin | Notes |
| --- | --- | --- |
| Input 1 | D2 | `INPUT_PULLUP`, default active low |
| Input 2 | D8 | `INPUT_PULLUP`, default active low |
| Valve 1 | D4 | Active high — sources optocoupler LED |
| Valve 2 | D5 | Active high — sources optocoupler LED |
| Valve 3 | D6 | Active high — sources optocoupler LED (vacuum) |
| V3 return | D7 | Output held low (return for the valve 3 LED) |

Change pins and compile-time defaults in `include/pins.h`. Default vacuum pulse duration is 3000 ms. Default debounce time is 20 ms.

## Firmware functionality

At boot, and until the inputs are stable, all valves remain off. TTL inputs use internal pull-ups. Serial commands can change each input polarity independently and can change the vacuum pulse duration. Those settings are stored in EEPROM.

### Control behaviour

Figure 2 summarises how each input drives the valves. Table 1 lists the same rules.

```mermaid
flowchart TD
  sample[Sample debounced inputs] --> v12[Update Valve1 and Valve2 from levels]
  v12 --> edge{Debounced deassert on Input1 or Input2?}
  edge -->|yes| startVac[Start or restart Valve3 pulse]
  edge -->|no| holdVac{Valve3 pulse active?}
  startVac --> holdVac
  holdVac -->|yes and timer running| v3on[Valve3 ON]
  holdVac -->|timer expired or idle| v3off[Valve3 OFF]
  v3on --> sample
  v3off --> sample
```

**Figure 2.** Control behaviour.

| Condition | Valve 1 | Valve 2 | Valve 3 |
| --- | --- | --- | --- |
| Input 1 asserted | ON | — | — |
| Input 2 asserted | — | ON | — |
| Input 1 or 2 deasserts | — | — | ON for the configured vacuum duration |
| Idle / boot | OFF | OFF | OFF |

**Table 1.** Control behaviour.

- Valves 1 and 2 follow their inputs after debounce and polarity mapping (level-driven).
- Valve 3 starts, or restarts, on a debounced deactivation edge of either input. A second release while vacuum is active extends the pulse from that latest edge.
- While vacuum is active, valves 1 and 2 still follow their inputs. An energised 3/2 valve connects its cylinder to pressure, not to the vacuum NO port.

### State machine

Figure 3 shows the software state machine that implements Table 1.

```mermaid
stateDiagram-v2
  [*] --> Idle
  Idle --> Running: setup complete
  state Running {
    [*] --> Scan
    Scan --> Scan: update V1 and V2 from levels
    Scan --> VacuumPulse: Input1 or Input2 deassert edge
    VacuumPulse --> VacuumPulse: another deassert edge restarts timer
    VacuumPulse --> Scan: timer expired then V3 off
  }
```

**Figure 3.** Firmware state machine.

The control loop samples both inputs, applies polarity, and debounces with `millis` (no blocking delays). Each loop also polls the serial command handler when data are available.

### Serial commands

USB CDC runs at 115200 baud. Send a single letter, then an optional value with no required space (for example `a1`, `v3000`).

| Command | Example | Action |
| --- | --- | --- |
| `h` | `h` | Print help |
| `s` | `s` | Print status (polarities, vacuum duration, asserted flags, valve outputs) |
| `a` | `a0` / `a1` | Set input 1 polarity (`0` active low, `1` active high) |
| `b` | `b0` / `b1` | Set input 2 polarity |
| `v` | `v3000` | Set vacuum pulse duration in ms (clamped to 100–60000) |

Successful `a`, `b`, and `v` writes are stored in EEPROM and survive reset.

## Compile and program

### Set up PlatformIO

1. Install PlatformIO Core or the PlatformIO IDE. See the PlatformIO website: [https://platformio.org](https://platformio.org).
2. Confirm the CLI is available: `pio --version`.
3. Clone this repository and open a shell in the project root.

### Build

```bash
pio run -e micro
```

The build writes `.pio/build/micro/firmware.hex`.

### Upload

1. Connect the Arduino Micro over USB.
2. Note the serial port (for example `COM7` on Windows, or `/dev/ttyACM0` on Linux).
3. Upload:

```bash
pio run -e micro -t upload --upload-port COMx
```

Replace `COMx` with the board port. ATmega32U4 boards use the `avr109` bootloader. If the upload cannot find the board, press reset once after the upload starts, then retry.

### Serial monitor

```bash
pio device monitor -e micro --port COMx
```

## Tested platform and package versions

The firmware was built, flashed, and exercised on hardware with the following stack. Prefer these versions if you need a known-good environment.

| Component | Version |
| --- | --- |
| PlatformIO Core | 6.2.0 |
| Platform `atmelavr` | 5.3.0 |
| Board | `micro` (ATmega32U4, 16 MHz) |
| Framework `framework-arduino-avr` | 5.4.0 |
| Toolchain `toolchain-atmelavr` | 1.70300.191015 (avr-gcc 7.3.0) |
| Uploader `tool-avrdude` | 1.60300.200527 |
| Host tests `native` platform | 1.2.1 |
| Unity (via PlatformIO test runner) | 2.6.1 |

`platformio.ini` pins `platform = atmelavr@5.3.0` for the board environment so PlatformIO resolves the same platform major line used for this work.

## Development

### Layout

| Path | Role |
| --- | --- |
| `platformio.ini` | Board and native test environments |
| `include/pins.h` | Pin map and compile-time defaults |
| `include/config.h` | Configuration struct and pure helpers (polarity, vacuum clamp) |
| `include/valve_sm.h` | State-machine API |
| `include/serial_cli.h` | Serial command handler API |
| `src/main.cpp` | Arduino `setup` / `loop`, GPIO, fail-safe init |
| `src/valve_sm.cpp` | Debounce and valve state machine (host-testable) |
| `src/config.cpp` | AVR EEPROM load and save |
| `src/serial_cli.cpp` | Serial CLI (`h`, `s`, `a`, `b`, `v`) |
| `test/test_valve_sm.cpp` | Unity tests for the state machine and helpers |

### Design notes

- Keep Arduino I/O and EEPROM out of `valve_sm`. The state machine takes logical input levels and a `now_ms` time base so host tests can drive it without hardware.
- Pin assignments and default timings live in `include/pins.h` only.
- Direct pushes to `main` are blocked by a GitHub ruleset. Merge changes through a pull request.

### Host unit tests

Unity tests cover level drive, polarity helpers, debounce, vacuum start/end/restart, and vacuum duration clamping. They do not need the board. A host `gcc`/`g++` must be on `PATH` (for example LLVM MinGW on Windows).

```bash
pio test -e native
```
