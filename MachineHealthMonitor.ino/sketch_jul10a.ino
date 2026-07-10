/* =============================================================================
   INDUSTRIAL MACHINE HEALTH MONITORING & PREDICTIVE MAINTENANCE SYSTEM
   =============================================================================
   Board        : ESP32 DevKit V1 (38 pin)
   Display      : 3.5" SPI TFT, ILI9488 driver, 480x320, via TFT_eSPI (Bodmer)
   Touch        : XPT2046 resistive touch controller
   Sensors      : ADXL345 (I2C vibration), DS18B20 (temperature),
                  ACS712 5A (current, analog)
   Alarm        : Active buzzer
   Connectivity : WiFi + ThingsBoard Cloud (HTTPS REST telemetry API)

   REQUIRED LIBRARIES (Install via Arduino IDE Library Manager):
     - TFT_eSPI                 by Bodmer
     - XPT2046_Touchscreen      by Paul Stoffregen
     - Adafruit ADXL345         by Adafruit
     - Adafruit Unified Sensor  by Adafruit
     - OneWire                  by Jim Studt / Paul Stoffregen et al.
     - DallasTemperature        by Miles Burton
     - ArduinoJson              by Benoit Blanchon (v6.x)

   IMPORTANT: You must configure TFT_eSPI's User_Setup.h (provided separately)
   BEFORE compiling this sketch, or the display will not work correctly.

   
   ============================================================================= */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ArduinoJson.h>

// =============================================================================
// WIFI & THINGSBOARD CONFIGURATION
// =============================================================================
const char* WIFI_SSID     = "*******";
const char* WIFI_PASSWORD = "*********";

const char* TB_SERVER   = "thingsboard.cloud";
const char* TB_TOKEN    = "**********";
const int   TB_PORT     = ***;

// =============================================================================
// PIN DEFINITIONS
// =============================================================================
// TFT pins (TFT_MOSI, TFT_MISO, TFT_SCLK, TFT_CS, TFT_DC, TFT_RST) are
// configured inside TFT_eSPI's User_Setup.h, not here.

// Touch controller (shares SPI bus with TFT: MOSI 23 / MISO 19 / SCK 18)
#define T_CS_PIN   33
#define T_IRQ_PIN  36

// ADXL345 vibration sensor (I2C)
#define I2C_SDA 21
#define I2C_SCL 22

// DS18B20 temperature sensor (OneWire)
#define ONE_WIRE_PIN 32

// ACS712 current sensor (analog)
#define ACS712_PIN 34

// Active buzzer
#define BUZZER_PIN 13

// =============================================================================
// SENSOR SCALING CONSTANTS
// =============================================================================
const float ADC_VREF               = 3.3;    // ESP32 ADC reference voltage
const int   ADC_RESOLUTION         = 4095;    // 12-bit ADC
const int   ACS712_SAMPLES         = 200;     // averaging samples
const float ACS712_SENSITIVITY     = 0.185;   // V per A, for 5A module
const float ACS712_ZERO_VOLTAGE    = 1.65;    // adjust to match your divider

const float VIBRATION_SCALE        = 50.0;    // scales g-deviation to display index

// =============================================================================
// STATUS THRESHOLDS
// =============================================================================
const float TEMP_WARN_MIN = 40.0, TEMP_CRIT_MIN = 60.0;
const float CURR_WARN_MIN = 2.0,  CURR_CRIT_MIN = 3.0;
const float VIB_WARN_MIN  = 30.0, VIB_CRIT_MIN  = 40.0;

// =============================================================================
// GLOBAL OBJECTS
// =============================================================================
TFT_eSPI tft = TFT_eSPI();
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen touch(T_CS_PIN, T_IRQ_PIN);

Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);

OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature dsSensors(&oneWire);

// =============================================================================
// TOUCH CALIBRATION VALUES
// =============================================================================
const int TOUCH_X_MIN = 482;
const int TOUCH_X_MAX = 3608;
const int TOUCH_Y_MIN = 405;
const int TOUCH_Y_MAX = 3482;

