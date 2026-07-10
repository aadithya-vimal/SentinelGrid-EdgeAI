#include "events.h"
#include "node.h"
#include "config.h"

EventLogEntry eventLog[MAX_EVENT_LOGS];
int eventLogCount = 0;

unsigned long lastAlertTime = 0;
int lastAlertNodeId = 0;
char lastAlertText[32] = "";
char lastAlertSeverity[16] = "";
float lastAlertVoltage = 0.0f;
float lastAlertCurrent = 0.0f;

static char lastNodeStatus[TOTAL_NODES][24];

void initializeEvents() {
  eventLogCount = 0;
  for (int i = 0; i < TOTAL_NODES; i++) {
    strncpy(lastNodeStatus[i], "NORMAL", 24);
  }
  logEvent(0, "SYSTEM INITIALIZED", 100.0f, "INFO");
}

void logEvent(int nodeId, const char* eventType, float confidence, const char* severity) {
  if (eventLogCount >= MAX_EVENT_LOGS) {
    for (int i = 0; i < MAX_EVENT_LOGS - 1; i++) {
      eventLog[i] = eventLog[i + 1];
    }
    eventLogCount = MAX_EVENT_LOGS - 1;
  }

  unsigned long now = millis();
  eventLog[eventLogCount].timestampMs = now;
  eventLog[eventLogCount].nodeId = nodeId;
  strncpy(eventLog[eventLogCount].eventType, eventType, sizeof(eventLog[eventLogCount].eventType) - 1);
  eventLog[eventLogCount].eventType[sizeof(eventLog[eventLogCount].eventType) - 1] = '\0';
  eventLog[eventLogCount].confidence = confidence;
  strncpy(eventLog[eventLogCount].severity, severity, sizeof(eventLog[eventLogCount].severity) - 1);
  eventLog[eventLogCount].severity[sizeof(eventLog[eventLogCount].severity) - 1] = '\0';
  
  // Cache V/A values for system or node
  if (nodeId > 0 && nodeId <= TOTAL_NODES) {
    eventLog[eventLogCount].voltage = nodes[nodeId - 1].voltage;
    eventLog[eventLogCount].current = nodes[nodeId - 1].current;
  } else {
    eventLog[eventLogCount].voltage = 0.0f;
    eventLog[eventLogCount].current = 0.0f;
  }
  
  // Update real-time alert variables for OLED popup override
  lastAlertTime = now;
  lastAlertNodeId = nodeId;
  strncpy(lastAlertText, eventType, sizeof(lastAlertText) - 1);
  lastAlertText[sizeof(lastAlertText) - 1] = '\0';
  strncpy(lastAlertSeverity, severity, sizeof(lastAlertSeverity) - 1);
  lastAlertSeverity[sizeof(lastAlertSeverity) - 1] = '\0';
  lastAlertVoltage = eventLog[eventLogCount].voltage;
  lastAlertCurrent = eventLog[eventLogCount].current;

  // Print a prominent, highly readable real-time event log to the Serial terminal
  unsigned long secs = now / 1000;
  unsigned long hrs  = secs / 3600;
  unsigned long mins = (secs % 3600) / 60;
  char timeBuf[16];
  snprintf(timeBuf, sizeof(timeBuf), "%02lu:%02lu:%02lu", hrs, mins, secs % 60);

  Serial.println();
  Serial.println(F(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>"));
  Serial.print(F(" [REAL-TIME ALERT] LEVEL: ")); Serial.print(severity);
  Serial.print(F(" | TIME: ")); Serial.println(timeBuf);
  Serial.println(F("----------------------------------------------------------------------"));
  if (nodeId == 0) {
    Serial.println(F(" SOURCE:   SYSTEM GRID-WIDE WIDE"));
  } else {
    Serial.print(F(" SOURCE:   Transformer Node T00")); Serial.print(nodeId);
    if (nodeId == PHYSICAL_NODE_ID) {
      Serial.println(F(" [PHYSICAL GATEWAY DETECTOR]"));
    } else {
      Serial.println(F(" [VIRTUAL EDGE PEER NODE]"));
    }
  }
  Serial.print(F(" EVENT:    ")); Serial.println(eventType);
  if (nodeId > 0) {
    Serial.print(F(" VOLTAGE:  ")); Serial.print(lastAlertVoltage, 1); Serial.println(F(" V"));
    Serial.print(F(" CURRENT:  ")); Serial.print(lastAlertCurrent, 2); Serial.println(F(" A"));
  }
  Serial.print(F(" SECURITY: ")); Serial.print(confidence, 1); Serial.println(F("% AI Inference Confidence"));
  Serial.println(F("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<"));
  Serial.println();
  Serial.flush();

  eventLogCount++;
}

void runEventEngine() {
  int targetNodeIndex = random(1, TOTAL_NODES); 
  int eventChance = random(0, 100);

  if (!nodes[targetNodeIndex].comsActive && eventChance < 30) {
    nodes[targetNodeIndex].comsActive = true;
    nodes[targetNodeIndex].signalRssi = -75.0f;
    logEvent(nodes[targetNodeIndex].id, "MESH LINK RECOVERED", 95.0f, "INFO");
    return;
  }
  
  if (strcmp(nodes[targetNodeIndex].status, "NORMAL") != 0 && eventChance < 25) {
    nodes[targetNodeIndex].tamper = false;
    nodes[targetNodeIndex].voltage = 228.0f + random(-3, 3);
    nodes[targetNodeIndex].current = 2.0f + random(0, 15) / 10.0f;
    nodes[targetNodeIndex].temperature = 28.0f + random(-2, 3);
    if (nodes[targetNodeIndex].batteryLevel < 15.0f) {
      nodes[targetNodeIndex].batteryLevel = 85.0f;
    }
    return;
  }

  if (eventChance < 6) {
    nodes[targetNodeIndex].current = 8.5f + (random(0, 15) / 10.0f);
    nodes[targetNodeIndex].voltage = 200.0f - random(0, 5);
  } else if (eventChance < 12) {
    nodes[targetNodeIndex].tamper = true;
  } else if (eventChance < 18) {
    logEvent(0, "GRID: STORM SIGNAL DEGRADATION", 80.0f, "WARNING");
    for (int i = 0; i < TOTAL_NODES; i++) {
      nodes[i].signalRssi -= 15.0f;
    }
  } else if (eventChance < 24) {
    logEvent(0, "GRID: PEAK LOAD SURGE", 90.0f, "WARNING");
    for (int i = 0; i < TOTAL_NODES; i++) {
      if (random(0, 100) < 60) {
        nodes[i].current += 4.5f;
      }
    }
  } else if (eventChance < 30) {
    logEvent(0, "GRID: HIGH HARMONIC DISTORTION", 85.0f, "WARNING");
    for (int i = 0; i < TOTAL_NODES; i++) {
      nodes[i].temperature += 8.0f;
      nodes[i].healthIndex -= 2.5f;
    }
  } else if (eventChance < 36) {
    nodes[targetNodeIndex].current = 7.5f + (random(0, 10) / 10.0f);
  } else if (eventChance < 42) {
    nodes[targetNodeIndex].temperature = 53.0f + random(0, 6);
  } else if (eventChance < 48) {
    nodes[targetNodeIndex].comsActive = false;
  } else if (eventChance < 54) {
    logEvent(0, "GRID: VOLTAGE SAG DETECTION", 92.0f, "WARNING");
    for (int i = 0; i < TOTAL_NODES; i++) {
      nodes[i].voltage = 192.0f + random(-2, 3);
    }
  }
}

void monitorStatusChanges() {
  for (int i = 0; i < TOTAL_NODES; i++) {
    if (strcmp(nodes[i].status, lastNodeStatus[i]) != 0) {
      const char* severity = "INFO";
      if (strcmp(nodes[i].status, "CABINET TAMPER") == 0) severity = "EMERGENCY";
      else if (strcmp(nodes[i].status, "POWER THEFT") == 0) severity = "CRITICAL";
      else if (strcmp(nodes[i].status, "OVERLOAD") == 0 || strcmp(nodes[i].status, "OVERHEAT") == 0) severity = "WARNING";
      else if (strcmp(nodes[i].status, "BATTERY FAILURE") == 0 || strcmp(nodes[i].status, "COMM FAILURE") == 0 || strcmp(nodes[i].status, "OFFLINE") == 0) severity = "CRITICAL";

      if (strcmp(nodes[i].status, "NORMAL") == 0) {
        logEvent(nodes[i].id, "NODE RECOVERED", 100.0f, "INFO");
      } else {
        logEvent(nodes[i].id, nodes[i].status, nodes[i].confidence, severity);
      }
      strncpy(lastNodeStatus[i], nodes[i].status, 24);
    }
  }
}

void triggerScenario(int scenarioId) {
  int targetNodeIndex = random(1, TOTAL_NODES); 
  
  switch(scenarioId) {
    case 1: // GRID STORM
      logEvent(0, "[SIMULATED] GRID STORM", 85.0f, "WARNING");
      for (int i = 0; i < TOTAL_NODES; i++) {
        nodes[i].signalRssi -= 20.0f;
        nodes[i].packetLoss += 15.0f;
      }
      break;
      
    case 2: // PEAK LOAD SURGE
      logEvent(0, "[SIMULATED] PEAK LOAD SURGE", 90.0f, "WARNING");
      for (int i = 0; i < TOTAL_NODES; i++) {
        nodes[i].current += 5.5f;
      }
      break;
      
    case 3: // VOLTAGE SAG
      logEvent(0, "[SIMULATED] VOLTAGE SAG", 95.0f, "CRITICAL");
      for (int i = 0; i < TOTAL_NODES; i++) {
        nodes[i].voltage = 185.0f + random(-3, 3);
      }
      break;
      
    case 4: // POWER THEFT
      nodes[targetNodeIndex].voltage = 190.0f;
      nodes[targetNodeIndex].current = 8.5f;
      logEvent(nodes[targetNodeIndex].id, "[SIMULATED] POWER THEFT DETECTED", 98.0f, "CRITICAL");
      break;
      
    case 5: // CABINET TAMPER
      nodes[targetNodeIndex].tamper = true;
      logEvent(nodes[targetNodeIndex].id, "[SIMULATED] CABINET TAMPERED", 95.0f, "EMERGENCY");
      break;

    case 6: // MESH COMMS BREAKDOWN
      nodes[targetNodeIndex].comsActive = false;
      logEvent(nodes[targetNodeIndex].id, "[SIMULATED] MESH LINK OFFLINE", 99.0f, "CRITICAL");
      break;
      
    case 7: // RECOVERY SCENARIO (Normalize virtual nodes)
      logEvent(0, "[SIMULATED] GLOBAL RECOVERY", 100.0f, "INFO");
      for (int i = 1; i < TOTAL_NODES; i++) {
        nodes[i].tamper        = false;
        nodes[i].voltage       = 230.0f + random(-2, 3);
        nodes[i].current       = 2.0f + random(0, 15) / 10.0f;
        nodes[i].temperature   = 28.0f + random(-2, 3);
        nodes[i].comsActive    = true;
        nodes[i].signalRssi    = -70.0f - random(0, 10);
      }
      break;
  }
}
