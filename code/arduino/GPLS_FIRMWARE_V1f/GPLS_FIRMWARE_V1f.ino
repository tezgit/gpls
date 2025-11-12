// ----- GUiDED PARTICLE LIGHTED SHIP ::: FIRMWARE V.1f ----- TeZ 12 Nov 2025 ----- //
// -------------------------------------------------------------------------------- //

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>
#include <ESPmDNS.h>

// ---------------- Configuration ----------------
#define LED_PIN            14
#define INTERNAL_LED_PIN   8   // Internal NeoPixel pin
#define LED_COUNT          20
#define INTERNAL_LED_COUNT 1   // Just one internal LED
#define BUTTON_PIN         5   // SINGLE button for both wake-up and WiFi config
#define DEFAULT_BRIGHTNESS 127 // Default brightness if not configured

// Access Point credentials
const char* AP_SSID = "GPLS1";
const char* AP_PASSWORD = "particle25";

// ---------------- Globals ----------------
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRBW + NEO_KHZ800);
Adafruit_NeoPixel internalLed(INTERNAL_LED_COUNT, INTERNAL_LED_PIN, NEO_GRB + NEO_KHZ800);
Preferences prefs;
WebServer server(80);

bool wifiEnabled = false;
bool buttonPressed = false;
unsigned long lastButtonTime = 0;
const unsigned long BUTTON_DEBOUNCE_DELAY = 500; // Debounce time in ms
const unsigned long LONG_PRESS_DURATION = 5000;  // 5 seconds for long press

// Button state for polling
int lastButtonState = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long buttonPressStartTime = 0;
bool buttonActive = false;
bool longPressHandled = false;
const unsigned long DEBOUNCE_DELAY = 50;

// Brightness variable (0-255)
uint8_t brightness = DEFAULT_BRIGHTNESS;

// Animation timing constants (in milliseconds)
unsigned long ANIM_1_DURATION = 8000;
unsigned long ANIM_2_DURATION = 4000;
unsigned long ANIM_3_DURATION = 4000;
unsigned long ANIM_4_DURATION = 1000;
unsigned long BLACK_DURATION = 1000;
unsigned long DEEP_SLEEP_DURATION = 10 * 1000000; // REDUCED to 10 seconds for testing
unsigned long STROBE_FREQUENCY = 4;        // Hz

// Colors (GRBW format for common RGBW strips)
const uint32_t RED = strip.Color(255, 0, 0, 0);
const uint32_t GREEN = strip.Color(0, 255, 0, 0);
const uint32_t BLUE = strip.Color(0, 0, 255, 0);
const uint32_t WHITE = strip.Color(0, 0, 0, 255);
const uint32_t BLACK_COLOR = strip.Color(0, 0, 0, 0);
const uint32_t ALL_COLORS = strip.Color(255, 255, 255, 255);

// Animation state variables
unsigned long animStartTime = 0;
int currentAnimation = 0;
bool inBlackPhase = false;
unsigned long blackStartTime = 0;
bool animationsCompleted = false;

// Serial message throttling
unsigned long lastSerialPrint = 0;
const unsigned long SERIAL_PRINT_INTERVAL = 1000; // Only print every 1 second

// ---------------- LED Control Helpers ----------------
void setBrightness(uint8_t newBrightness) {
    brightness = newBrightness;
    strip.setBrightness(brightness);
    internalLed.setBrightness(brightness);
    // Re-apply current colors to update brightness
    strip.show();
    internalLed.show();
}

void showInternalLED(uint8_t r, uint8_t g, uint8_t b) {
  internalLed.clear();
  internalLed.setPixelColor(0, internalLed.Color(r, g, b));
  internalLed.show();
}

void showIndicator(uint8_t r, uint8_t g, uint8_t b) {
  strip.clear();
  if (LED_COUNT > 0) strip.setPixelColor(0, strip.Color(r, g, b));
  strip.show();
}

