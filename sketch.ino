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
void printScenarioMenu() {
  Serial.println();
  Serial.println(F("=========================================================================="));
  Serial.println(F("  [ MANUAL SCENARIO SIMULATOR MENU ]"));
  Serial.println(F("  Press keys in the Serial Monitor terminal to trigger grid scenarios:"));
  Serial.println(F("  ------------------------------------------------------------------------"));
  Serial.println(F("   [1] -> Trigger GRID STORM (Simulate signal degradation & packet loss)"));
  Serial.println(F("   [2] -> Trigger PEAK LOAD SURGE (Simulate high current draw)"));
  Serial.println(F("   [3] -> Trigger VOLTAGE SAG (Simulate low voltage across nodes)"));
  Serial.println(F("   [4] -> Trigger POWER THEFT (Simulate theft on a random virtual node)"));
  Serial.println(F("   [5] -> Trigger CABINET TAMPER (Simulate enclosure breach)"));
  Serial.println(F("   [6] -> Trigger LINK OUTAGE (Simulate mesh node communications offline)"));
  Serial.println(F("   [7] -> Trigger GLOBAL RECOVERY (Restore virtual nodes to normal status)"));
  Serial.println(F("   [e] -> Trigger random grid event engine action"));
  Serial.println(F("   [h] -> Print this Scenario Simulator Menu again"));
  Serial.println(F("=========================================================================="));
  Serial.println();
  Serial.flush();
}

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

  // --- Init Events ---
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
  printScenarioMenu();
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

  // ---- 8. Manual event & scenario simulation (keys '1'-'7', 'e', 'h') ----
  if (Serial.available() > 0) {
    char ch = Serial.read();
    if (ch == 'e' || ch == 'E') {
      runEventEngine();
      Serial.println(F("\n>>> [MANUAL TRIGGER] Fired Random Grid Event! <<<"));
      Serial.flush();
    } else if (ch >= '1' && ch <= '7') {
      int id = ch - '0';
      triggerScenario(id);
      Serial.print(F("\n>>> [MANUAL SCENARIO TRIGGERED] Activated Scenario ID: ")); Serial.println(id);
      Serial.flush();
    } else if (ch == 'h' || ch == 'H' || ch == 'm' || ch == 'M') {
      printScenarioMenu();
    }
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