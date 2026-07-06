#include "events.h"
#include "node.h"
#include "config.h"

EventLogEntry eventLog[MAX_EVENT_LOGS];
int eventLogCount = 0;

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

  eventLog[eventLogCount].timestampMs = millis();
  eventLog[eventLogCount].nodeId = nodeId;
  strncpy(eventLog[eventLogCount].eventType, eventType, sizeof(eventLog[eventLogCount].eventType) - 1);
  eventLog[eventLogCount].eventType[sizeof(eventLog[eventLogCount].eventType) - 1] = '\0';
  eventLog[eventLogCount].confidence = confidence;
  strncpy(eventLog[eventLogCount].severity, severity, sizeof(eventLog[eventLogCount].severity) - 1);
  eventLog[eventLogCount].severity[sizeof(eventLog[eventLogCount].severity) - 1] = '\0';
  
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
