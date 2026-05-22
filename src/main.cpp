#include <Arduino.h>

// variablees
#define SPEED_PIN 3
#define STATE_PIN 2

// Interrupt Variables
volatile unsigned long lastInterruptTime = 0;
const unsigned long debounceDelay = 200;

//state variables
unsigned int state = 1;
const unsigned int totalStates = 5;

// data variables
byte D1 = 0x00;
byte D2 = 0x00;
byte D3 = 0x00;
int dt = 100;

// ShiftPWM variables
const int ShiftPWM_latchPin = 8;
const bool ShiftPWM_invertOutputs = false;
const bool ShiftPWM_balanceLoad = false;
#include <ShiftPWM.h>

unsigned char maxBrightness = 255;
unsigned char pwmFrequency = 100;
unsigned int numRegisters = 3;
unsigned int numOutputs = numRegisters * 8;

unsigned int brightness = 255;

const int NUM_LEDS = 24;
const int TAIL_LENGTH = 10;  // Length of the comet tail
int cometPosition = 0;
int cometSpeed = 30;  // Delay between moves (lower = faster)

// put function declarations here:
void stateISR();
void setShiftPattern(byte, byte, byte);
void cometEffect();
void fillUp();
void fillDown();
void meWhenISeeU();
void goingCircles();
void fillUpDown();

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);

  pinMode(SPEED_PIN, INPUT);
  pinMode(STATE_PIN, INPUT);

  ShiftPWM.SetAmountOfRegisters(numRegisters);
  ShiftPWM.SetPinGrouping(1);
  ShiftPWM.Start(pwmFrequency, maxBrightness);

  attachInterrupt(digitalPinToInterrupt(STATE_PIN), stateISR, RISING);
}

void loop() {
  // put your main code here, to run repeatedly:
  switch (state) {
    case 1:
      fillUp();

      break;
    case 2:
      fillDown();
      break;
    // case 3:
    //   fillUp();
    //   fillDown();
    //   break;
    case 3:
      goingCircles();
      break;
    case 5:
      meWhenISeeU();
      break;
    case 4:
      cometEffect();
      break;
    default:
      Serial.println("Something went wrong");
      state = 1;
  }
}

// put function definitions here:
void stateISR() {
  unsigned long currentTime = millis();

  // Simple software debounce
  if (currentTime - lastInterruptTime > debounceDelay) {
    state += 1;
    if (state > totalStates) {
      state = 1;
    }
    lastInterruptTime = currentTime;
  }
  Serial.print("State Changed to: ");
  Serial.println(state);
}

void setShiftPattern(byte D1, byte D2, byte D3) {
  // Set all 24 outputs based on the three bytes
  // reversing the bits because of physical layout and data calculated
  D1 = ((D1 & 0x01) << 7) | ((D1 & 0x02) << 5) | ((D1 & 0x04) << 3) | ((D1 & 0x08) << 1) | ((D1 & 0x10) >> 1) | ((D1 & 0x20) >> 3) | ((D1 & 0x40) >> 5) | ((D1 & 0x80) >> 7);
  D2 = ((D2 & 0x01) << 7) | ((D2 & 0x02) << 5) | ((D2 & 0x04) << 3) | ((D2 & 0x08) << 1) | ((D2 & 0x10) >> 1) | ((D2 & 0x20) >> 3) | ((D2 & 0x40) >> 5) | ((D2 & 0x80) >> 7);
  D3 = ((D3 & 0x01) << 7) | ((D3 & 0x02) << 5) | ((D3 & 0x04) << 3) | ((D3 & 0x08) << 1) | ((D3 & 0x10) >> 1) | ((D3 & 0x20) >> 3) | ((D3 & 0x40) >> 5) | ((D3 & 0x80) >> 7);
  for (int i = 0; i < 8; i++) {
    ShiftPWM.SetOne(i, (D1 & (1 << i)) ? brightness : 0);       // First register
    ShiftPWM.SetOne(i + 8, (D2 & (1 << i)) ? brightness : 0);   // Second register
    ShiftPWM.SetOne(i + 16, (D3 & (1 << i)) ? brightness : 0);  // Third register
  }
}

void cometEffect() {
  // Clear all LEDs first
  ShiftPWM.SetAll(0);

  // Calculate brightness for each LED in the tail
  for (int i = 0; i < TAIL_LENGTH; i++) {
    // Calculate which LED position in the circle (with wraparound)
    int ledIndex = (cometPosition - i + NUM_LEDS) % NUM_LEDS;

    // Calculate brightness: head is brightest, tail fades
    // Using exponential fade for more realistic comet tail
    unsigned char brightness = maxBrightness * pow(0.5, i);

    ShiftPWM.SetOne(ledIndex, brightness);
  }

  // Move the comet position forward
  cometPosition = (cometPosition + 1) % NUM_LEDS;

  delay(cometSpeed);
}

