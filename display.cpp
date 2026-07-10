#include "display.h"
#include "config.h"
#include "node.h"
#include "events.h"
#include "utils.h"
#include "systeminfo.h"
#include "ldr.h"
#include "encoder.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================================
// Globals
// ============================================================
static Adafruit_SSD1306* oled           = nullptr;
static Adafruit_SSD1306* oled2          = nullptr;
static Adafruit_SSD1306* oled3          = nullptr;
static bool              oledOK         = false;
static bool              oled2OK        = false;
static bool              oled3OK        = false;
static int               currentPage    = OLED_PAGE_NODE;
static unsigned long     lastAutoChange = 0;
static int               nodeIdx        = 0;         // Rotates node detail
static unsigned long     lastNodeCycle  = 0;

// ============================================================
// Init
// ============================================================
void setupDisplay() {
  Serial.println(F("[DISPLAY] Wire.begin...")); Serial.flush();
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  
  // Wire1 used for OLED 3
  Wire1.begin(33, 2); 

  Serial.println(F("[DISPLAY] Creating SSD1306 displays...")); Serial.flush();
  oled = new Adafruit_SSD1306(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, OLED_RESET);
  oled2 = new Adafruit_SSD1306(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, OLED_RESET);
  oled3 = new Adafruit_SSD1306(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire1, OLED_RESET);

  Serial.println(F("[DISPLAY] oled1->begin...")); Serial.flush();
  if (oled && oled->begin(SSD1306_SWITCHCAPVCC, 0x3C, true, false)) {
    oledOK = true;
    oled->clearDisplay();
    oled->display();
    Serial.println(F("[DISPLAY] OLED1 OK (0x3C Wire)"));
  }
  
  Serial.println(F("[DISPLAY] oled2->begin...")); Serial.flush();
  if (oled2 && oled2->begin(SSD1306_SWITCHCAPVCC, 0x3D, true, false)) {
    oled2OK = true;
    oled2->clearDisplay();
    oled2->display();
    Serial.println(F("[DISPLAY] OLED2 OK (0x3D Wire)"));
  }

  Serial.println(F("[DISPLAY] oled3->begin...")); Serial.flush();
  if (oled3 && oled3->begin(SSD1306_SWITCHCAPVCC, 0x3C, true, false)) {
    oled3OK = true;
    oled3->clearDisplay();
    oled3->display();
    Serial.println(F("[DISPLAY] OLED3 OK (0x3C Wire1)"));
  }
  Serial.flush();
}

// ============================================================
// Page navigation
// ============================================================
void nextOledPage() {
  currentPage++;
  if (currentPage >= OLED_PAGE_COUNT) currentPage = OLED_PAGE_NODE;
  lastAutoChange = millis();   // Reset auto-rotate timer
}

int getCurrentOledPage() { return currentPage; }

// ============================================================
// Boot sequence (animated)
// ============================================================
void showOledBootSequence() {
  if (!oledOK || !oled) return;

  const char* steps[] = {
    "Checking Sensors...",
    "Loading Edge AI...",
    "Init Mesh Router...",
    "Check Battery...",
    "Check Comms...",
    "Loading Nodes...",
    "SYSTEM READY!"
  };
  const int N = 7;

  // ---- Splash ----
  oled->clearDisplay();
  oled->setTextColor(SSD1306_WHITE);
  oled->setTextSize(1);
  oled->setCursor(5, 2);
  oled->println(F("== SENTINELGRID v2.0 =="));
  oled->setCursor(10, 14);
  oled->println(F("Edge AI Smart Grid"));
  oled->setCursor(18, 24);
  oled->println(F("Security Monitor"));
  oled->setCursor(30, 38);
  oled->setTextSize(1);
  oled->println(FIRMWARE_VERSION);
  oled->drawRect(0, 0, 128, 64, SSD1306_WHITE);
  oled->display();
  delay(1000);

  // ---- Animated step-through ----
  for (int i = 0; i < N; i++) {
    oled->clearDisplay();
    oled->setTextSize(1);
    oled->setCursor(0, 0);
    oled->println(F("== SENTINELGRID =="));
    oled->drawLine(0, 10, 128, 10, SSD1306_WHITE);

    for (int j = 0; j <= i && j < N; j++) {
      oled->setCursor(0, 12 + j * 8);
      if (j < i) {
        oled->print(F("[OK] "));
      } else {
        oled->print(F("[ .. ] "));
      }
      oled->print(steps[j]);
    }
    oled->display();
    delay(350);
  }

  // ---- Ready ----
  oled->clearDisplay();
  oled->setTextSize(2);
  oled->setCursor(8, 6);
  oled->println(F("SENTINEL"));
  oled->setCursor(18, 26);
  oled->println(F(" GRID"));
  oled->setTextSize(1);
  oled->setCursor(4, 50);
  oled->println(F("Grid Protection ONLINE"));
  oled->drawRect(0, 0, 128, 64, SSD1306_WHITE);
  oled->display();
  delay(900);

  currentPage    = OLED_PAGE_NODE;
  lastAutoChange = millis();
  lastNodeCycle  = millis();
}

