#include "node.h"
#include "config.h"
#include "utils.h"
#include <DHT.h>

TransformerNode nodes[TOTAL_NODES];

static DHT* dht = nullptr;

void initializeNodes() {
  pinMode(PIN_TAMPER_BTN, INPUT_PULLUP);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  dht = new DHT(PIN_DHT, DHT22);
  if (dht) {
    dht->begin();
  }

  // Safe time-based random seed instead of early ADC analogRead() which can panic Wokwi
  randomSeed(micros());

  for (int i = 0; i < TOTAL_NODES; i++) {
    nodes[i].id = i + 1;
    
    nodes[i].voltage = 230.0f + random(-5, 6);
    nodes[i].current = 2.0f + random(0, 30) / 10.0f;
    nodes[i].temperature = 27.0f + random(-2, 3);
    nodes[i].humidity = 55.0f + random(-10, 11);

    nodes[i].batteryLevel = 90.0f + random(0, 11);
    nodes[i].batteryHealth = 100.0f;
    nodes[i].batteryCharging = (i % 2 == 0);
    nodes[i].batteryCycles = 24 + random(0, 80);

    nodes[i].signalRssi = -70.0f - random(0, 20);
    nodes[i].packetLoss = random(0, 50) / 10.0f;
    nodes[i].routeViaNodeId = nodes[i].id;
    nodes[i].comsActive = true;

    nodes[i].healthIndex = 100.0f;
    strncpy(nodes[i].maintenanceAlert, "OPTIMAL: Normal Operation", sizeof(nodes[i].maintenanceAlert));

    nodes[i].aiScore = 0.0f;
    nodes[i].confidence = 0.0f;
    nodes[i].tamper = false;
    strncpy(nodes[i].status, "NORMAL", sizeof(nodes[i].status));
    
    strncpy(nodes[i].aiReason, "None detected", sizeof(nodes[i].aiReason));
    strncpy(nodes[i].aiRecommendation, "Standard monitoring schedule", sizeof(nodes[i].aiRecommendation));
  }
}

unsigned long lastPotTuneTime = 0;