// ---------------- Fade Effect ----------------
void fadeToSleep() {
  Serial.println("[Sleep] Starting fade-out effect...");
  
  // Set all LEDs to blue at current brightness
  colorWipe(BLUE, 0);
  showInternalLED(0, 0, 255);
  
  // Fade out over 3 seconds (3000ms)
  const unsigned long FADE_DURATION = 3000;
  const int FADE_STEPS = 50; // Number of steps for smooth fade
  const unsigned long STEP_DELAY = FADE_DURATION / FADE_STEPS;
  
  uint8_t startBrightness = brightness;
  
  for (int i = FADE_STEPS; i >= 0; i--) {
    // Calculate current brightness level (from startBrightness to 0)
    uint8_t currentBrightness = map(i, 0, FADE_STEPS, 0, startBrightness);
    
    // Apply the fading brightness
    strip.setBrightness(currentBrightness);
    internalLed.setBrightness(currentBrightness);
    
    // Keep the blue color but with decreasing brightness
    colorWipe(BLUE, 0);
    showInternalLED(0, 0, 255);
    
    delay(STEP_DELAY);
  }
  
  // Ensure everything is off
  strip.setBrightness(0);
  internalLed.setBrightness(0);
  colorWipe(BLACK_COLOR, 0);
  showInternalLED(0, 0, 0);
  
  // Restore the original brightness setting for when we wake up
  strip.setBrightness(brightness);
  internalLed.setBrightness(brightness);
  
  Serial.println("[Sleep] Fade-out complete");
}

// ---------------- Button Handling (Polling) ----------------
void checkButton() {
  // Read the button state
  int reading = digitalRead(BUTTON_PIN);
  
  // Check if button state changed (due to noise or pressing)
  if (reading != lastButtonState) {
    // Reset the debouncing timer
    lastDebounceTime = millis();
  }
  
  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
    // Whatever the reading is at, it's been there for longer than the debounce delay
    
    // If the button state has changed:
    if (reading != buttonState) {
      buttonState = reading;
      
      // Button pressed (LOW)
      if (buttonState == LOW) {
        if (!buttonActive) {
          buttonActive = true;
          buttonPressStartTime = millis();
          longPressHandled = false;
          Serial.println("[Button] Press started - hold for 5 seconds to sleep");
        }
      } 
      // Button released (HIGH)
      else {
        if (buttonActive) {
          buttonActive = false;
          unsigned long pressDuration = millis() - buttonPressStartTime;
          
          // If it was a short press (and long press wasn't triggered), handle normal function
          if (pressDuration < LONG_PRESS_DURATION && !longPressHandled) {
            // Check if enough time has passed since last valid press
            if (millis() - lastButtonTime > BUTTON_DEBOUNCE_DELAY) {
              buttonPressed = true;
              lastButtonTime = millis();
              Serial.println("[Button] Short press detected!");
            } else {
              Serial.println("[Button] Short press ignored - too soon");
            }
          }
        }
      }
    }
  }
  
  // Check for long press while button is held down
  if (buttonActive && !longPressHandled) {
    unsigned long pressDuration = millis() - buttonPressStartTime;
    if (pressDuration >= LONG_PRESS_DURATION) {
      longPressHandled = true;
      Serial.println("[Button] LONG PRESS DETECTED! Entering sleep mode...");
      
      // Visual feedback for long press
      showIndicator(255, 255, 0); // Yellow on main strip
      showInternalLED(255, 255, 0); // Yellow on internal LED
      
      // Brief delay to show yellow confirmation
      delay(500);
      
      // Enter sleep with fade effect
      enterManualSleep();
    }
  }
  
  // Save the reading for next time
  lastButtonState = reading;
}

// ---------------- Sleep Functions ----------------
void enterManualSleep() {
  Serial.println("\n[Sleep] Manual sleep initiated by long press");
  Serial.println("[Sleep] Starting fade-out sequence...");
  Serial.println("[Sleep] Press button to wake up and restart");
  Serial.flush();

  // Perform the fade-out effect
  fadeToSleep();

  // Configure deep sleep with button wakeup ONLY (no timer)
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  
  // Use the single button pin for deep sleep wakeup
  esp_deep_sleep_enable_gpio_wakeup(1 << BUTTON_PIN, ESP_GPIO_WAKEUP_GPIO_LOW);

  Serial.printf("[Sleep] Deep sleep configured with button (GPIO %d) wakeup\n", BUTTON_PIN);
  Serial.println("[Sleep] Entering deep sleep now...");
  delay(500); // Give time to see final message

  // Enter deep sleep - board will reset after wakeup
  esp_deep_sleep_start();
}

// ---------------- Animation Functions ----------------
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

