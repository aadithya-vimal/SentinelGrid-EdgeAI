#include "alarm.h"
#include "node.h"
#include "config.h"
#include "rgb.h"

static AlarmSeverity  lastSeverity    = ALARM_NORMAL;
static unsigned long  alarmStartTime  = 0;
static unsigned long  lastBuzzerTick  = 0;
static unsigned long  lastBlinkTick   = 0;
static bool           buzzerOn        = false;
static bool           blinkState      = false;

// -------------------------------------------------------
void initializeAlarms() {
  pinMode(PIN_LED_GREEN,  OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED,    OUTPUT);
  pinMode(PIN_BUZZER,     OUTPUT);

  digitalWrite(PIN_LED_GREEN,  LOW);
  digitalWrite(PIN_LED_YELLOW, LOW);
  digitalWrite(PIN_LED_RED,    LOW);
  digitalWrite(PIN_BUZZER,     LOW);   // Safe init — no tone() call at boot
  alarmStartTime = 0;
}

// -------------------------------------------------------
void updateAlarms() {
  // --- Compute highest severity across all nodes ---
  AlarmSeverity sev  = ALARM_NORMAL;
  bool commFail      = false;
  bool meshRecovery  = false;

  for (int i = 0; i < TOTAL_NODES; i++) {
    if (strcmp(nodes[i].status, "CABINET TAMPER") == 0) {
      sev = ALARM_EMERGENCY; break;
    } else if (strcmp(nodes[i].status, "POWER THEFT") == 0 ||
               strcmp(nodes[i].status, "BATTERY FAILURE") == 0) {
      if (sev < ALARM_CRITICAL) sev = ALARM_CRITICAL;
    } else if (strcmp(nodes[i].status, "COMM FAILURE") == 0 ||
               strcmp(nodes[i].status, "OFFLINE") == 0) {
      if (sev < ALARM_CRITICAL) sev = ALARM_CRITICAL;
      commFail = true;
    } else if (strcmp(nodes[i].status, "OVERLOAD") == 0 ||
               strcmp(nodes[i].status, "OVERHEAT") == 0) {
      if (sev < ALARM_WARNING) sev = ALARM_WARNING;
    }
  }

  // Track when a new alarm starts (for buzzer auto-silence)
  if (sev != lastSeverity) {
    if (sev > ALARM_NORMAL) alarmStartTime = millis();
    lastSeverity = sev;
  }

  unsigned long now        = millis();
  bool          buzzActive = (sev > ALARM_NORMAL) &&
                             (now - alarmStartTime < BUZZER_SILENCE_TIMEOUT);

  // ---- Drive LEDs, RGB, Buzzer ----
  switch (sev) {

    case ALARM_EMERGENCY:
      digitalWrite(PIN_LED_YELLOW, LOW);
      if (now - lastBlinkTick > 200) {
        blinkState = !blinkState;
        lastBlinkTick = now;
      }
      digitalWrite(PIN_LED_GREEN, LOW);
      digitalWrite(PIN_LED_RED, blinkState ? HIGH : LOW);
      setRgbColor(blinkState ? RGB_RED : RGB_OFF, 100);
      if (buzzActive) {
        if (now - lastBuzzerTick > 150) {
          buzzerOn = !buzzerOn;
          lastBuzzerTick = now;
          tone(PIN_BUZZER, buzzerOn ? 880 : 988);
        }
      } else {
        noTone(PIN_BUZZER);
      }
      break;

    case ALARM_CRITICAL:
      digitalWrite(PIN_LED_GREEN,  LOW);
      digitalWrite(PIN_LED_YELLOW, LOW);
      digitalWrite(PIN_LED_RED,    HIGH);
      setRgbColor(commFail ? RGB_PURPLE : RGB_RED, 80);
      if (buzzActive) {
        if (now - lastBuzzerTick > 100) {
          buzzerOn = !buzzerOn;
          lastBuzzerTick = now;
          if (buzzerOn) tone(PIN_BUZZER, 1000);
          else          noTone(PIN_BUZZER);
        }
      } else {
        noTone(PIN_BUZZER);
      }
      break;

    case ALARM_WARNING:
      digitalWrite(PIN_LED_GREEN,  LOW);
      digitalWrite(PIN_LED_YELLOW, HIGH);
      digitalWrite(PIN_LED_RED,    LOW);
      setRgbColor(RGB_ORANGE, 60);
      if (buzzActive) {
        if (buzzerOn) {
          if (now - lastBuzzerTick > 200) {
            noTone(PIN_BUZZER);
            buzzerOn = false;
            lastBuzzerTick = now;
          }
        } else {
          if (now - lastBuzzerTick > 800) {
            tone(PIN_BUZZER, 600);
            buzzerOn = true;
            lastBuzzerTick = now;
          }
        }
      } else {
        noTone(PIN_BUZZER);
      }
      break;

    case ALARM_NORMAL:
    default:
      digitalWrite(PIN_LED_GREEN,  HIGH);
      digitalWrite(PIN_LED_YELLOW, LOW);
      digitalWrite(PIN_LED_RED,    LOW);
      setRgbColor(RGB_GREEN, 30);
      noTone(PIN_BUZZER);
      break;
  }
}
