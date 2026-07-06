#include "systeminfo.h"
#include "config.h"

SystemTelemetry getSystemTelemetry() {
  SystemTelemetry telemetry;
  // Return safe simulated variables for memory to ensure 100% Wokwi environment stability
  telemetry.totalHeap = 288340; 
  telemetry.freeHeap = 184520 - (random(0, 100) * 16); 
  telemetry.cpuFreqMhz = 240; 
  telemetry.firmwareVersion = FIRMWARE_VERSION;
  telemetry.nodeCount = TOTAL_NODES;
  telemetry.uptimeMs = millis();
  return telemetry;
}