// ---------------- Non-blocking Animation Loop ----------------
void runAnimations() {
  unsigned long currentTime = millis();
  
  // Handle black phase between animations
  if (inBlackPhase) {
    if (currentTime - blackStartTime >= BLACK_DURATION) {
      inBlackPhase = false;
      currentAnimation++;
      if (currentAnimation > 3) {
       // All animations completed, prepare for deep sleep
        animationsCompleted = true;
        Serial.println("\n[Anim] ALL ANIMATIONS COMPLETED!");
        Serial.printf("[Anim] Entering deep sleep for %lu seconds\n", DEEP_SLEEP_DURATION / 1000000);
        Serial.println("[Anim] Press button to wake and restart animations");
        Serial.flush();

        // Turn off all LEDs
        colorWipe(BLACK_COLOR, 0);
        showInternalLED(0, 0, 0);

        // ESP32-C6 DEEP SLEEP WITH GPIO WAKEUP - USING SINGLE BUTTON
        esp_sleep_enable_timer_wakeup(DEEP_SLEEP_DURATION);

        // Use the single button pin for deep sleep wakeup
        esp_deep_sleep_enable_gpio_wakeup(1 << BUTTON_PIN, ESP_GPIO_WAKEUP_GPIO_LOW);

        Serial.printf("[Sleep] Deep sleep configured with button (GPIO %d) wakeup\n", BUTTON_PIN);
        delay(1000); // Give time to see message

        // Enter deep sleep - board will reset after wakeup
        esp_deep_sleep_start();

        // Code never reaches here after deep sleep
        return;
      }
      animStartTime = currentTime;
      Serial.printf("[Anim] Starting animation %d\n", currentAnimation + 1);
    } else {
      // Keep LEDs off during black phase
      colorWipe(BLACK_COLOR, 0);
    }
    return;
  }

  // Run the current animation
  switch(currentAnimation) {
    case 0: // Animation 1: Solid Color Sequence
      if (currentTime - animStartTime >= ANIM_1_DURATION) {
        Serial.println("[Anim] Animation 1 completed");
        startBlackPhase();
        return;
      }
      {
        unsigned long segmentTime = (currentTime - animStartTime) % 8000;
        if (segmentTime < 2000) {
          colorWipe(RED, 0);
        } else if (segmentTime < 4000) {
          colorWipe(GREEN, 0);
        } else if (segmentTime < 6000) {
          colorWipe(BLUE, 0);
        } else {
          colorWipe(WHITE, 0);
        }
      }
      break;

    case 1: // Animation 2: Quick Chase
      if (currentTime - animStartTime >= ANIM_2_DURATION) {
        Serial.println("[Anim] Animation 2 completed");
        startBlackPhase();
        return;
      }
      nonBlockingTheaterChase(currentTime - animStartTime);
      break;

    case 2: // Animation 3: Strobe
      if (currentTime - animStartTime >= ANIM_3_DURATION) {
        Serial.println("[Anim] Animation 3 completed");
        startBlackPhase();
        return;
      }
      nonBlockingStrobe(currentTime - animStartTime);
      break;

    case 3: // Animation 4: Full Flash
      if (currentTime - animStartTime >= ANIM_4_DURATION) {
        Serial.println("[Anim] Animation 4 completed");
        startBlackPhase();
        return;
      }
      colorWipe(ALL_COLORS, 0);
      break;
  }
  
  // Throttle serial messages to avoid flooding
  if (currentTime - lastSerialPrint >= SERIAL_PRINT_INTERVAL) {
    lastSerialPrint = currentTime;
    Serial.printf("[Anim] Running animation %d - Progress: %lu/%lu ms\n", 
                  currentAnimation + 1, 
                  currentTime - animStartTime, 
                  getCurrentAnimationDuration());
  }
}

unsigned long getCurrentAnimationDuration() {
  switch(currentAnimation) {
    case 0: return ANIM_1_DURATION;
    case 1: return ANIM_2_DURATION;
    case 2: return ANIM_3_DURATION;
    case 3: return ANIM_4_DURATION;
    default: return 0;
  }
}

void startBlackPhase() {
  inBlackPhase = true;
  blackStartTime = millis();
  colorWipe(BLACK_COLOR, 0);
  Serial.println("[Anim] Starting black phase");
}

