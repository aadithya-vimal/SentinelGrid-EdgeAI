#include "alarm.h"
#include "node.h"
#include "config.h"
#include "rgb.h"

static AlarmSeverity  lastSeverity   = ALARM_NORMAL;
static unsigned long  alarmStartTime = 0;
static unsigned long  lastBuzzerTick = 0;
static unsigned long  lastBlinkTick  = 0;
static bool           buzzerOn       = false;
static bool           blinkState     = false;

// -------------------------------------------------------
void initializeAlarms() {
  pinMode(PIN_LED_GREEN,  OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED,    OUTPUT);
  pinMode(PIN_BUZZER,     OUTPUT);

  digitalWrite(PIN_LED_GREEN,  LOW);
  digitalWrite(PIN_LED_YELLOW, LOW);
  digitalWrite(PIN_LED_RED,    LOW);
  digitalWrite(PIN_BUZZER,     LOW);  // Safe — no tone() / LEDC at boot
  alarmStartTime = 0;
}

// -------------------------------------------------------
// NOTE: tone()/noTone() trigger LEDC errors in Wokwi.
// Use raw digitalWrite() for the buzzer instead — the
// wokwi-buzzer component responds to digital HIGH/LOW.
// -------------------------------------------------------
void updateAlarms() {
  AlarmSeverity sev = ALARM_NORMAL;
  bool commFail     = false;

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

  if (sev != lastSeverity) {
    if (sev > ALARM_NORMAL) alarmStartTime = millis();
    lastSeverity = sev;
  }

  unsigned long now        = millis();
  bool          buzzActive = (sev > ALARM_NORMAL) &&
                             (now - alarmStartTime < BUZZER_SILENCE_TIMEOUT);

  switch (sev) {

    // ---- EMERGENCY: red blink + fast buzz ----
    case ALARM_EMERGENCY:
      if (now - lastBlinkTick > 200) {
        blinkState    = !blinkState;
        lastBlinkTick = now;
      }
      digitalWrite(PIN_LED_GREEN,  LOW);
      digitalWrite(PIN_LED_YELLOW, LOW);
      digitalWrite(PIN_LED_RED,    blinkState ? HIGH : LOW);
      setRgbColor(blinkState ? RGB_RED : RGB_OFF, 100);

      if (buzzActive) {
        if (now - lastBuzzerTick > 150) {
          buzzerOn       = !buzzerOn;
          lastBuzzerTick = now;
          digitalWrite(PIN_BUZZER, buzzerOn ? HIGH : LOW);
        }
      } else {
        digitalWrite(PIN_BUZZER, LOW);
      }
      break;

    // ---- CRITICAL: solid red + rapid pulse buzz ----
    case ALARM_CRITICAL:
      digitalWrite(PIN_LED_GREEN,  LOW);
      digitalWrite(PIN_LED_YELLOW, LOW);
      digitalWrite(PIN_LED_RED,    HIGH);
      setRgbColor(commFail ? RGB_PURPLE : RGB_RED, 80);

      if (buzzActive) {
        if (now - lastBuzzerTick > 120) {
          buzzerOn       = !buzzerOn;
          lastBuzzerTick = now;
          digitalWrite(PIN_BUZZER, buzzerOn ? HIGH : LOW);
        }
      } else {
        digitalWrite(PIN_BUZZER, LOW);
      }
      break;

    // ---- WARNING: yellow + slow intermittent beep ----
    case ALARM_WARNING:
      digitalWrite(PIN_LED_GREEN,  LOW);
      digitalWrite(PIN_LED_YELLOW, HIGH);
      digitalWrite(PIN_LED_RED,    LOW);
      setRgbColor(RGB_ORANGE, 60);

      if (buzzActive) {
        if (buzzerOn) {
          if (now - lastBuzzerTick > 200) {
            digitalWrite(PIN_BUZZER, LOW);
            buzzerOn       = false;
            lastBuzzerTick = now;
          }
        } else {
          if (now - lastBuzzerTick > 900) {
            digitalWrite(PIN_BUZZER, HIGH);
            buzzerOn       = true;
            lastBuzzerTick = now;
          }
        }
      } else {
        digitalWrite(PIN_BUZZER, LOW);
      }
      break;

    // ---- NORMAL: green steady ----
    case ALARM_NORMAL:
    default:
      digitalWrite(PIN_LED_GREEN,  HIGH);
      digitalWrite(PIN_LED_YELLOW, LOW);
      digitalWrite(PIN_LED_RED,    LOW);
      digitalWrite(PIN_BUZZER,     LOW);
      setRgbColor(RGB_GREEN, 30);
      break;
  }
}