// =============================================================================
// SENSOR / STATE VARIABLES
// =============================================================================
float g_temperature   = 0.0;
float g_current       = 0.0;
float g_vibration     = 0.0;
int   g_wifiRSSI      = 0;
unsigned long g_uptimeSeconds = 0;
int   g_healthPercent = 100;

enum MachineStatus { HEALTHY, WARNING, CRITICAL };
MachineStatus g_status = HEALTHY;
MachineStatus g_lastDrawnStatus = (MachineStatus)-1; // force first draw

bool g_wifiConnected = false;
bool g_tbConnected   = false;
bool g_lastWifiDrawn  = false;
bool g_lastTbDrawn    = false;

// Previous values, used to avoid unnecessary redraws (flicker reduction)
float g_prevTemp = -1000, g_prevCurrent = -1000, g_prevVibration = -1000;
unsigned long g_prevUptime = 0xFFFFFFFF;
int g_prevHealth = -1;

// Timing
unsigned long lastSensorRead   = 0;
unsigned long lastDisplayTick  = 0;
unsigned long lastTelemetryTx  = 0;
unsigned long lastSerialPrint  = 0;
unsigned long lastBuzzerToggle = 0;
unsigned long lastWifiCheck    = 0;
bool buzzerToneState = false;

// =============================================================================
// LAYOUT CONSTANTS (480 x 320 landscape)
// =============================================================================
#define COLOR_BG        TFT_BLACK
#define COLOR_TITLEBAR  0x0410      // dark industrial blue
#define COLOR_CARD      0x18E3      // dark slate for card backgrounds
#define COLOR_CARD_EDGE 0x39C7      // card border
#define COLOR_TEXT      TFT_WHITE
#define COLOR_LABEL     0xAD75      // light grey label text
#define COLOR_GREEN     0x07E0
#define COLOR_YELLOW    0xFFE0
#define COLOR_RED       0xF800

struct CardRect { int x, y, w, h; };
CardRect cardTemp   = {10,  40, 150, 80};
CardRect cardCurr   = {170, 40, 150, 80};
CardRect cardVib    = {330, 40, 140, 80};
CardRect cardStatus = {10, 130, 150, 60};
CardRect cardWifi   = {170, 130, 150, 60};
CardRect cardTb     = {330, 130, 140, 60};
CardRect cardUptime = {10, 200, 230, 55};
CardRect cardHealth = {250, 200, 220, 55};

// =============================================================================
// FUNCTION PROTOTYPES
// =============================================================================
void connectWiFi();
void connectThingsBoard();
void drawDashboard();
void updateDashboard();
void readTemperature();
void readCurrent();
void readVibration();
void updateStatus();
void sendTelemetry();
void handleBuzzer();
void printSerialStatus();
void drawCard(CardRect r, const char* title);
void drawRoundedCardBg(CardRect r);
uint16_t statusColor(MachineStatus s);
const char* statusText(MachineStatus s);

// =============================================================================
// SETUP
// =============================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Industrial Machine Health Monitor Booting ===");

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // ---------------- TFT init ----------------
  tft.init();
  tft.setRotation(1); // landscape
  tft.fillScreen(COLOR_BG);

  // ---------------- Touch init ----------------
  touchSPI.begin(18, 19, 23, T_CS_PIN); // SCK, MISO, MOSI, SS
  touch.begin(touchSPI);
  touch.setRotation(1);

  // ---------------- I2C / ADXL345 init ----------------
  Wire.begin(I2C_SDA, I2C_SCL);
  if (!accel.begin()) {
    Serial.println("ERROR: ADXL345 not detected. Check wiring.");
  } else {
    accel.setRange(ADXL345_RANGE_4_G);
    Serial.println("ADXL345 initialized.");
  }

  // ---------------- DS18B20 init ----------------
  dsSensors.begin();
  Serial.print("DS18B20 devices found: ");
  Serial.println(dsSensors.getDeviceCount());

  // ---------------- ADC config ----------------
  analogReadResolution(12);
  analogSetPinAttenuation(ACS712_PIN, ADC_11db); // allows full 0-3.3V range

  // ---------------- Draw static dashboard ----------------
  drawDashboard();

  // ---------------- Network ----------------
  connectWiFi();
  connectThingsBoard();

  lastSensorRead  = millis();
  lastDisplayTick = millis();
  lastTelemetryTx = millis();
  lastSerialPrint = millis();
  lastWifiCheck   = millis();
}