// ============================================================
// Helper: draw a small progress bar
// ============================================================
static void drawBar(int x, int y, int w, int h, float pct) {
  int fill = (int)(constrain(pct, 0.0f, 100.0f) / 100.0f * w);
  oled->drawRect(x, y, w, h, SSD1306_WHITE);
  if (fill > 0) oled->fillRect(x, y, fill, h, SSD1306_WHITE);
}

// ============================================================
// PAGE 1 — NODE SUMMARY (rotates through all nodes every 4s)
// ============================================================
static void renderNodePage() {
  unsigned long now = millis();
  if (now - lastNodeCycle > 4000) {
    nodeIdx = (nodeIdx + 1) % TOTAL_NODES;
    lastNodeCycle = now;
  }
  int dIdx = nodeIdx;
  if (now - lastPotTuneTime < 10000) {
    dIdx = PHYSICAL_NODE_ID - 1; // Prioritize physical node T001 on tuning
  }
  TransformerNode& n = nodes[dIdx];

  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SSD1306_WHITE);

  // Header
  char hdr[22];
  snprintf(hdr, sizeof(hdr), "NODE T%03d  %s",
           n.id, n.id == PHYSICAL_NODE_ID ? "[PHY]" : "[VRT]");
  oled->setCursor(0, 0);
  oled->print(hdr);
  oled->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  // Data rows
  oled->setCursor(0, 12);
  char buf[24];
  snprintf(buf, sizeof(buf), "V:%5.1fV  I:%4.2fA", n.voltage, n.current);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "T:%4.1fC  H:%4.1f%%", n.temperature, n.humidity);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Bat:%4.1f%% Hi:%4.1f%%", n.batteryLevel, n.healthIndex);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "RSSI: %4.0f dBm", n.signalRssi);
  oled->println(buf);

  // Status bar at bottom
  oled->drawLine(0, 53, 128, 53, SSD1306_WHITE);
  oled->setCursor(0, 56);
  oled->print(F("STA: "));
  oled->print(n.status);

  // Node indicator dots bottom-right
  for (int i = 0; i < TOTAL_NODES; i++) {
    if (i == nodeIdx)
      oled->fillRect(100 + i * 5, 58, 3, 3, SSD1306_WHITE);
    else
      oled->drawRect(100 + i * 5, 58, 3, 3, SSD1306_WHITE);
  }

  oled->display();
}

// ============================================================
// PAGE 2 — AI DASHBOARD
// ============================================================
static void renderAiPage() {
  TransformerNode& n = nodes[nodeIdx];

  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SSD1306_WHITE);

  char hdr[22];
  snprintf(hdr, sizeof(hdr), "AI DASH  T%03d", n.id);
  oled->setCursor(0, 0); oled->print(hdr);
  oled->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  oled->setCursor(0, 12);
  char buf[24];
  snprintf(buf, sizeof(buf), "Score:  %.4f", n.aiScore);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Conf:   %.1f%%", n.confidence);
  oled->println(buf);

  // Confidence bar
  drawBar(14, 34, 100, 7, n.confidence);

  // XAI reason (truncated to fit)
  oled->setCursor(0, 44);
  char reason[22];
  strncpy(reason, n.aiReason, 21);
  reason[21] = '\0';
  oled->println(reason);

  oled->setCursor(0, 56);
  oled->print(F("-> "));
  oled->print(n.status);

  oled->display();
}

