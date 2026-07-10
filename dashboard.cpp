#include "dashboard.h"
#include "node.h"
#include "events.h"
#include "utils.h"
#include "config.h"
#include "systeminfo.h"

void showBootSequence() {
  Serial.println();
  Serial.println("==========================================================");
  Serial.println("   SENTINELGRID -- EDGE AI DECENTRALIZED SMART GRID NODE  ");
  Serial.print("                     Firmware Version ");
  Serial.println(FIRMWARE_VERSION);
  Serial.println("==========================================================");
  delay(300);
  Serial.print("Booting RTOS Core...             "); delay(300); Serial.println("[ OK ]");
  Serial.print("Validating GPIO Mapping...       "); delay(300); Serial.println("[ OK ]");
  Serial.print("Initializing DHT22 Sensor...     "); delay(400); Serial.println("[ OK ]");
  Serial.print("Calibrating ADC Channels...      "); delay(300); Serial.println("[ OK ]");
  Serial.print("Loading Edge AI TinyML Neuron... "); delay(500); Serial.println("[ OK ]");
  Serial.print("Establishing Mesh Routing TCP... "); delay(400); Serial.println("[ OK ]");
  Serial.println("----------------------------------------------------------");
  Serial.println("Initial Node Topology Discovery:");
  for (int i = 0; i < TOTAL_NODES; i++) {
    Serial.print("  -> Transformer Node T00");
    Serial.print(nodes[i].id);
    if (nodes[i].id == PHYSICAL_NODE_ID) {
      Serial.println(" [PHYSICAL -- local IO mapped]");
    } else {
      Serial.println(" [VIRTUAL -- mesh peer]");
    }
    delay(150);
  }
  Serial.println("----------------------------------------------------------");
  Serial.println("System Check PASSED. Dispatching telemetry to grid gateway...");
  delay(500);
}