// =============================================================================
// MAIN LOOP
// =============================================================================
void loop() {
  unsigned long now = millis();

  // ---- Read sensors + update logic every 500 ms ----
  if (now - lastSensorRead >= 500) {
    lastSensorRead = now;
    readTemperature();
    readCurrent();
    readVibration();
    updateStatus();
    g_uptimeSeconds = now / 1000UL;
    g_wifiRSSI = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
  }

  // ---- Refresh only changed values on screen every 500 ms ----
  if (now - lastDisplayTick >= 500) {
    lastDisplayTick = now;
    updateDashboard();
  }

  // ---- Buzzer pattern handling (non-blocking) ----
  handleBuzzer();

  // ---- Check WiFi connection every 5 s, reconnect if needed ----
  if (now - lastWifiCheck >= 5000) {
    lastWifiCheck = now;
    if (WiFi.status() != WL_CONNECTED) {
      g_wifiConnected = false;
      Serial.println("WiFi disconnected. Reconnecting...");
      connectWiFi();
    } else {
      g_wifiConnected = true;
    }
  }

  // ---- Send telemetry to ThingsBoard every 1 s ----
  if (now - lastTelemetryTx >= 1000) {
    lastTelemetryTx = now;
    sendTelemetry();
  }

  // ---- Print serial status every 1 s ----
  if (now - lastSerialPrint >= 1000) {
    lastSerialPrint = now;
    printSerialStatus();
  }
}

// =============================================================================
// WIFI CONNECTION
// =============================================================================
void connectWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
    delay(300);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    g_wifiConnected = true;
    Serial.println();
    Serial.print("WiFi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    g_wifiConnected = false;
    Serial.println();
    Serial.println("WiFi connection FAILED. Will retry in background.");
  }
}

// =============================================================================
// THINGSBOARD CONNECTION CHECK
// =============================================================================
void connectThingsBoard() {
  if (!g_wifiConnected) {
    g_tbConnected = false;
    Serial.println("Skipping ThingsBoard check: WiFi not connected.");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure(); // skip certificate validation (embedded-friendly)

  HTTPClient http;
  String url = "https://" + String(TB_SERVER) + "/api/v1/" + String(TB_TOKEN) + "/telemetry";

  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  StaticJsonDocument<64> testDoc;
  testDoc["status"] = "connecting";
  String payload;
  serializeJson(testDoc, payload);

  int httpCode = http.POST(payload);
  if (httpCode == 200) {
    g_tbConnected = true;
    Serial.println("ThingsBoard connection verified.");
  } else {
    g_tbConnected = false;
    Serial.print("ThingsBoard connection check failed, HTTP code: ");
    Serial.println(httpCode);
  }
  http.end();
}

// =============================================================================
// SENSOR READING FUNCTIONS
// =============================================================================
void readTemperature() {
  dsSensors.requestTemperatures();
  float t = dsSensors.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C || t < -50 || t > 150) {
    Serial.println("WARNING: DS18B20 read error, keeping last value.");
    return;
  }
  g_temperature = t;
}

void readCurrent() {
  long sum = 0;
  for (int i = 0; i < ACS712_SAMPLES; i++) {
    sum += analogRead(ACS712_PIN);
    delayMicroseconds(100);
  }
  float avgADC = (float)sum / ACS712_SAMPLES;
  float voltage = (avgADC / ADC_RESOLUTION) * ADC_VREF;
  float amps = (voltage - ACS712_ZERO_VOLTAGE) / ACS712_SENSITIVITY;

  // Simple low-pass filter to smooth noise between readings
  const float alpha = 0.3;
  g_current = (alpha * fabs(amps)) + ((1.0 - alpha) * g_current);
}