// ============================================================
// PAGE 3 — TRANSFORMER HEALTH (all 6 nodes)
// ============================================================
static void renderHealthPage() {
  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SSD1306_WHITE);
  oled->setCursor(0, 0);
  oled->println(F("TRANSFORMER HEALTH"));
  oled->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  oled->setCursor(0, 12);
  for (int i = 0; i < TOTAL_NODES; i++) {
    int hi = (int)nodes[i].healthIndex;
    const char* tag = hi > 90 ? "OK " : hi > 70 ? "WRN" : hi > 50 ? "URG" : "CRT";
    char buf[22];
    snprintf(buf, sizeof(buf), "T%03d %3d%% [%s] %s",
             nodes[i].id, hi, tag,
             nodes[i].comsActive ? "" : "OFF");
    oled->println(buf);
  }

  oled->display();
}

// ============================================================
// PAGE 4 — BATTERY & SIGNAL
// ============================================================
static void renderBatteryPage() {
  TransformerNode& n = nodes[nodeIdx];

  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SSD1306_WHITE);

  char hdr[22];
  snprintf(hdr, sizeof(hdr), "BAT+SIG  T%03d", n.id);
  oled->setCursor(0, 0); oled->print(hdr);
  oled->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  oled->setCursor(0, 12);
  char buf[24];
  snprintf(buf, sizeof(buf), "Bat: %.1f%%  Cyc: %d", n.batteryLevel, n.batteryCycles);
  oled->println(buf);

  // Battery bar with tip
  drawBar(0, 22, 100, 8, n.batteryLevel);
  oled->fillRect(100, 24, 4, 4, SSD1306_WHITE); // battery tip

  oled->setCursor(0, 34);
  snprintf(buf, sizeof(buf), "Health: %.1f%%", n.batteryHealth);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "RSSI: %4.0f dBm", n.signalRssi);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Loss: %.1f%%", n.packetLoss);
  oled->println(buf);

  // Day/Night
  DayNightMode dm = getDayNightMode();
  oled->setCursor(0, 56);
  oled->print(F("Env: "));
  oled->print(dm == MODE_DAY ? "DAY" : dm == MODE_NIGHT ? "NIGHT" : "DUSK");
  snprintf(buf, sizeof(buf), "  LDR: %d", getLdrRaw());
  oled->print(buf);

  oled->display();
}

// ============================================================
// PAGE 5 — CURRENT ALERTS (newest first, last 5)
// ============================================================
static void renderAlertsPage() {
  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SSD1306_WHITE);
  oled->setCursor(0, 0);
  oled->println(F("EVENT HISTORY LOGS"));
  oled->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  if (eventLogCount == 0) {
    oled->setCursor(0, 16);
    oled->println(F("  No events logged."));
  } else {
    // 6 rows of history log fit nicely (12px to 60px)
    int start = max(0, eventLogCount - 6);
    int y = 12;
    for (int i = eventLogCount - 1; i >= start; i--) {
      EventLogEntry& e = eventLog[i];
      char marker = '-';
      if (strcmp(e.severity, "EMERGENCY") == 0) marker = '!';
      else if (strcmp(e.severity, "CRITICAL") == 0) marker = 'X';
      else if (strcmp(e.severity, "WARNING") == 0) marker = '*';
      
      oled->setCursor(0, y);
      
      char shortEvt[8];
      if (strcmp(e.eventType, "SYSTEM INITIALIZED") == 0) strcpy(shortEvt, "INIT");
      else if (strcmp(e.eventType, "MESH LINK RECOVERED") == 0) strcpy(shortEvt, "MESH");
      else if (strcmp(e.eventType, "GRID: STORM SIGNAL DEGRADATION") == 0) strcpy(shortEvt, "STRM");
      else if (strcmp(e.eventType, "GRID: PEAK LOAD SURGE") == 0) strcpy(shortEvt, "SRGE");
      else if (strcmp(e.eventType, "GRID: HIGH HARMONIC DISTORTION") == 0) strcpy(shortEvt, "DIST");
      else if (strcmp(e.eventType, "GRID: VOLTAGE SAG DETECTION") == 0) strcpy(shortEvt, "SAG");
      else if (strcmp(e.eventType, "NODE RECOVERED") == 0) strcpy(shortEvt, "OK");
      else if (strcmp(e.eventType, "CABINET TAMPER") == 0) strcpy(shortEvt, "TAMP");
      else if (strcmp(e.eventType, "POWER THEFT") == 0) strcpy(shortEvt, "THFT");
      else if (strcmp(e.eventType, "OVERLOAD") == 0) strcpy(shortEvt, "OVLD");
      else if (strcmp(e.eventType, "OVERHEAT") == 0) strcpy(shortEvt, "TEMP");
      else if (strcmp(e.eventType, "BATTERY FAILURE") == 0) strcpy(shortEvt, "BATT");
      else if (strcmp(e.eventType, "COMM FAILURE") == 0) strcpy(shortEvt, "COMM");
      else if (strcmp(e.eventType, "OFFLINE") == 0) strcpy(shortEvt, "OFF");
      else {
        strncpy(shortEvt, e.eventType, 4);
        shortEvt[4] = '\0';
      }

      char row[24];
      if (e.nodeId == 0) {
        snprintf(row, sizeof(row), "[%c] SYS %s", marker, e.eventType);
      } else {
        snprintf(row, sizeof(row), "[%c] T%d %3.0fV %3.1fA %s", marker, e.nodeId, e.voltage, e.current, shortEvt);
      }
      row[21] = '\0';
      oled->print(row);
      y += 8;
    }
  }

  oled->display();
}

