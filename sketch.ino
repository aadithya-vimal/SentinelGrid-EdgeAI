#include "config.h"
#include "node.h"
#include "ai.h"
#include "events.h"
#include "alarm.h"
#include "dashboard.h"
#include "display.h"
#include "rgb.h"
#include "encoder.h"
#include "ldr.h"

// ============================================================
// Timing
// ============================================================
static unsigned long lastSensorUpdate   = 0;
static unsigned long lastEventUpdate    = 0;
static unsigned long lastDashboardUpdate = 0;
static unsigned long lastOledUpdate     = 0;
static unsigned long lastLdrUpdate      = 0;

// ============================================================
// Input state
// ============================================================
static bool          manualMode      = false;
static bool          lastBtn2State   = HIGH;
static unsigned long lastBtn2Debounce = 0;
static unsigned long lastSwitchCheck = 0;

// ============================================================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println(F("\n[SYSTEM] ===== SENTINELGRID v2.0 COLD BOOT ====="));
  Serial.flush();

  // --- RGB first (shows white during long init) ---
  Serial.println(F("[SYSTEM] Init RGB LED..."));  Serial.flush();
  initRgb();
  setRgbColor(RGB_WHITE, 80);

  // --- Display ---
  Serial.println(F("[SYSTEM] Init Display...")); Serial.flush();
  setupDisplay();

  // --- Core modules ---
  Serial.println(F("[SYSTEM] Init Nodes..."));   Serial.flush();
  initializeNodes();

  Serial.println(F("[SYSTEM] Init Events..."));  Serial.flush();
  initializeEvents();

  Serial.println(F("[SYSTEM] Init Alarms..."));  Serial.flush();
  initializeAlarms();

  // --- New peripherals ---
  Serial.println(F("[SYSTEM] Init Encoder...")); Serial.flush();
  initEncoder();

  Serial.println(F("[SYSTEM] Init LDR..."));     Serial.flush();
  initLdr();

  // --- Simple digital pins ---
  pinMode(PIN_BTN_PAGE,     INPUT_PULLUP);
  pinMode(PIN_SLIDE_SWITCH, INPUT_PULLUP);

  // --- Boot animations ---
  rgbBootAnimation();
  showOledBootSequence();
  showBootSequence();

  unsigned long now = millis();
  lastSensorUpdate    = now;
  lastEventUpdate     = now;
  lastDashboardUpdate = now;
  lastOledUpdate      = now;
  lastLdrUpdate       = now;
  lastSwitchCheck     = now;

  Serial.println(F("[SYSTEM] SentinelGrid v2.0 ONLINE — Grid Protection Active.")); Serial.flush();
}

// ============================================================
void loop() {
  unsigned long now = millis();

  // ---- 1. Read slide switch (AUTO / MANUAL mode) ----
  if (now - lastSwitchCheck > 250) {
    manualMode    = (digitalRead(PIN_SLIDE_SWITCH) == HIGH);
    lastSwitchCheck = now;
  }

  // ---- 2. Page button (BTN2) ----
  bool btn2 = digitalRead(PIN_BTN_PAGE);
  if (btn2 == LOW && lastBtn2State == HIGH && (now - lastBtn2Debounce > 300)) {
    nextOledPage();
    lastBtn2Debounce = now;
  }
  lastBtn2State = btn2;

  // ---- 3. Rotary encoder (poll direction + press) ----
  updateEncoder();

  // ---- 4. Manual fault injection on encoder press ----
  if (manualMode && wasEncoderPressed()) {
    injectSelectedFault();
    Serial.print(F("[MANUAL] Fault injected: "));
    Serial.println(FAULT_NAMES[getEncoderFaultIndex()]);
    Serial.flush();
  }

  // ---- 5. Alarm update (high-frequency: LEDs + buzzer + RGB) ----
  updateAlarms();

  // ---- 6. LDR day/night update (every 2 s) ----
  if (now - lastLdrUpdate >= 2000) {
    updateLdr();
    lastLdrUpdate = now;
  }

  // ---- 7. Sensor read + Edge AI inference (every 1 s) ----
  if (now - lastSensorUpdate >= UPDATE_INTERVAL) {
    updateNodes();
    runAI();
    monitorStatusChanges();
    lastSensorUpdate = now;
  }

  // ---- 8. Automatic event simulation (every 12 s, AUTO mode only) ----
  if (!manualMode && (now - lastEventUpdate >= EVENT_INTERVAL)) {
    runEventEngine();
    lastEventUpdate = now;
  }
  if (manualMode) {
    // Keep timer alive so it doesn't burst when switching back
    lastEventUpdate = now;
  }

  // ---- 9. Serial dashboard (every 1 s) ----
  if (now - lastDashboardUpdate >= DASHBOARD_INTERVAL) {
    updateDashboard();
    lastDashboardUpdate = now;
  }

  // ---- 10. OLED refresh (every 500 ms) ----
  if (now - lastOledUpdate >= 500) {
    updateOledDisplay();
    lastOledUpdate = now;
  }
}