void readVibration() {
  sensors_event_t event;
  accel.getEvent(&event);

  float ax = event.acceleration.x;
  float ay = event.acceleration.y;
  float az = event.acceleration.z;

  float magnitude = sqrt(ax * ax + ay * ay + az * az);
  float deviation = fabs(magnitude - 9.80665); // deviation from 1g at rest

  float scaled = deviation * VIBRATION_SCALE;

  // Smooth the vibration index
  const float alpha = 0.4;
  g_vibration = (alpha * scaled) + ((1.0 - alpha) * g_vibration);
}

// =============================================================================
// STATUS LOGIC
// =============================================================================
void updateStatus() {
  MachineStatus tempStatus, currStatus, vibStatus;

  if (g_temperature > TEMP_CRIT_MIN) tempStatus = CRITICAL;
  else if (g_temperature >= TEMP_WARN_MIN) tempStatus = WARNING;
  else tempStatus = HEALTHY;

  if (g_current > CURR_CRIT_MIN) currStatus = CRITICAL;
  else if (g_current >= CURR_WARN_MIN) currStatus = WARNING;
  else currStatus = HEALTHY;

  if (g_vibration > VIB_CRIT_MIN) vibStatus = CRITICAL;
  else if (g_vibration >= VIB_WARN_MIN) vibStatus = WARNING;
  else vibStatus = HEALTHY;

  // Worst-case status wins
  MachineStatus worst = HEALTHY;
  if (tempStatus == CRITICAL || currStatus == CRITICAL || vibStatus == CRITICAL) {
    worst = CRITICAL;
  } else if (tempStatus == WARNING || currStatus == WARNING || vibStatus == WARNING) {
    worst = WARNING;
  }
  g_status = worst;

  // Derive a simple health percentage (100 = perfect, degrades with each factor)
  int penalty = 0;
  penalty += (tempStatus == CRITICAL) ? 34 : (tempStatus == WARNING ? 15 : 0);
  penalty += (currStatus == CRITICAL) ? 34 : (currStatus == WARNING ? 15 : 0);
  penalty += (vibStatus  == CRITICAL) ? 34 : (vibStatus  == WARNING ? 15 : 0);
  g_healthPercent = constrain(100 - penalty, 0, 100);
}

// =============================================================================
// BUZZER LOGIC (non-blocking)
// =============================================================================
void handleBuzzer() {
  unsigned long now = millis();

  switch (g_status) {
    case HEALTHY:
      digitalWrite(BUZZER_PIN, LOW);
      break;

    case WARNING:
      // Short beep every second
      if (now - lastBuzzerToggle >= 1000) {
        lastBuzzerToggle = now;
        digitalWrite(BUZZER_PIN, HIGH);
      } else if (now - lastBuzzerToggle >= 150) {
        digitalWrite(BUZZER_PIN, LOW);
      }
      break;

    case CRITICAL:
      // Continuous beep
      digitalWrite(BUZZER_PIN, HIGH);
      break;
  }
}

