#include <Adafruit_NeoPixel.h>

// Configuration defines
#define LED_PIN     14    // GPIO pin connected to the NeoPixels
#define LED_COUNT   20   // Number of NeoPixels
#define BRIGHTNESS  127  // 50% brightness (0-255)

// Declare our NeoPixel strip object
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRBW + NEO_KHZ800);

// Animation timing constants (in milliseconds)
const unsigned long ANIM_1_DURATION = 8000;
const unsigned long ANIM_2_DURATION = 4000;
const unsigned long ANIM_3_DURATION = 4000;
const unsigned long ANIM_4_DURATION = 1000;
const unsigned long BLACK_DURATION = 1000;
const unsigned long DEEP_SLEEP_DURATION = 30e6; // microseconds (30 seconds)

// Colors (GRBW format for common RGBW strips)
const uint32_t RED = strip.Color(255, 0, 0, 0);
const uint32_t GREEN = strip.Color(0, 255, 0, 0);
const uint32_t BLUE = strip.Color(0, 0, 255, 0);
const uint32_t WHITE = strip.Color(0, 0, 0, 255);
const uint32_t BLACK_COLOR = strip.Color(0, 0, 0, 0);
const uint32_t ALL_COLORS = strip.Color(255, 255, 255, 255);
const uint32_t STROBE_FREQUENCY = 4;

void setup() {
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.show(); // Initialize all pixels to 'off'
}

void loop() {
  unsigned long cycleStartTime = millis();

  // --- anim_1: Solid Color Sequence ---
  unsigned long anim1Start = millis();
  while (millis() - anim1Start < ANIM_1_DURATION) {
    unsigned long segmentTime = (millis() - anim1Start) % 8000; // Loop within 8 sec

    if (segmentTime < 2000) {
      colorWipe(RED, 0); // Show Red for 2 sec
    } else if (segmentTime < 4000) {
      colorWipe(GREEN, 0); // Show Green for 2 sec
    } else if (segmentTime < 6000) {
      colorWipe(BLUE, 0); // Show Blue for 2 sec
    } else {
      colorWipe(WHITE, 0); // Show White for 2 sec
    }
  }

  showBlack(BLACK_DURATION);

  // --- anim_2: Quick Chase ---
  unsigned long anim2Start = millis();
  while (millis() - anim2Start < ANIM_2_DURATION) {
    theaterChaseRainbow(100); // 100ms delay per chase step
  }

  showBlack(BLACK_DURATION);

  // --- anim_3: Strobe ---
  unsigned long anim3Start = millis();
  while (millis() - anim3Start < ANIM_3_DURATION) {
    strobe(STROBE_FREQUENCY); // Hz
  }

  showBlack(BLACK_DURATION);

  // --- anim_4: Full Flash ---
  colorWipe(ALL_COLORS, 0);
  delay(ANIM_4_DURATION);
  showBlack(0); // Turn off immediately

  // --- Deep Sleep ---
  esp_deep_sleep(DEEP_SLEEP_DURATION);
  // Code never reaches here after deep sleep, as the board resets.
}

// Fill the dots one after the other with a color. If wait time is 0, just sets the color.
void colorWipe(uint32_t color, int wait) {
  for (int i = 0; i < strip.numPixels(); i++) {
    strip.setPixelColor(i, color);
    if (wait > 0) {
      strip.show();
      delay(wait);
    }
  }
  if (wait == 0) {
    strip.show();
  }
}

// Turn all LEDs off for a specified duration.
void showBlack(unsigned long duration) {
  colorWipe(BLACK_COLOR, 0);
  if (duration > 0) {
    delay(duration);
  }
}

// Theater-marquee-style chasing lights. Pass a delay time (in ms) for speed.
void theaterChaseRainbow(uint8_t wait) {
  uint32_t colors[] = {RED, GREEN, BLUE, WHITE};
  int numColors = 4;

  for (int colorIndex = 0; colorIndex < numColors; colorIndex++) {
    for (int b = 0; b < 3; b++) { // 3 cycles of chasing
      strip.clear();
      // 'c' is the starting pixel for this pass
      for (int c = b; c < strip.numPixels(); c += 3) {
        strip.setPixelColor(c, colors[colorIndex]);
      }
      strip.show();
      delay(wait);
    }
  }
}

// Strobe effect at a given frequency (Hz)
void strobe(int freqHz) {
  int delayTime = 1000 / freqHz; // Period in ms
  uint32_t colors[] = {RED, GREEN, BLUE, WHITE};
  int numColors = 4;

  for (int colorIndex = 0; colorIndex < numColors; colorIndex++) {
    colorWipe(colors[colorIndex], 0);
    delay(delayTime / 2); // On time (half period)
    colorWipe(BLACK_COLOR, 0);
    delay(delayTime / 2); // Off time (half period)
  }
}