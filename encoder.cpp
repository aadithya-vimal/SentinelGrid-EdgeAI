#include "encoder.h"
#include "config.h"
#include "node.h"
#include "events.h"

// ---- Fault menu ----
const char* FAULT_NAMES[FAULT_COUNT] = {
  "NORMAL",
  "POWER THEFT",
  "ILLEGAL TAP",
  "OVERLOAD",
  "OVERHEAT",
  "CABINET TAMPER",
  "BATTERY FAILURE",
  "COMM FAILURE",
  "SENSOR FAIL",
  "MESH FAILURE",
  "NODE RECOVERY"
};

static int  encRawPos  = 0;
static int  faultIndex = 0;
static bool btnPressed = false;
static unsigned long lastDebounce = 0;
static bool lastClk = HIGH;

// -------------------------------------------------------
void initEncoder() {
  pinMode(PIN_ENC_CLK, INPUT_PULLUP);
  pinMode(PIN_ENC_DT,  INPUT_PULLUP);
  pinMode(PIN_ENC_SW,  INPUT_PULLUP);
  lastClk = digitalRead(PIN_ENC_CLK);
}

// -------------------------------------------------------
void updateEncoder() {
  // --- Direction detection (polling; no ISR needed for Wokwi) ---
  bool clk = digitalRead(PIN_ENC_CLK);
  if (clk != lastClk) {
    if (clk == LOW) {
      bool dt = digitalRead(PIN_ENC_DT);
      if (dt != clk) encRawPos++;
      else            encRawPos--;
      faultIndex = ((encRawPos % FAULT_COUNT) + FAULT_COUNT) % FAULT_COUNT;
    }
  }
  lastClk = clk;

  // --- Push button ---
  bool sw = digitalRead(PIN_ENC_SW);
  if (sw == LOW && !btnPressed && (millis() - lastDebounce > 300)) {
    btnPressed   = true;
    lastDebounce = millis();
  }
}

// -------------------------------------------------------
int  getEncoderFaultIndex() { return faultIndex; }

bool wasEncoderPressed() {
  if (btnPressed) { btnPressed = false; return true; }
  return false;
}

// -------------------------------------------------------
void injectSelectedFault() {
  // Target a random virtual node (skip physical node 0)
  int target = random(1, TOTAL_NODES);

  switch (faultIndex) {
    case 0: // NORMAL
      nodes[target].tamper        = false;
      nodes[target].voltage       = 230.0f;
      nodes[target].current       = 2.5f;
      nodes[target].temperature   = 28.0f;
      nodes[target].batteryLevel  = 90.0f;
      nodes[target].comsActive    = true;
      nodes[target].signalRssi    = -70.0f;
      logEvent(nodes[target].id, "MANUAL: NORMAL RESTORED", 100.0f, "INFO");
      break;

    case 1: // POWER THEFT
      nodes[target].voltage = 200.0f;
      nodes[target].current = 8.0f;
      logEvent(nodes[target].id, "MANUAL: POWER THEFT", 96.5f, "CRITICAL");
      break;

    case 2: // ILLEGAL TAP
      nodes[target].voltage = 192.0f;
      nodes[target].current = 9.5f;
      logEvent(nodes[target].id, "MANUAL: ILLEGAL TAP", 97.0f, "CRITICAL");
      break;

    case 3: // OVERLOAD
      nodes[target].current = 8.5f + (random(0, 10) / 10.0f);
      logEvent(nodes[target].id, "MANUAL: OVERLOAD", 88.0f, "WARNING");
      break;

    case 4: // OVERHEAT
      nodes[target].temperature = 58.0f + random(0, 6);
      logEvent(nodes[target].id, "MANUAL: OVERHEAT", 85.0f, "WARNING");
      break;

    case 5: // CABINET TAMPER
      nodes[target].tamper = true;
      logEvent(nodes[target].id, "MANUAL: TAMPER", 99.8f, "EMERGENCY");
      break;

    case 6: // BATTERY FAILURE
      nodes[target].batteryLevel = 5.0f;
      logEvent(nodes[target].id, "MANUAL: BATTERY FAIL", 90.0f, "CRITICAL");
      break;

    case 7: // COMM FAILURE
      nodes[target].signalRssi = -115.0f;
      logEvent(nodes[target].id, "MANUAL: COMM FAIL", 92.0f, "CRITICAL");
      break;

    case 8: // SENSOR FAIL (simulated via temperature spike)
      nodes[target].temperature = 0.0f;
      nodes[target].humidity    = 0.0f;
      logEvent(nodes[target].id, "MANUAL: SENSOR FAIL", 88.0f, "WARNING");
      break;

    case 9: // MESH FAILURE
      nodes[target].comsActive = false;
      logEvent(nodes[target].id, "MANUAL: MESH FAIL", 95.0f, "CRITICAL");
      break;

    case 10: // NODE RECOVERY
      nodes[target].tamper        = false;
      nodes[target].voltage       = 230.0f;
      nodes[target].current       = 2.5f;
      nodes[target].temperature   = 28.0f;
      nodes[target].batteryLevel  = 85.0f;
      nodes[target].comsActive    = true;
      nodes[target].signalRssi    = -70.0f;
      logEvent(nodes[target].id, "MANUAL: NODE RECOVERY", 100.0f, "INFO");
      break;
  }
}
