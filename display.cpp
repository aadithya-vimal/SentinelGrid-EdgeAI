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
static Adafruit_SSD1306* oled          = nullptr;
static bool              oledOK        = false;
static int               currentPage   = OLED_PAGE_NODE;
static unsigned long     lastAutoChange = 0;
static int               nodeIdx       = 0;         // Rotates node detail
static unsigned long     lastNodeCycle = 0;

// ============================================================
// Init
// ============================================================
void setupDisplay() {
  Serial.println(F("[DISPLAY] Wire.begin...")); Serial.flush();
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);

  Serial.println(F("[DISPLAY] Creating SSD1306...")); Serial.flush();
  oled = new Adafruit_SSD1306(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, OLED_RESET);

  Serial.println(F("[DISPLAY] oled->begin...")); Serial.flush();
  if (oled && oled->begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS, true, false)) {
    oledOK = true;
    oled->clearDisplay();
    oled->display();
    Serial.println(F("[DISPLAY] OLED OK"));
  } else {
    Serial.println(F("[DISPLAY] OLED FAILED — headless mode"));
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
  TransformerNode& n = nodes[nodeIdx];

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
      char src[8];
      if (e.nodeId == 0) {
        strcpy(src, "SYS");
      } else {
        snprintf(src, sizeof(src), "T%d", e.nodeId);
      }
      
      char row[24];
      snprintf(row, sizeof(row), "[%c] %-3s %s", marker, src, e.eventType);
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

// ============================================================
// Main update — called every 500ms from loop()
// ============================================================
void updateOledDisplay() {
  if (!oledOK || !oled) return;

  unsigned long now = millis();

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
    
    // Event text
    oled->setCursor(6, 42);
    oled->print(F("Event:"));
    oled->setCursor(6, 52);
    oled->print(lastAlertText);
    
    oled->display();
    return;
  }

  // Auto-rotate (pages 1-7, never back to boot page 0)
  if (now - lastAutoChange > OLED_ROTATION_INTERVAL) {
    currentPage++;
    if (currentPage >= OLED_PAGE_COUNT) currentPage = OLED_PAGE_NODE;
    lastAutoChange = now;
  }

  switch (currentPage) {
    case OLED_PAGE_NODE:    renderNodePage();    break;
    case OLED_PAGE_AI:      renderAiPage();      break;
    case OLED_PAGE_HEALTH:  renderHealthPage();  break;
    case OLED_PAGE_BATTERY: renderBatteryPage(); break;
    case OLED_PAGE_ALERTS:  renderAlertsPage();  break;
    case OLED_PAGE_STATS:   renderStatsPage();   break;
    case OLED_PAGE_SYSTEM:  renderSystemPage();  break;
    default:                renderNodePage();    break;
  }
}
