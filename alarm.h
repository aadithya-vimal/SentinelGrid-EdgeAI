#ifndef ALARM_H
#define ALARM_H

#include <Arduino.h>

// Severity level representation
enum AlarmSeverity {
  ALARM_NORMAL,
  ALARM_WARNING,
  ALARM_CRITICAL,
  ALARM_EMERGENCY
};

// Initialize alarm module pins
void initializeAlarms();

// Checks the status of all nodes and triggers appropriate LED and buzzer alerts
void updateAlarms();

#endif // ALARM_H
