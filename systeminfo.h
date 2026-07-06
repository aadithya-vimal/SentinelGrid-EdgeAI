#ifndef SYSTEMINFO_H
#define SYSTEMINFO_H

#include <Arduino.h>

struct SystemTelemetry {
  uint32_t totalHeap;
  uint32_t freeHeap;
  uint32_t cpuFreqMhz;
  String firmwareVersion;
  int nodeCount;
  unsigned long uptimeMs;
};

// Gathers real-time performance diagnostics from the ESP32 chip
SystemTelemetry getSystemTelemetry();

#endif // SYSTEMINFO_H