void updateNodes() {
  int physIndex = PHYSICAL_NODE_ID - 1;

  int rawVolt = analogRead(PIN_POT_VOLTAGE);
  nodes[physIndex].voltage = ((float)rawVolt / 4095.0f) * 300.0f;

  int rawCurrent = analogRead(PIN_POT_CURRENT);
  nodes[physIndex].current = ((float)rawCurrent / 4095.0f) * 15.0f;

  static int lastRawVolt = -999;
  static int lastRawCurr = -999;
  if (abs(rawVolt - lastRawVolt) >= 1 || abs(rawCurrent - lastRawCurr) >= 1) {
    lastRawVolt = rawVolt;
    lastRawCurr = rawCurrent;
    lastPotTuneTime = millis();
    Serial.println();
    Serial.println(F(">>> [PHYSICAL POTENTIOMETER TUNING INDICATOR] <<<"));
    Serial.print(F("  VOLTAGE POT (G35) | Raw ADC: ")); Serial.print(rawVolt);
    Serial.print(F(" | Calibrated: ")); Serial.print(nodes[physIndex].voltage, 3); Serial.println(F(" V"));
    Serial.print(F("  CURRENT POT (G34) | Raw ADC: ")); Serial.print(rawCurrent);
    Serial.print(F(" | Calibrated: ")); Serial.print(nodes[physIndex].current, 3); Serial.println(F(" A"));
    Serial.println(F(">>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<"));
    Serial.println();
    Serial.flush();
  }

  float tempRead = NAN;
  float humRead = NAN;
  if (dht) {
    tempRead = dht->readTemperature();
    humRead = dht->readHumidity();
  }

  if (!isnan(tempRead)) {
    nodes[physIndex].temperature = tempRead;
  } else {
    nodes[physIndex].temperature = generateNoise(nodes[physIndex].temperature, 20, 60, 0.5);
  }
  if (!isnan(humRead)) {
    nodes[physIndex].humidity = humRead;
  } else {
    nodes[physIndex].humidity = generateNoise(nodes[physIndex].humidity, 20, 90, 1.0);
  }

  nodes[physIndex].tamper = (digitalRead(PIN_TAMPER_BTN) == LOW);

  nodes[physIndex].batteryCharging = (nodes[physIndex].voltage > 220.0f);
  if (nodes[physIndex].batteryCharging) {
    float prevLevel = nodes[physIndex].batteryLevel;
    nodes[physIndex].batteryLevel += BATTERY_CHARGE_RATE;
    if (prevLevel < 100.0f && nodes[physIndex].batteryLevel >= 100.0f) {
      nodes[physIndex].batteryCycles++;
    }
  } else {
    nodes[physIndex].batteryLevel -= BATTERY_DISCHARGE_RATE;
  }
  nodes[physIndex].batteryLevel = constrain(nodes[physIndex].batteryLevel, 0.0f, 100.0f);

  nodes[physIndex].signalRssi = generateNoise(nodes[physIndex].signalRssi, -115.0f, -50.0f, 2.0f);
  nodes[physIndex].packetLoss = constrain((115.0f + nodes[physIndex].signalRssi) * 0.8f, 0.0f, 100.0f);

  if (nodes[physIndex].current > OVERLOAD_CURRENT_THRESHOLD) {
    nodes[physIndex].healthIndex -= 0.06f;
  }
  if (nodes[physIndex].temperature > CRITICAL_TEMP_THRESHOLD) {
    nodes[physIndex].healthIndex -= 0.09f;
  }
  nodes[physIndex].healthIndex = constrain(nodes[physIndex].healthIndex, 0.0f, 100.0f);

  for (int i = 0; i < TOTAL_NODES; i++) {
    if (i == physIndex) continue;

    nodes[i].voltage = generateNoise(nodes[i].voltage, 180.0f, 250.0f, 1.5f);
    nodes[i].current = generateNoise(nodes[i].current, 0.0f, 10.0f, 0.4f);
    nodes[i].temperature = generateNoise(nodes[i].temperature, 20.0f, 60.0f, 0.3f);
    nodes[i].humidity = generateNoise(nodes[i].humidity, 20.0f, 90.0f, 1.0f);

    if (nodes[i].batteryCharging) {
      float prevLevel = nodes[i].batteryLevel;
      nodes[i].batteryLevel += BATTERY_CHARGE_RATE;
      if (prevLevel < 100.0f && nodes[i].batteryLevel >= 100.0f) {
        nodes[i].batteryCycles++;
        nodes[i].batteryCharging = false;
      }
    } else {
      nodes[i].batteryLevel -= BATTERY_DISCHARGE_RATE;
      if (nodes[i].batteryLevel <= BATTERY_LOW_THRESHOLD) {
        nodes[i].batteryCharging = true;
      }
    }
    nodes[i].batteryLevel = constrain(nodes[i].batteryLevel, 0.0f, 100.0f);

    if (nodes[i].batteryLevel < 10.0f || nodes[i].temperature > 50.0f) {
      nodes[i].batteryHealth -= 0.03f;
    }
    nodes[i].batteryHealth = constrain(nodes[i].batteryHealth, 30.0f, 100.0f);

    if (nodes[i].comsActive) {
      nodes[i].signalRssi = generateNoise(nodes[i].signalRssi, -115.0f, -50.0f, 2.5f);
      nodes[i].packetLoss = constrain((115.0f + nodes[i].signalRssi) * 0.8f, 0.0f, 100.0f);
    } else {
      nodes[i].signalRssi = -120.0f;
      nodes[i].packetLoss = 100.0f;
    }

    if (nodes[i].current > OVERLOAD_CURRENT_THRESHOLD) {
      nodes[i].healthIndex -= 0.05f;
    }
    if (nodes[i].temperature > CRITICAL_TEMP_THRESHOLD) {
      nodes[i].healthIndex -= 0.08f;
    }
    if (nodes[i].voltage < NORMAL_VOLTAGE_MIN || nodes[i].voltage > NORMAL_VOLTAGE_MAX) {
      nodes[i].healthIndex -= 0.02f;
    }
    if (nodes[i].packetLoss > 30.0f) {
      nodes[i].healthIndex -= 0.01f;
    }
    nodes[i].healthIndex = constrain(nodes[i].healthIndex, 0.0f, 100.0f);
  }

  for (int i = 0; i < TOTAL_NODES; i++) {
    if (nodes[i].healthIndex > 90) {
      strncpy(nodes[i].maintenanceAlert, "OPTIMAL: Normal Operation", sizeof(nodes[i].maintenanceAlert));
    } else if (nodes[i].healthIndex > 75) {
      strncpy(nodes[i].maintenanceAlert, "SCHEDULED: Oil Level Check", sizeof(nodes[i].maintenanceAlert));
    } else if (nodes[i].healthIndex > 55) {
      strncpy(nodes[i].maintenanceAlert, "WARNING: Hotspot Core Inspection", sizeof(nodes[i].maintenanceAlert));
    } else if (nodes[i].healthIndex > 35) {
      strncpy(nodes[i].maintenanceAlert, "URGENT: Bushing Leakage Repair", sizeof(nodes[i].maintenanceAlert));
    } else {
      strncpy(nodes[i].maintenanceAlert, "CRITICAL: Decommission Node", sizeof(nodes[i].maintenanceAlert));
    }
  }

  computeMeshRouting();
}

void computeMeshRouting() {
  for (int i = 0; i < TOTAL_NODES; i++) {
    if (nodes[i].comsActive && nodes[i].signalRssi > -95.0f) {
      if (nodes[i].routeViaNodeId != nodes[i].id) {
        Serial.print("[MESH] Node T00");
        Serial.print(nodes[i].id);
        Serial.print(" restored direct route to gateway (RSSI: ");
        Serial.print(nodes[i].signalRssi, 0);
        Serial.println(" dBm)");
        nodes[i].routeViaNodeId = nodes[i].id;
      }
    } else {
      int bestNeighborId = -1;
      float bestRssi = -999.0f;
      for (int j = 0; j < TOTAL_NODES; j++) {
        if (i == j) continue;
        if (nodes[j].comsActive && nodes[j].signalRssi > -95.0f) {
          if (nodes[j].signalRssi > bestRssi) {
            bestRssi = nodes[j].signalRssi;
            bestNeighborId = nodes[j].id;
          }
        }
      }

      if (bestNeighborId != -1) {
        if (nodes[i].routeViaNodeId != bestNeighborId) {
          Serial.print("[MESH] Node T00");
          Serial.print(nodes[i].id);
          if (nodes[i].comsActive) {
            Serial.print(" degraded signal. Rerouting via Node T00");
          } else {
            Serial.print(" link offline. Rerouting via Node T00");
          }
          Serial.print(bestNeighborId);
          Serial.print(" (RSSI: ");
          Serial.print(bestRssi, 0);
          Serial.println(" dBm)");
          nodes[i].routeViaNodeId = bestNeighborId;
        }
      } else {
        if (nodes[i].routeViaNodeId != 0) {
          Serial.print("[MESH] Node T00");
          Serial.print(nodes[i].id);
          Serial.println(" ISOLATED: No mesh nodes reachable!");
          nodes[i].routeViaNodeId = 0;
        }
      }
    }
  }
}