// Non-blocking version of theaterChaseRainbow
void nonBlockingTheaterChase(unsigned long elapsedTime) {
  static unsigned long lastUpdate = 0;
  static int colorIndex = 0;
  static int chaseStep = 0;
  static int cycleStep = 0;
  
  uint32_t colors[] = {RED, GREEN, BLUE, WHITE};
  int numColors = 4;
  
  // Update every 100ms for the chase effect
  if (elapsedTime - lastUpdate >= 100) {
    lastUpdate = elapsedTime;
    
    strip.clear();
    // 'c' is the starting pixel for this pass
    for (int c = chaseStep; c < strip.numPixels(); c += 3) {
      strip.setPixelColor(c, colors[colorIndex]);
    }
    strip.show();
    
    chaseStep++;
    if (chaseStep >= 3) {
      chaseStep = 0;
      cycleStep++;
      if (cycleStep >= 3) {
        cycleStep = 0;
        colorIndex++;
        if (colorIndex >= numColors) {
          colorIndex = 0;
        }
      }
    }
  }
}

// Non-blocking version of strobe
void nonBlockingStrobe(unsigned long elapsedTime) {
  static unsigned long lastStrobeTime = 0;
  static int strobeState = 0;
  static int colorIndex = 0;
  
  int strobePeriod = 1000 / STROBE_FREQUENCY; // Total period in ms
  int halfPeriod = strobePeriod / 2;
  
  uint32_t colors[] = {RED, GREEN, BLUE, WHITE};
  int numColors = 4;
  
  if (elapsedTime - lastStrobeTime >= halfPeriod) {
    lastStrobeTime = elapsedTime;
    
    if (strobeState == 0) {
      // LED on with current color
      colorWipe(colors[colorIndex], 0);
      strobeState = 1;
    } else {
      // LED off
      colorWipe(BLACK_COLOR, 0);
      strobeState = 0;
      colorIndex++;
      if (colorIndex >= numColors) {
        colorIndex = 0;
      }
    }
  }
}

