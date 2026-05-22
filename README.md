# kokoro — LED chaser (Arduino Nano + ShiftPWM)

A 24-LED chaser/effects board driven by an Arduino Nano (ATmega328) through three daisy-chained 8-bit shift registers. A momentary button on D2 cycles between visual patterns (center-out sweep, edge-out sweep, "going circles," comet, breathing fade); a potentiometer on A0 scales playback speed in real time.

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
- Each case calls a pattern function that runs one cycle, then returns. Pattern functions sleep via `delayOrAbort(ms, snap)`, which (a) scales `ms` by `speedFactor` so the pot retunes tempo mid-pattern, (b) re-samples the pot every loop iteration, and (c) returns early when the ISR has changed `state`, so button presses respond mid-stride rather than at the end of the sequence.
- **Case-number ↔ pattern mapping is intentionally non-sequential.** Don't "fix" the ordering — it reflects the desired button-press cycle.

**Output stage** — the central primitive is `writePattern(uint32_t)`. It takes a 24-bit logical pattern where bit N maps directly to physical LED N on the daisy-chained shift registers. No bit-reversal is needed; patterns are built in the natural LED-index convention via helpers like `expandFromCenter(center, radius)`.

**Speed control** — `samplePot()` reads A0 and writes `speedFactor` (32..255, with 128 = nominal). CW turns shorten the delay (faster animations); CCW lengthens it. The sample is taken inside `delayOrAbort`, so a knob turn rescales the *remaining* wait — no "wait for the next pattern frame" lag.

**Build-time patch** — `extra_scripts = pre:scripts/patch_shiftpwm.py` in [platformio.ini](platformio.ini) rewrites `<WProgram.h>` → `<Arduino.h>` inside the ShiftPWM library's `CShiftMatrixPWM.cpp` before compile. The upstream library still references the pre-1.0 Arduino header which no longer exists; without this patch, the build fails. The patch is idempotent and only runs if the file is present in `.pio/libdeps/`.

## Pinout (Nano)

| Pin | Role |
|---|---|
| D2 | `STATE_PIN` — button input, INT0, rising-edge interrupt for state cycling |
| A0 | `POT_PIN` — potentiometer wiper, analog input for speed control |
| D8 | `ShiftPWM_latchPin` — latch for the shift register chain |
| D11, D13 | SPI MOSI/SCK — used by ShiftPWM internally (hardcoded in the library) |

`NUM_REGISTERS = 3` derives `NUM_LEDS = NUM_REGISTERS * 8 = 24`; changing `NUM_REGISTERS` cascades through the pattern math automatically.

## Known quirks (don't be surprised by these)

- `SWEEP_DT_MS = 100` ms is the *nominal* tempo for fill-sweep patterns. Effective delay is `SWEEP_DT_MS * speedFactor / 128`, so at full CW the sweep runs ~4× faster than at full CCW.
- `cometEffect` fades the tail via `MAX_BRIGHTNESS >> i` (was `pow(0.5, i)` — kept identical visual at near-zero CPU cost on AVR).
- The ISR is Serial-free; any debug print must happen in `loop()`, not inside `stateISR`.
- Serial output (`9600 baud`) is debug-only; the firmware functions without a host connected.