// =============================================================================
// THINGSBOARD TELEMETRY
// =============================================================================
void sendTelemetry() {
  if (WiFi.status() != WL_CONNECTED) {
    g_tbConnected = false;
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = "https://" + String(TB_SERVER) + "/api/v1/" + String(TB_TOKEN) + "/telemetry";
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  StaticJsonDocument<256> doc;
  doc["temperature"] = g_temperature;
  doc["current"]     = g_current;
  doc["vibration"]   = g_vibration;
  doc["status"]       = statusText(g_status);
  doc["wifi_rssi"]   = g_wifiRSSI;
  doc["uptime"]      = g_uptimeSeconds;

  String payload;
  serializeJson(doc, payload);

  int httpCode = http.POST(payload);
  if (httpCode == 200) {
    g_tbConnected = true;
  } else {
    g_tbConnected = false;
    Serial.print("ThingsBoard send failed, HTTP code: ");
    Serial.println(httpCode);
  }
  http.end();
}

// =============================================================================
// SERIAL MONITOR OUTPUT
// =============================================================================
void printSerialStatus() {
  Serial.println("---------------------------------------------");
  Serial.print("Temperature : "); Serial.print(g_temperature, 1); Serial.println(" C");
  Serial.print("Current     : "); Serial.print(g_current, 2); Serial.println(" A");
  Serial.print("Vibration   : "); Serial.println(g_vibration, 1);
  Serial.print("Status      : "); Serial.println(statusText(g_status));
  Serial.print("WiFi        : "); Serial.println(g_wifiConnected ? "CONNECTED" : "DISCONNECTED");
  Serial.print("ThingsBoard : "); Serial.println(g_tbConnected ? "CONNECTED" : "DISCONNECTED");
}

// =============================================================================
// DISPLAY HELPERS
// =============================================================================
uint16_t statusColor(MachineStatus s) {
  switch (s) {
    case HEALTHY:  return COLOR_GREEN;
    case WARNING:  return COLOR_YELLOW;
    case CRITICAL: return COLOR_RED;
  }
  return COLOR_GREEN;
}

const char* statusText(MachineStatus s) {
  switch (s) {
    case HEALTHY:  return "HEALTHY";
    case WARNING:  return "WARNING";
    case CRITICAL: return "CRITICAL";
  }
  return "HEALTHY";
}

void drawRoundedCardBg(CardRect r) {
  tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, COLOR_CARD);
  tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, COLOR_CARD_EDGE);
}

void drawCard(CardRect r, const char* title) {
  drawRoundedCardBg(r);
  tft.setTextColor(COLOR_LABEL, COLOR_CARD);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.drawString(title, r.x + 8, r.y + 6);
}

// =============================================================================
// STATIC DASHBOARD (drawn once at boot)
// =============================================================================
void drawDashboard() {
  tft.fillScreen(COLOR_BG);

  // ---- Title bar ----
  tft.fillRect(0, 0, 480, 32, COLOR_TITLEBAR);
  tft.setTextColor(TFT_WHITE, COLOR_TITLEBAR);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(4);
  tft.drawString("MACHINE HEALTH MONITOR", 240, 16);

  // ---- Cards (static labels only, values filled by updateDashboard) ----
  drawCard(cardTemp,   "TEMPERATURE");
  drawCard(cardCurr,   "CURRENT");
  drawCard(cardVib,    "VIBRATION");
  drawCard(cardStatus, "MACHINE STATUS");
  drawCard(cardWifi,   "WIFI STATUS");
  drawCard(cardTb,     "THINGSBOARD");
  drawCard(cardUptime, "UPTIME");
  drawCard(cardHealth, "MACHINE HEALTH %");

  // Force all values to redraw on first updateDashboard() call
  g_prevTemp = -1000; g_prevCurrent = -1000; g_prevVibration = -1000;
  g_prevUptime = 0xFFFFFFFF; g_prevHealth = -1;
  g_lastDrawnStatus = (MachineStatus)-1;
  g_lastWifiDrawn = false; g_lastTbDrawn = false;
}