void fillUp() {

  D1 = 0x00;
  D2 = 0x08;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x1C;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x3E;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x7F;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0xFF;
  D3 = 0x80;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x01;
  D2 = 0xFF;
  D3 = 0xC0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x03;
  D2 = 0xFF;
  D3 = 0xE0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x07;
  D2 = 0xFF;
  D3 = 0xF0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x0F;
  D2 = 0xFF;
  D3 = 0xF8;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x1F;
  D2 = 0xFF;
  D3 = 0xFC;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x3F;
  D2 = 0xFF;
  D3 = 0xFE;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x7F;
  D2 = 0xFF;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xFF;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  //looping pattern back

  D1 = 0xFF;
  D2 = 0xF7;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xE3;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xC1;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0x80;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0x00;
  D3 = 0x7F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFE;
  D2 = 0x00;
  D3 = 0x3F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFC;
  D2 = 0x00;
  D3 = 0x1F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xF8;
  D2 = 0x00;
  D3 = 0x0F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xF0;
  D2 = 0x00;
  D3 = 0x07;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xE0;
  D2 = 0x00;
  D3 = 0x03;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xC0;
  D2 = 0x00;
  D3 = 0x01;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x80;
  D2 = 0x00;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x00;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);
}

void fillDown() {

  D1 = 0x00;
  D2 = 0x00;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x80;
  D2 = 0x00;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xC0;
  D2 = 0x00;
  D3 = 0x01;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xE0;
  D2 = 0x00;
  D3 = 0x03;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xF0;
  D2 = 0x00;
  D3 = 0x07;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xF8;
  D2 = 0x00;
  D3 = 0x0F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFC;
  D2 = 0x00;
  D3 = 0x1F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFE;
  D2 = 0x00;
  D3 = 0x3F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0x00;
  D3 = 0x7F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0x80;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xC1;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xE3;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xF7;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xFF;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  //looping pattern back


  D1 = 0x7F;
  D2 = 0xFF;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x3F;
  D2 = 0xFF;
  D3 = 0xFE;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x1F;
  D2 = 0xFF;
  D3 = 0xFC;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x0F;
  D2 = 0xFF;
  D3 = 0xF8;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x07;
  D2 = 0xFF;
  D3 = 0xF0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x03;
  D2 = 0xFF;
  D3 = 0xE0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x01;
  D2 = 0xFF;
  D3 = 0xC0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0xFF;
  D3 = 0x80;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x7F;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x3E;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x1C;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x08;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);
}

void meWhenISeeU() {

  unsigned char brightness;
  for (unsigned char i = 25; i <= 75; i += 5) {
    brightness = i;
    ShiftPWM.SetAll(brightness);
    delay(20);
  }
  delay(200);
  for (int i = 75; i <= 255; i += 5) {
    brightness = (unsigned char)i;
    ShiftPWM.SetAll(brightness);
    delay(15);
  }
  for (int i = 255; i >= 25; i -= 5) {
    brightness = (unsigned char)i;
    ShiftPWM.SetAll(brightness);

    delay(20);
  }
  delay(175);
}

void goingCircles() {
  D1 = 0x92;
  D2 = 0x49;
  D3 = 0x24;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x49;
  D2 = 0x24;
  D3 = 0x92;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x24;
  D2 = 0x92;
  D3 = 0x49;
  setShiftPattern(D1, D2, D3);
  delay(dt);
}

void fillUpDown() {
  D1 = 0x00;
  D2 = 0x08;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x1C;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x3E;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x7F;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0xFF;
  D3 = 0x80;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x01;
  D2 = 0xFF;
  D3 = 0xC0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x03;
  D2 = 0xFF;
  D3 = 0xE0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x07;
  D2 = 0xFF;
  D3 = 0xF0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x0F;
  D2 = 0xFF;
  D3 = 0xF8;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x1F;
  D2 = 0xFF;
  D3 = 0xFC;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x3F;
  D2 = 0xFF;
  D3 = 0xFE;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x7F;
  D2 = 0xFF;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xFF;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  //looping pattern back

  D1 = 0xFF;
  D2 = 0xF7;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xE3;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xC1;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0x80;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0x00;
  D3 = 0x7F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFE;
  D2 = 0x00;
  D3 = 0x3F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFC;
  D2 = 0x00;
  D3 = 0x1F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xF8;
  D2 = 0x00;
  D3 = 0x0F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xF0;
  D2 = 0x00;
  D3 = 0x07;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xE0;
  D2 = 0x00;
  D3 = 0x03;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xC0;
  D2 = 0x00;
  D3 = 0x01;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x80;
  D2 = 0x00;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x00;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x80;
  D2 = 0x00;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xC0;
  D2 = 0x00;
  D3 = 0x01;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xE0;
  D2 = 0x00;
  D3 = 0x03;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xF0;
  D2 = 0x00;
  D3 = 0x07;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xF8;
  D2 = 0x00;
  D3 = 0x0F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFC;
  D2 = 0x00;
  D3 = 0x1F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFE;
  D2 = 0x00;
  D3 = 0x3F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0x00;
  D3 = 0x7F;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0x80;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xC1;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xE3;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xF7;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0xFF;
  D2 = 0xFF;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  //looping pattern back


  D1 = 0x7F;
  D2 = 0xFF;
  D3 = 0xFF;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x3F;
  D2 = 0xFF;
  D3 = 0xFE;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x1F;
  D2 = 0xFF;
  D3 = 0xFC;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x0F;
  D2 = 0xFF;
  D3 = 0xF8;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x07;
  D2 = 0xFF;
  D3 = 0xF0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x03;
  D2 = 0xFF;
  D3 = 0xE0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x01;
  D2 = 0xFF;
  D3 = 0xC0;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0xFF;
  D3 = 0x80;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x7F;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x3E;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x1C;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);

  D1 = 0x00;
  D2 = 0x08;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);


  D1 = 0x00;
  D2 = 0x00;
  D3 = 0x00;
  setShiftPattern(D1, D2, D3);
  delay(dt);
}