// ---------------- Wi-Fi / Web ----------------
void startWiFiAP() {
  Serial.println("[WiFi] Button pressed – activating AP...");
  showIndicator(255, 0, 0); // Red: starting AP on main strip
  showInternalLED(255, 0, 0); // Red: starting AP on internal LED
  
  // Stop any existing WiFi
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  delay(100);
  
  WiFi.mode(WIFI_AP);
  
  // Set up the AP with a fixed IP and enable DNS for hostname access
  IPAddress local_IP(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  
  WiFi.softAPConfig(local_IP, gateway, subnet);
  bool success = WiFi.softAP(AP_SSID, AP_PASSWORD);
  
  // Set hostname for easier access
  WiFi.setHostname("gpls");
  
  delay(1000);

  if (success) {
    IPAddress ip = WiFi.softAPIP();
    Serial.printf("[WiFi] AP active! SSID: %s  Password: %s  IP: %s\n",
                  AP_SSID, AP_PASSWORD, ip.toString().c_str());
    
    // Start mDNS responder
    if (!MDNS.begin("gpls")) {
      Serial.println("[WiFi] Error setting up mDNS responder!");
    } else {
      Serial.println("[WiFi] mDNS responder started - access via: http://gpls.local");
      MDNS.addService("http", "tcp", 80);
    }
    
    showIndicator(0, 0, 255); // Blue: AP active on main strip
    showInternalLED(0, 0, 255); // Blue: AP active on internal LED

    // --- Web server routes ---
    server.on("/", []() {
      String page = "<html><head><title>GPLS Config</title>"
                    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                    "<style>"
                    "body { font-family: Arial, sans-serif; background: #000; color: #0f0; margin: 20px; }"
                    "input[type='number'] { width: 120px; padding: 5px; margin: 5px; }"
                    "input[type='submit'] { padding: 10px 20px; background: #0f0; color: #000; border: none; border-radius: 5px; cursor: pointer; }"
                    ".param { margin: 10px 0; }"
                    "</style></head>"
                    "<body>"
                    "<h2>GPLS Configuration Portal</h2>"
                    "<form action='/save' method='get'>"
                    
                    "<div class='param'>Animation 1 Duration (ms): <input type='number' name='a1' value='" + String(ANIM_1_DURATION) + "' min='1000' max='60000'></div>"
                    "<div class='param'>Animation 2 Duration (ms): <input type='number' name='a2' value='" + String(ANIM_2_DURATION) + "' min='1000' max='60000'></div>"
                    "<div class='param'>Animation 3 Duration (ms): <input type='number' name='a3' value='" + String(ANIM_3_DURATION) + "' min='1000' max='60000'></div>"
                    "<div class='param'>Animation 4 Duration (ms): <input type='number' name='a4' value='" + String(ANIM_4_DURATION) + "' min='100' max='10000'></div>"
                    "<div class='param'>Black Phase Duration (ms): <input type='number' name='black' value='" + String(BLACK_DURATION) + "' min='100' max='10000'></div>"
                    "<div class='param'>Sleep Duration (seconds): <input type='number' name='sleep' value='" + String(DEEP_SLEEP_DURATION / 1000000) + "' min='5' max='3600'></div>"
                    "<div class='param'>Strobe Frequency (Hz): <input type='number' name='strobe' value='" + String(STROBE_FREQUENCY) + "' min='1' max='20'></div>"
                    "<div class='param'>Brightness (0-255): <input type='number' name='brightness' value='" + String(brightness) + "' min='0' max='255'></div>"
                    
                    "<br><input type='submit' value='Save & Restart'>"
                    "</form>"
                    "<hr><p>Press the button again to exit configuration mode.</p>"
                    "<p>Access via: http://gpls.local or http://" + WiFi.softAPIP().toString() + "</p>"
                    "</body></html>";
      server.send(200, "text/html", page);
    });

    server.on("/save", []() {
      if (server.hasArg("a1")) ANIM_1_DURATION = server.arg("a1").toInt();
      if (server.hasArg("a2")) ANIM_2_DURATION = server.arg("a2").toInt();
      if (server.hasArg("a3")) ANIM_3_DURATION = server.arg("a3").toInt();
      if (server.hasArg("a4")) ANIM_4_DURATION = server.arg("a4").toInt();
      if (server.hasArg("black")) BLACK_DURATION = server.arg("black").toInt();
      if (server.hasArg("sleep")) DEEP_SLEEP_DURATION = server.arg("sleep").toInt() * 1000000; // Convert to microseconds
      if (server.hasArg("strobe")) STROBE_FREQUENCY = server.arg("strobe").toInt();
      if (server.hasArg("brightness")) {
        uint8_t newBrightness = server.arg("brightness").toInt();
        setBrightness(newBrightness);
      }
      
      prefs.begin("anim", false);
      prefs.putULong("anim1", ANIM_1_DURATION);
      prefs.putULong("anim2", ANIM_2_DURATION);
      prefs.putULong("anim3", ANIM_3_DURATION);
      prefs.putULong("anim4", ANIM_4_DURATION);
      prefs.putULong("black", BLACK_DURATION);
      prefs.putULong("sleep", DEEP_SLEEP_DURATION);
      prefs.putULong("strobe", STROBE_FREQUENCY);
      prefs.putUChar("brightness", brightness); // Save brightness as unsigned char (0-255)
      prefs.end();
      
      Serial.printf("[Web] Values saved: A1=%lums, A2=%lums, A3=%lums, A4=%lums, Black=%lums, Sleep=%lu seconds, Strobe=%luHz, Brightness=%u\n", 
                    ANIM_1_DURATION, ANIM_2_DURATION, ANIM_3_DURATION, ANIM_4_DURATION, 
                    BLACK_DURATION, DEEP_SLEEP_DURATION / 1000000, STROBE_FREQUENCY, brightness);
      
      String page = "<html><head><meta http-equiv='refresh' content='3;url=/'></head>"
                    "<body style='font-family:sans-serif;background:#000;color:#0f0;'>"
                    "<h2>Settings Saved!</h2>"
                    "<p>Restarting animations in 3 seconds...</p>"
                    "<p><a href='/'>Back to config</a></p></body></html>";
      server.send(200, "text/html", page);
      
      delay(1000);
      stopWiFi();
    });

    server.begin();
    Serial.println("[Web] Configuration portal ready!");
  } else {
    Serial.println("[WiFi] Failed to start AP!");
    showIndicator(255, 255, 0); // Yellow: error on main strip
    showInternalLED(255, 255, 0); // Yellow: error on internal LED
  }
}

void stopWiFi() {
  Serial.println("[WiFi] Stopping Access Point...");
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  MDNS.end();
  wifiEnabled = false;
  showIndicator(0, 0, 0); // LED off on main strip
  showInternalLED(0, 0, 0); // LED off on internal LED
  
  // Reset animation state when exiting WiFi mode
  currentAnimation = 0;
  animStartTime = millis();
  inBlackPhase = false;
  animationsCompleted = false;
  Serial.println("[WiFi] AP stopped – restarting animations.");
  Serial.println("[Anim] Starting animation 1: Solid Color Sequence");
}

// ---------------- setup() ----------------
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- GPLS LED Animation Controller ---");
  
  // Check wakeup cause - ESP32-C6 SPECIFIC
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  
  Serial.printf("[System] Wakeup reason: %d\n", wakeup_reason);
  
  switch(wakeup_reason) {
    case ESP_SLEEP_WAKEUP_TIMER:
      Serial.println("[System] Woke up from deep sleep by TIMER");
      break;
    case ESP_SLEEP_WAKEUP_GPIO:
      Serial.println("[System] Woke up from deep sleep by GPIO (BUTTON)");
      // CHANGED: Don't start WiFi, just restart animations
      break;
    case ESP_SLEEP_WAKEUP_EXT0:
      Serial.println("[System] Woke up from deep sleep by EXT0");
      break;
    case ESP_SLEEP_WAKEUP_EXT1:
      Serial.println("[System] Woke up from deep sleep by EXT1");
      break;
    case ESP_SLEEP_WAKEUP_UNDEFINED:
    default:
      Serial.println("[System] Board started normally (not from deep sleep)");
      break;
  }

  strip.begin();
  internalLed.begin();
  
  // Load saved preferences including brightness
  prefs.begin("anim", false);
  ANIM_1_DURATION = prefs.getULong("anim1", 8000);
  ANIM_2_DURATION = prefs.getULong("anim2", 4000);
  ANIM_3_DURATION = prefs.getULong("anim3", 4000);
  ANIM_4_DURATION = prefs.getULong("anim4", 1000);
  BLACK_DURATION = prefs.getULong("black", 1000);
  DEEP_SLEEP_DURATION = prefs.getULong("sleep", 10000000); // 10 seconds in microseconds for testing
  STROBE_FREQUENCY = prefs.getULong("strobe", 4);
  brightness = prefs.getUChar("brightness", DEFAULT_BRIGHTNESS); // Load saved brightness
  prefs.end();

  // Apply the loaded brightness
  setBrightness(brightness);
  
  strip.show();
  internalLed.show();
  
  // showIndicator(0, 255, 0); // Green: boot complete on main strip
  showInternalLED(0, 255, 0); // Green: boot complete on internal LED

  // Set up the single button - SIMPLE POLLING, NO INTERRUPTS
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Serial.printf("[System] Animation durations: A1=%lums, A2=%lums, A3=%lums, A4=%lums\n", 
                ANIM_1_DURATION, ANIM_2_DURATION, ANIM_3_DURATION, ANIM_4_DURATION);
  Serial.printf("[System] Other parameters: Black=%lums, Sleep=%lu seconds, Strobe=%luHz, Brightness=%u\n", 
                BLACK_DURATION, DEEP_SLEEP_DURATION / 1000000, STROBE_FREQUENCY, brightness);
  
  // Initialize animation state regardless of wakeup reason
  currentAnimation = 0;
  animStartTime = millis();
  inBlackPhase = false;
  animationsCompleted = false;
  Serial.println("[Anim] Starting animation 1: Solid Color Sequence");
  
  delay(1000);
  showIndicator(0, 0, 0); // Turn off indicator on main strip
  showInternalLED(0, 0, 0); // Turn off internal LED
}

// ---------------- loop() ----------------
void loop() {
  // Check button state on every loop (polling)
  checkButton();
  
  // Handle short button presses (WiFi toggle)
  if (buttonPressed) {
    buttonPressed = false;
    
    wifiEnabled = !wifiEnabled;
    if (wifiEnabled) {
      Serial.println("[Button] Starting WiFi AP mode");
      startWiFiAP();
    } else {
      Serial.println("[Button] Stopping WiFi AP mode");
      stopWiFi();
    }
  }

  if (wifiEnabled) {
    server.handleClient();
    // MDNS.update() is not needed in ESP32 - it's handled automatically
  } else {
    runAnimations();
  }
}