// ============================================================
// PAGE 6 — STATISTICS
// ============================================================
static void renderStatsPage() {
  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SSD1306_WHITE);
  oled->setCursor(0, 0);
  oled->println(F("GRID STATISTICS"));
  oled->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  int online = 0, normal = 0, warn = 0, crit = 0;
  for (int i = 0; i < TOTAL_NODES; i++) {
    if (nodes[i].comsActive) online++;
    if (strcmp(nodes[i].status, "NORMAL") == 0) normal++;
    else if (strcmp(nodes[i].status, "OVERLOAD") == 0 ||
             strcmp(nodes[i].status, "OVERHEAT") == 0) warn++;
    else if (strcmp(nodes[i].status, "NORMAL") != 0)  crit++;
  }

  oled->setCursor(0, 12);
  char buf[24];
  snprintf(buf, sizeof(buf), "Online:   %d / %d", online, TOTAL_NODES);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Normal:   %d", normal);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Warnings: %d", warn);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Critical: %d", crit);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Events:   %d", eventLogCount);
  oled->println(buf);

  oled->display();
}

// ============================================================
// PAGE 7 — SYSTEM INFORMATION
// ============================================================
static void renderSystemPage() {
  SystemTelemetry sys = getSystemTelemetry();

  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SSD1306_WHITE);
  oled->setCursor(0, 0);
  oled->println(F("SYSTEM INFORMATION"));
  oled->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  oled->setCursor(0, 12);
  char buf[24];
  oled->print(F("FW: ")); oled->println(sys.firmwareVersion);
  snprintf(buf, sizeof(buf), "CPU: %u MHz", sys.cpuFreqMhz);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Heap: %u B", sys.freeHeap);
  oled->println(buf);
  snprintf(buf, sizeof(buf), "Nodes: %d", TOTAL_NODES);
  oled->println(buf);

  unsigned long secs = sys.uptimeMs / 1000;
  unsigned long hrs  = secs / 3600;
  unsigned long mins = (secs % 3600) / 60;
  snprintf(buf, sizeof(buf), "Up: %02luh%02lum%02lus",
           hrs, mins, secs % 60);
  oled->println(buf);

  // Show encoder fault selection at bottom (useful in manual mode)
  oled->drawLine(0, 53, 128, 53, SSD1306_WHITE);
  oled->setCursor(0, 56);
  oled->print(F("FLT:"));
  oled->print(FAULT_NAMES[getEncoderFaultIndex()]);

  oled->display();
}

