#ifndef EVENTS_H
#define EVENTS_H

#include <Arduino.h>

#define MAX_EVENT_LOGS 50

struct EventLogEntry {
  unsigned long timestampMs;
  int nodeId;
  char eventType[32];
  float confidence;
  char severity[16]; // "INFO", "WARNING", "CRITICAL", "EMERGENCY"
  float voltage;
  float current;
};

extern EventLogEntry eventLog[MAX_EVENT_LOGS];
extern int eventLogCount;

// Initialize event logger
void initializeEvents();

// Logs an event into the circular/scrolling log buffer
void logEvent(int nodeId, const char* eventType, float confidence, const char* severity);

// Simulates grid level events and node failures/recoveries randomly
void runEventEngine();

// Scans all nodes and auto-logs state transitions
void monitorStatusChanges();

// Trigger a specific simulated scenario manually
void triggerScenario(int scenarioId);

extern unsigned long lastAlertTime;
extern int lastAlertNodeId;
extern char lastAlertText[32];
extern char lastAlertSeverity[16];
extern float lastAlertVoltage;
extern float lastAlertCurrent;

#endif // EVENTS_H