// =============================================================================
// DYNAMIC DASHBOARD UPDATE (only redraws changed values -> no flicker)
// =============================================================================
void updateDashboard() {
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(4);

  // ---- Temperature ----
  if (fabs(g_temperature - g_prevTemp) >= 0.1) {
    tft.fillRect(cardTemp.x + 6, cardTemp.y + 30, cardTemp.w - 12, 34, COLOR_CARD);
    tft.setTextColor(statusColor(g_status), COLOR_CARD);
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f C", g_temperature);
    tft.drawString(buf, cardTemp.x + 8, cardTemp.y + 34);
    g_prevTemp = g_temperature;
  }

  // ---- Current ----
  if (fabs(g_current - g_prevCurrent) >= 0.01) {
    tft.fillRect(cardCurr.x + 6, cardCurr.y + 30, cardCurr.w - 12, 34, COLOR_CARD);
    tft.setTextColor(statusColor(g_status), COLOR_CARD);
    char buf[16];
    snprintf(buf, sizeof(buf), "%.2f A", g_current);
    tft.drawString(buf, cardCurr.x + 8, cardCurr.y + 34);
    g_prevCurrent = g_current;
  }

  // ---- Vibration ----
  if (fabs(g_vibration - g_prevVibration) >= 0.1) {
    tft.fillRect(cardVib.x + 6, cardVib.y + 30, cardVib.w - 12, 34, COLOR_CARD);
    tft.setTextColor(statusColor(g_status), COLOR_CARD);
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f", g_vibration);
    tft.drawString(buf, cardVib.x + 8, cardVib.y + 34);
    g_prevVibration = g_vibration;
  }

  // ---- Machine Status ----
  if (g_status != g_lastDrawnStatus) {
    tft.fillRect(cardStatus.x + 6, cardStatus.y + 26, cardStatus.w - 12, 28, COLOR_CARD);
    tft.setTextColor(statusColor(g_status), COLOR_CARD);
    tft.setTextFont(4);
    tft.drawString(statusText(g_status), cardStatus.x + 8, cardStatus.y + 28);
    g_lastDrawnStatus = g_status;
  }

  // ---- WiFi Status ----
  if (g_wifiConnected != g_lastWifiDrawn) {
    tft.fillRect(cardWifi.x + 6, cardWifi.y + 26, cardWifi.w - 12, 28, COLOR_CARD);
    tft.setTextColor(g_wifiConnected ? COLOR_GREEN : COLOR_RED, COLOR_CARD);
    tft.setTextFont(4);
    tft.drawString(g_wifiConnected ? "CONNECTED" : "OFFLINE", cardWifi.x + 8, cardWifi.y + 28);
    g_lastWifiDrawn = g_wifiConnected;
  }

  // ---- ThingsBoard Status ----
  if (g_tbConnected != g_lastTbDrawn) {
    tft.fillRect(cardTb.x + 6, cardTb.y + 26, cardTb.w - 12, 28, COLOR_CARD);
    tft.setTextColor(g_tbConnected ? COLOR_GREEN : COLOR_RED, COLOR_CARD);
    tft.setTextFont(4);
    tft.drawString(g_tbConnected ? "ONLINE" : "OFFLINE", cardTb.x + 8, cardTb.y + 28);
    g_lastTbDrawn = g_tbConnected;
  }

  // ---- Uptime ----
  if (g_uptimeSeconds != g_prevUptime) {
    tft.fillRect(cardUptime.x + 6, cardUptime.y + 26, cardUptime.w - 12, 26, COLOR_CARD);
    tft.setTextColor(COLOR_TEXT, COLOR_CARD);
    tft.setTextFont(4);
    unsigned long h = g_uptimeSeconds / 3600;
    unsigned long m = (g_uptimeSeconds % 3600) / 60;
    unsigned long s = g_uptimeSeconds % 60;
    char buf[16];
    snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", h, m, s);
    tft.drawString(buf, cardUptime.x + 8, cardUptime.y + 28);
    g_prevUptime = g_uptimeSeconds;
  }

  // ---- Machine Health % ----
  if (g_healthPercent != g_prevHealth) {
    tft.fillRect(cardHealth.x + 6, cardHealth.y + 26, cardHealth.w - 12, 26, COLOR_CARD);
    tft.setTextColor(statusColor(g_status), COLOR_CARD);
    tft.setTextFont(4);
    char buf[16];
    snprintf(buf, sizeof(buf), "%d %%", g_healthPercent);
    tft.drawString(buf, cardHealth.x + 8, cardHealth.y + 28);
    g_prevHealth = g_healthPercent;
  }
}