static void renderOled2() {
  if (!oled2OK || !oled2) return;
  oled2->clearDisplay();
  oled2->setTextSize(1);
  oled2->setTextColor(SSD1306_WHITE);
  oled2->setCursor(0, 0);
  oled2->println(F("LIVE EVENT LOG"));
  oled2->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  if (eventLogCount == 0) {
    oled2->setCursor(0, 16);
    oled2->println(F("  No events logged."));
  } else {
    int start = max(0, eventLogCount - 6);
    int y = 12;
    for (int i = eventLogCount - 1; i >= start; i--) {
      EventLogEntry& e = eventLog[i];
      char marker = '-';
      if (strcmp(e.severity, "EMERGENCY") == 0) marker = '!';
      else if (strcmp(e.severity, "CRITICAL") == 0) marker = 'X';
      else if (strcmp(e.severity, "WARNING") == 0) marker = '*';
      
      oled2->setCursor(0, y);
      
      char shortEvt[8];
      if (strcmp(e.eventType, "SYSTEM INITIALIZED") == 0) strcpy(shortEvt, "INIT");
      else if (strcmp(e.eventType, "MESH LINK RECOVERED") == 0) strcpy(shortEvt, "MESH");
      else if (strcmp(e.eventType, "GRID: STORM SIGNAL DEGRADATION") == 0) strcpy(shortEvt, "STRM");
      else if (strcmp(e.eventType, "GRID: PEAK LOAD SURGE") == 0) strcpy(shortEvt, "SRGE");
      else if (strcmp(e.eventType, "GRID: HIGH HARMONIC DISTORTION") == 0) strcpy(shortEvt, "DIST");
      else if (strcmp(e.eventType, "GRID: VOLTAGE SAG DETECTION") == 0) strcpy(shortEvt, "SAG");
      else if (strcmp(e.eventType, "NODE RECOVERED") == 0) strcpy(shortEvt, "OK");
      else if (strcmp(e.eventType, "CABINET TAMPER") == 0) strcpy(shortEvt, "TAMP");
      else if (strcmp(e.eventType, "POWER THEFT") == 0) strcpy(shortEvt, "THFT");
      else if (strcmp(e.eventType, "OVERLOAD") == 0) strcpy(shortEvt, "OVLD");
      else if (strcmp(e.eventType, "OVERHEAT") == 0) strcpy(shortEvt, "TEMP");
      else if (strcmp(e.eventType, "BATTERY FAILURE") == 0) strcpy(shortEvt, "BATT");
      else if (strcmp(e.eventType, "COMM FAILURE") == 0) strcpy(shortEvt, "COMM");
      else if (strcmp(e.eventType, "OFFLINE") == 0) strcpy(shortEvt, "OFF");
      else {
        strncpy(shortEvt, e.eventType, 4);
        shortEvt[4] = '\0';
      }

      char row[24];
      if (e.nodeId == 0) {
        snprintf(row, sizeof(row), "[%c] SYS %s", marker, shortEvt);
      } else {
        snprintf(row, sizeof(row), "[%c] T%d %3.0fV %3.1fA %s", marker, e.nodeId, e.voltage, e.current, shortEvt);
      }
      row[21] = '\0';
      oled2->print(row);
      y += 8;
    }
  }
  oled2->display();
}

static void renderOled3() {
  if (!oled3OK || !oled3) return;
  int dIdx = nodeIdx;
  if (millis() - lastPotTuneTime < 10000) {
    dIdx = PHYSICAL_NODE_ID - 1; // Prioritize physical node T001 on tuning
  }
  TransformerNode& n = nodes[dIdx];
  oled3->clearDisplay();
  oled3->setTextSize(1);
  oled3->setTextColor(SSD1306_WHITE);

  char hdr[22];
  snprintf(hdr, sizeof(hdr), "AI MONITOR T00%d", n.id);
  oled3->setCursor(0, 0); oled3->print(hdr);
  oled3->drawLine(0, 9, 128, 9, SSD1306_WHITE);

  oled3->setCursor(0, 12);
  char buf[24];
  snprintf(buf, sizeof(buf), "Anomaly Index: %.3f", n.aiScore);
  oled3->println(buf);
  snprintf(buf, sizeof(buf), "AI Conf:      %.1f%%", n.confidence);
  oled3->println(buf);

  // Confidence bar
  drawBar(14, 32, 100, 6, n.confidence);

  // Status
  oled3->setCursor(0, 40);
  oled3->print(F("Status: "));
  oled3->print(n.status);

  // Reason
  oled3->setCursor(0, 50);
  char reason[22];
  strncpy(reason, n.aiReason, 21);
  reason[21] = '\0';
  oled3->print(F("Rsn: ")); oled3->println(reason);

  oled3->display();
}

