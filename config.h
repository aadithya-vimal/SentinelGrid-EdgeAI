#ifndef CONFIG_H
#define CONFIG_H

// ============================================================
// SENTINELGRID v2.0 — SYSTEM CONFIGURATION
// ============================================================

#define FIRMWARE_VERSION "v2.0.0"
#define TOTAL_NODES      6
#define PHYSICAL_NODE_ID 1

// ============================================================
// TIMING (ms)
// ============================================================
#define UPDATE_INTERVAL        1000   // Sensor read + AI inference rate
#define EVENT_INTERVAL         12000  // Auto-event simulation rate
#define DASHBOARD_INTERVAL     1000   // Serial dashboard refresh rate
#define OLED_ROTATION_INTERVAL 3000   // Auto page-rotation period
#define DETAIL_ROTATION_INTERVAL 4000 // Node detail auto-cycle period
#define BUZZER_SILENCE_TIMEOUT 5000   // Buzzer auto-mute after alarm

// ============================================================
// EXISTING PINS — UNCHANGED
// ============================================================
#define PIN_POT_VOLTAGE    35   // ADC: Voltage potentiometer
#define PIN_POT_CURRENT    34   // ADC: Current potentiometer
#define PIN_DHT            15   // DHT22 data
#define PIN_TAMPER_BTN     4    // Push button 1 — tamper detection
#define PIN_LED_GREEN      18   // Redundancy: green LED
#define PIN_LED_YELLOW     19   // Redundancy: yellow LED
#define PIN_LED_RED        21   // Redundancy: red LED
#define PIN_BUZZER         23   // Active buzzer

// I2C bus (shared: OLED 0x3C, INA219 0x40)
#define PIN_OLED_SDA       22
#define PIN_OLED_SCL       25
#define OLED_SCREEN_WIDTH  128
#define OLED_SCREEN_HEIGHT 64
#define OLED_RESET         -1
#define OLED_I2C_ADDRESS   0x3C

// ============================================================
// NEW PINS — v2.0
// ============================================================
#define PIN_NEOPIXEL       16   // WS2812 RGB LED data
#define PIN_BTN_PAGE       5    // Push button 2 — manual OLED page cycle
#define PIN_SLIDE_SWITCH   13   // Slide switch — AUTO(LOW)/MANUAL(HIGH) mode
#define PIN_ENC_CLK        26   // Rotary encoder CLK (A signal)
#define PIN_ENC_DT         27   // Rotary encoder DT (B signal)
#define PIN_ENC_SW         14   // Rotary encoder push button
#define PIN_LDR            32   // LDR photoresistor analog input

// ============================================================
// NEOPIXEL CONFIG
// ============================================================
#define NEOPIXEL_COUNT     1    // Single RGB LED

// ============================================================
// OLED PAGE DEFINITIONS
// ============================================================
#define OLED_PAGE_COUNT    8
#define OLED_PAGE_BOOT     0
#define OLED_PAGE_NODE     1
#define OLED_PAGE_AI       2
#define OLED_PAGE_HEALTH   3
#define OLED_PAGE_BATTERY  4
#define OLED_PAGE_ALERTS   5
#define OLED_PAGE_STATS    6
#define OLED_PAGE_SYSTEM   7

// ============================================================
// THRESHOLDS & CALIBRATION
// ============================================================
#define NORMAL_VOLTAGE_MIN          215.0f
#define NORMAL_VOLTAGE_MAX          245.0f
#define OVERLOAD_CURRENT_THRESHOLD  6.0f
#define CRITICAL_TEMP_THRESHOLD     50.0f
#define BATTERY_DISCHARGE_RATE      0.04f   // % per update cycle
#define BATTERY_CHARGE_RATE         0.08f   // % per update cycle
#define BATTERY_LOW_THRESHOLD       15.0f
#define LDR_NIGHT_THRESHOLD         1500    // ADC < this = night/dusk

#endif // CONFIG_H