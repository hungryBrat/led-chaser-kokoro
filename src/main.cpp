#include <Arduino.h>

// ---------- pins ----------
#define SPEED_PIN 3  // reserved for future tempo control (currently unused)
#define STATE_PIN 2  // button, INT0, RISING

// ---------- state machine ----------
const uint8_t  TOTAL_STATES   = 5;
const unsigned long DEBOUNCE_MS = 200;
volatile uint8_t state = 1;  // uint8_t reads are atomic on AVR
volatile unsigned long lastInterruptTime = 0;

// ---------- ShiftPWM config (must precede the include) ----------
const int  ShiftPWM_latchPin      = 8;
const bool ShiftPWM_invertOutputs = false;
const bool ShiftPWM_balanceLoad   = false;
#include <ShiftPWM.h>

const uint8_t  MAX_BRIGHTNESS = 255;
const uint8_t  PWM_FREQUENCY  = 100;
const uint8_t  NUM_REGISTERS  = 3;
const uint8_t  NUM_LEDS       = NUM_REGISTERS * 8;   // 24
const uint8_t  CENTER_LED     = NUM_LEDS / 2;        // 12 — ring center for fill sweep
const uint16_t SWEEP_DT_MS    = 100;

uint8_t brightness = MAX_BRIGHTNESS;

// ---------- forward decls ----------
void stateISR();
bool delayOrAbort(uint16_t ms, uint8_t initialState);
void writePattern(uint32_t pattern);
uint32_t expandFromCenter(uint8_t center, uint8_t radius);
void fillSweep(uint8_t center);
void cometEffect();
void meWhenISeeU();
void goingCircles();

void setup() {
  Serial.begin(9600);
  pinMode(SPEED_PIN, INPUT);
  pinMode(STATE_PIN, INPUT);

  ShiftPWM.SetAmountOfRegisters(NUM_REGISTERS);
  ShiftPWM.SetPinGrouping(1);
  ShiftPWM.Start(PWM_FREQUENCY, MAX_BRIGHTNESS);

  attachInterrupt(digitalPinToInterrupt(STATE_PIN), stateISR, RISING);
}

void loop() {
  // Case-number ↔ pattern mapping is intentionally non-sequential
  switch (state) {
    case 1: fillSweep(CENTER_LED); break;  // expand/contract from ring center
    case 2: fillSweep(0);          break;  // expand/contract from ring edge (wraps)
    case 3: goingCircles();        break;
    case 4: cometEffect();         break;
    case 5: meWhenISeeU();         break;
    default:
      Serial.println(F("Bad state"));
      state = 1;
  }
}

// ---------- ISR ----------
void stateISR() {
  unsigned long now = millis();
  if (now - lastInterruptTime > DEBOUNCE_MS) {
    state = (state % TOTAL_STATES) + 1;
    lastInterruptTime = now;
  }
}

// ---------- helpers ----------

// Blocks for milliseconds 'ms', but returns true early if `state` differs from the snapshot.
// Lets long pattern sequences abort mid-stride when the user cycles state.
bool delayOrAbort(uint16_t ms, uint8_t initialState) {
  unsigned long start = millis();
  while ((unsigned long)(millis() - start) < ms) {
    if (state != initialState) return true;
  }
  return false;
}

// Writes a 24-bit logical pattern: bit N → physical LED N (output N).
void writePattern(uint32_t pattern) {
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    ShiftPWM.SetOne(i, (pattern & (1UL << i)) ? brightness : 0);
  }
}

// Builds a mask of `2*radius + 1` LEDs centered on `center`, wrapping the ring.
uint32_t expandFromCenter(uint8_t center, uint8_t radius) {
  uint32_t mask = 0;
  for (int16_t d = -(int16_t)radius; d <= (int16_t)radius; d++) {
    uint8_t led = ((int16_t)center + d + NUM_LEDS) % NUM_LEDS;
    mask |= (1UL << led);
  }
  return mask;
}

// ---------- patterns ----------

// Symmetric radial sweep: light expands from `center` to fill the ring,
// then the lit region contracts back from `center`.
void fillSweep(uint8_t center) {
  uint8_t snap = state;
  for (uint8_t r = 0; r <= NUM_LEDS / 2; r++) {
    writePattern(expandFromCenter(center, r));
    if (delayOrAbort(SWEEP_DT_MS, snap)) return;
  }
  for (uint8_t r = 0; r <= NUM_LEDS / 2; r++) {
    writePattern(~expandFromCenter(center, r) & 0x00FFFFFFUL);
    if (delayOrAbort(SWEEP_DT_MS, snap)) return;
  }
}

void cometEffect() {
  static uint8_t   pos          = 0;
  const  uint8_t   TAIL_LENGTH  = 15;
  const  uint16_t  COMET_DT_MS  = 30;

  ShiftPWM.SetAll(0);
  for (uint8_t i = 0; i < TAIL_LENGTH; i++) {
    uint8_t led = (pos + NUM_LEDS - i) % NUM_LEDS;
    ShiftPWM.SetOne(led, MAX_BRIGHTNESS >> i);  // halving fade — was pow(0.5, i)
  }
  pos = (pos + 1) % NUM_LEDS;
  delayOrAbort(COMET_DT_MS, state);
}

// Asymmetric breathing: ramp 25→75, hold, ramp 75→255, ramp 255→25, hold.
void meWhenISeeU() {
  uint8_t snap = state;
  for (uint8_t b = 25; b <= 75; b += 5) {
    ShiftPWM.SetAll(b);
    if (delayOrAbort(20, snap)) return;
  }
  if (delayOrAbort(200, snap)) return;
  for (uint16_t b = 75; b <= 255; b += 5) {
    ShiftPWM.SetAll((uint8_t)b);
    if (delayOrAbort(15, snap)) return;
  }
  for (int16_t b = 255; b >= 25; b -= 5) {
    ShiftPWM.SetAll((uint8_t)b);
    if (delayOrAbort(20, snap)) return;
  }
  delayOrAbort(75, snap);
}

// Three-phase rotation: every 3rd LED lit, offset advances each call.
void goingCircles() {
  static uint8_t offset = 0;
  uint8_t  snap = state;
  uint32_t mask = 0;
  for (uint8_t i = offset; i < NUM_LEDS; i += 3) mask |= (1UL << i);
  writePattern(mask);
  offset = (offset + 1) % 3;
  delayOrAbort(SWEEP_DT_MS, snap);
}