// ============================================================
// Main update — called every 500ms from loop()
// ============================================================
void updateOledDisplay() {
  unsigned long now = millis();

  // 1. Render OLED 2 & OLED 3 (Dedicated screens)
  renderOled2();
  renderOled3();

  // 2. Render Main OLED 1 (rotating carousel, skipping dedicated screens)
  if (!oledOK || !oled) return;

  // If a new event occurred in the last 4 seconds, show real-time notification override
  if (lastAlertTime > 0 && (now - lastAlertTime < 4000)) {
    bool flash = ((now - lastAlertTime) / 300) % 2 == 0;
    
    oled->clearDisplay();
    oled->setTextColor(SSD1306_WHITE);
    oled->drawRect(0, 0, 128, 64, SSD1306_WHITE);
    
    if (strcmp(lastAlertSeverity, "INFO") == 0) {
      // Info notification banner
      oled->fillRect(2, 2, 124, 11, SSD1306_WHITE);
      oled->setTextColor(SSD1306_BLACK);
      oled->setTextSize(1);
      oled->setCursor(6, 4);
      oled->print(F("SYSTEM NOTIFICATION"));
    } else {
      // High-priority alert banner (flashing)
      if (flash) {
        oled->fillRect(2, 2, 124, 11, SSD1306_WHITE);
        oled->setTextColor(SSD1306_BLACK);
      } else {
        oled->setTextColor(SSD1306_WHITE);
      }
      oled->setTextSize(1);
      oled->setCursor(6, 4);
      oled->print(F("!!! REAL-TIME ALERT !!!"));
    }
    
    oled->setTextColor(SSD1306_WHITE);
    oled->setTextSize(1);
    
    // Node details
    oled->setCursor(6, 18);
    if (lastAlertNodeId == 0) {
      oled->print(F("Source: GRID SYSTEM"));
    } else {
      oled->print(F("Source: Node T00"));
      oled->print(lastAlertNodeId);
      if (lastAlertNodeId == PHYSICAL_NODE_ID) {
        oled->print(F(" (PHY)"));
      } else {
        oled->print(F(" (VRT)"));
      }
    }
    
    // Severity level
    oled->setCursor(6, 29);
    oled->print(F("Level:  "));
    oled->print(lastAlertSeverity);
    
    // Live Amps and Volts
    if (lastAlertNodeId > 0) {
      oled->setCursor(6, 40);
      char valBuf[24];
      snprintf(valBuf, sizeof(valBuf), "V:%5.1fV  I:%4.2fA", lastAlertVoltage, lastAlertCurrent);
      oled->print(valBuf);
    }
    
    // Event text
    oled->setCursor(6, 52);
    oled->print(F("Evt:"));
    oled->print(lastAlertText);
    
    oled->display();
    return;
  }

  // Auto-rotate (pages 1-7, skipping AI page 2 and Alerts page 5 since they are now dedicated screens)
  if (now - lastAutoChange > OLED_ROTATION_INTERVAL) {
    currentPage++;
    if (currentPage >= OLED_PAGE_COUNT) currentPage = OLED_PAGE_NODE;
    if (currentPage == OLED_PAGE_AI) currentPage = OLED_PAGE_HEALTH;
    if (currentPage == OLED_PAGE_ALERTS) currentPage = OLED_PAGE_STATS;
    lastAutoChange = now;
  }

  switch (currentPage) {
    case OLED_PAGE_NODE:    renderNodePage();    break;
    case OLED_PAGE_AI:      renderAiPage();      break; // Safe fallback
    case OLED_PAGE_HEALTH:  renderHealthPage();  break;
    case OLED_PAGE_BATTERY: renderBatteryPage(); break;
    case OLED_PAGE_ALERTS:  renderAlertsPage();  break; // Safe fallback
    case OLED_PAGE_STATS:   renderStatsPage();   break;
    case OLED_PAGE_SYSTEM:  renderSystemPage();  break;
    default:                renderNodePage();    break;
  }
}
