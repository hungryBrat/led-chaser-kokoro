# kokoro — LED chaser (Arduino Nano + ShiftPWM)

A 24-LED chaser/effects board driven by an Arduino Nano (ATmega328) through three daisy-chained 8-bit shift registers. A momentary button on D2 cycles between visual patterns (fill-up sweep, fill-down sweep, "going circles," comet, breathing fade).

## Build / upload / monitor (PlatformIO)

There is only one env (`nanoatmega328`), so the bare commands are sufficient.

```
pio run                       # compile
pio run -t upload             # compile + flash
pio device monitor            # 9600 baud (set in code, not platformio.ini)
pio run -t clean
```

Reset board after upload if serial doesn't reattach.

## Architecture

**Single-file firmware** in `src/main.cpp` — no headers under `include/` or libraries under `lib/`. Only one external dependency: `ShiftPWM` (elcojacobs fork from GitHub, pinned via `lib_deps` URL, not the registry).

**Control flow:**
- `loop()` is a `switch (state)` dispatcher. `state` is a 1..5 counter incremented by `stateISR` on a rising edge of D2, debounced 200 ms in software.
- Each case calls a pattern function that runs one cycle, then returns; the dispatcher re-enters on the next loop. Pattern functions internally use `delay()`, so a button press during a long sequence will not interrupt the current pattern — the ISR only updates `state`, and the new state takes effect when the current pattern function returns.
- **Case-number ↔ pattern mapping is intentionally non-sequential** (see `loop()` in [src/main.cpp:63-90](src/main.cpp#L63-L90)). The commented-out original case 3 (fillUp+fillDown combo) is preserved as documentation of intent.

**Output stage — the central primitive is `setShiftPattern(D1, D2, D3)`** ([src/main.cpp:108-119](src/main.cpp#L108-L119)). It takes three bytes (one per shift register, 24 bits total) and writes each bit to the corresponding LED via `ShiftPWM.SetOne`. **Each byte is bit-reversed before being unpacked** — this compensates for the physical LED wiring order vs. the shift-register output index order. Do not "fix" this unless the hardware wiring changes.

**Build-time patch** — `extra_scripts = pre:scripts/patch_shiftpwm.py` in [platformio.ini](platformio.ini) rewrites `<WProgram.h>` → `<Arduino.h>` inside the ShiftPWM library's `CShiftMatrixPWM.cpp` before compile. The upstream library still references the pre-1.0 Arduino header which no longer exists; without this patch, the build fails. The patch is idempotent and only runs if the file is present in `.pio/libdeps/`.

## Pinout (Nano)

| Pin | Role |
|---|---|
| D2 | `STATE_PIN` — button input, INT0, rising-edge interrupt for state cycling |
| D3 | `SPEED_PIN` — declared as input; **currently unused in control logic** (aspirational/dead) |
| D8 | `ShiftPWM_latchPin` — latch for the shift register chain |
| D11, D13 | SPI MOSI/SCK — used by ShiftPWM internally (hardcoded in the library) |

`numRegisters = 3` and `NUM_LEDS = 24` must stay in sync — the bit-reversal in `setShiftPattern` assumes exactly 3 bytes.

## Known quirks (don't be surprised by these)

- `SPEED_PIN` is read by `pinMode` but never sampled — it's currently dead code, not a bug to chase.
- `fillUpDown` ([src/main.cpp:509](src/main.cpp#L509)) is declared and defined but not wired into the switch — a draft pattern waiting for a state slot.
- `dt = 100` ms is the global tempo for fill-sweep patterns; not button-adjustable yet.
- `meWhenISeeU` reuses the local `brightness` shadowing the file-scope `brightness` — intentional; the file-scope value is only used by `setShiftPattern`.
- Serial output (`9600 baud`) is debug-only; the firmware functions without a host connected.