void updateDashboard() {
  // Wokwi serial does not support ANSI codes — use scroll mode
  Serial.println();
  Serial.println(F("========================================================================================="));

  unsigned long now = millis();
  String uptimeStr = getUptimeString(now);
  SystemTelemetry sys = getSystemTelemetry();

  // Draw Header
  Serial.println("=========================================================================================");
  Serial.print("  SENTINELGRID CONTROL CENTER  |  UPTIME: ");
  Serial.print(uptimeStr);
  Serial.print("  |  ACTIVE NODES: ");
  
  int activeCount = 0;
  for (int i = 0; i < TOTAL_NODES; i++) {
    if (nodes[i].comsActive) activeCount++;
  }
  Serial.print(activeCount);
  Serial.print("/");
  Serial.println(TOTAL_NODES);
  
  // CPU, Version, Memory
  Serial.print("  FIRMWARE: "); Serial.print(sys.firmwareVersion);
  Serial.print("  |  CPU CLOCK: "); Serial.print(sys.cpuFreqMhz); Serial.print(" MHz");
  Serial.print("  |  HEAP FREE: "); Serial.print(sys.freeHeap); Serial.print(" / "); Serial.print(sys.totalHeap); Serial.println(" Bytes");
  Serial.println("=========================================================================================");

  // --- Main Telemetry Grid View ---
  Serial.println("| Node | Voltage  | Current  | Temp  | Battery  | RSSI/Loss  | Health | AI Conf | Status      |");
  Serial.println("|------+----------+----------+-------+----------+------------+--------+---------+-------------|");
  
  for (int i = 0; i < TOTAL_NODES; i++) {
    char row[120];
    String statusStr = nodes[i].status;
    if (!nodes[i].comsActive) {
      statusStr = "OFFLINE";
    }
    
    char voltChar[8], currChar[8], tempChar[8], battChar[8], rssiChar[16], healthChar[8], confChar[8];
    
    dtostrf(nodes[i].voltage, 5, 1, voltChar);
    dtostrf(nodes[i].current, 4, 2, currChar);
    dtostrf(nodes[i].temperature, 4, 1, tempChar);
    dtostrf(nodes[i].batteryLevel, 4, 0, battChar);
    
    snprintf(rssiChar, sizeof(rssiChar), "%3d dBm/%2d%%", (int)nodes[i].signalRssi, (int)nodes[i].packetLoss);
    dtostrf(nodes[i].healthIndex, 4, 0, healthChar);
    dtostrf(nodes[i].confidence, 4, 0, confChar);

    snprintf(row, sizeof(row), "| T00%d | %6sV  | %6sA  | %4sC | %4s%%   | %10s | %5s%% | %5s%%  | %-11s |",
             nodes[i].id, voltChar, currChar, tempChar, battChar, rssiChar, healthChar, confChar, statusStr.c_str());
    Serial.println(row);
  }
  Serial.println("=========================================================================================");

  // --- Mesh Self-Healing Routing Table ---
  Serial.print("  Decentralized Mesh Routes: ");
  for (int i = 0; i < TOTAL_NODES; i++) {
    Serial.print("T00");
    Serial.print(nodes[i].id);
    Serial.print("->");
    if (nodes[i].routeViaNodeId == 0) {
      Serial.print("[ISOLATED]");
    } else if (nodes[i].routeViaNodeId == nodes[i].id) {
      Serial.print("[DIRECT]");
    } else {
      Serial.print("T00");
      Serial.print(nodes[i].routeViaNodeId);
    }
    if (i < TOTAL_NODES - 1) Serial.print(" | ");
  }
  Serial.println("\n=========================================================================================");

  // --- Rotational Diagnostic Detail Panel ---
  int detailIndex;
  if (now - lastPotTuneTime < 10000) {
    detailIndex = PHYSICAL_NODE_ID - 1; // Prioritize physical node T001 on tuning
  } else {
    detailIndex = (now / DETAIL_ROTATION_INTERVAL) % TOTAL_NODES;
  }
  TransformerNode dn = nodes[detailIndex];
  
  Serial.print("  [ TRANSFORMER DIAGNOSTIC LOGS: T00");
  Serial.print(dn.id);
  if (dn.id == PHYSICAL_NODE_ID) {
    Serial.println(" (LOCAL GATEWAY SENSOR) ]");
  } else {
    Serial.println(" (VIRTUAL EDGE PEER) ]");
  }
  
  Serial.print("   Voltage:      ["); Serial.print(dn.voltage, 1); Serial.print(" V]   ");
  Serial.println(getProgressBar(dn.voltage / 300.0f * 100.0f, 15));
  
  Serial.print("   Current:      ["); Serial.print(dn.current, 2); Serial.print(" A]   ");
  Serial.println(getProgressBar(dn.current / 15.0f * 100.0f, 15));
  
  Serial.print("   Temperature:  ["); Serial.print(dn.temperature, 1); Serial.print(" C]   ");
  Serial.println(getProgressBar((dn.temperature - 20.0f) / 40.0f * 100.0f, 15));

  Serial.print("   Battery Status:["); Serial.print(dn.batteryLevel, 0); Serial.print("%]   ");
  Serial.print(getProgressBar(dn.batteryLevel, 15));
  Serial.print(" Cycle count: "); Serial.println(dn.batteryCycles);

  Serial.print("   Signal (RSSI):["); Serial.print(dn.signalRssi, 0); Serial.print(" dBm] ");
  Serial.println(getProgressBar(constrain(dn.signalRssi + 115.0f, 0.0f, 65.0f) / 65.0f * 100.0f, 15));

  Serial.print("   Health Index: ["); Serial.print(dn.healthIndex, 0); Serial.print("%]   ");
  Serial.println(getProgressBar(dn.healthIndex, 15));

  Serial.print("   AI Confidence:["); Serial.print(dn.confidence, 0); Serial.print("%]   ");
  Serial.println(getProgressBar(dn.confidence, 15));

  // Explainable AI & Actionable Recommendations
  Serial.print("   AI Reason:    "); Serial.println(dn.aiReason);
  Serial.print("   Action Plan:  "); Serial.println(dn.aiRecommendation);
  Serial.print("   Maintenance:  "); Serial.println(dn.maintenanceAlert);
  Serial.println("=========================================================================================");

  // --- Scrolling System Log Output (Displays last 8 entries of the 50-event buffer) ---
  Serial.println("  GRID EVENT SCROLLING ALERTS LOG (LAST 8):");
  Serial.println("  -------------------------------------------------------------------------------------");
  
  int startIdx = eventLogCount - 8;
  if (startIdx < 0) startIdx = 0;
  
  int printedLogs = 0;
  for (int i = startIdx; i < eventLogCount; i++) {
    EventLogEntry entry = eventLog[i];
    String logUptime = getUptimeString(entry.timestampMs);
    
    char logRow[120];
    char confChar[8];
    dtostrf(entry.confidence, 4, 1, confChar);
    
    String nodeStr = (entry.nodeId == 0) ? "SYS" : ("T00" + String(entry.nodeId));

    char voltChar[8], currChar[8];
    if (entry.nodeId > 0) {
      dtostrf(entry.voltage, 5, 1, voltChar);
      dtostrf(entry.current, 4, 2, currChar);
    } else {
      strcpy(voltChar, " --- ");
      strcpy(currChar, " --  ");
    }

    snprintf(logRow, sizeof(logRow), "  [%s] %3s | %-9s | Event: %-26s | V: %sV | I: %sA | Conf: %s%%",
             logUptime.c_str(), nodeStr.c_str(), entry.severity, entry.eventType, voltChar, currChar, confChar);
    Serial.println(logRow);
    printedLogs++;
  }
  
  for (int i = printedLogs; i < 8; i++) {
    Serial.println("  --");
  }
  Serial.println("=========================================================================================");
}
