#define BLYNK_TEMPLATE_ID   "TMPL3Gqs3CEyA"
#define BLYNK_TEMPLATE_NAME "Smart Mushroom Chamber"
#define BLYNK_AUTH_TOKEN    "8jC3YBcMmZIFHBQIbbY6aCaHdJRfGqbc"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// Enter your 2.4 GHz Wi-Fi or Phone Hotspot credentials here
char ssid[] = "iQOO Z7 Pro 5G";
char pass[] = "1029384756";

// Sensor & Actuator Pins
#define DHTPIN          4      // DHT11 DATA -> D4 (change to 15 if you moved it)
#define DHTTYPE         DHT11
#define WATER_PIN       34     // Water-Level Sensor Signal -> D34
#define BUZZER_PIN      27     // Buzzer (+) -> D27
#define MIST_RELAY_PIN  26     // 5V Relay IN (Mist Maker) -> D26

// 3 Status LEDs
#define LED_GREEN       32     // Normal / OK -> D32
#define LED_TEMP        33     // Temp High Alert -> D33
#define LED_WATER       25     // Water Level Alert -> D25

// OLED Display Settings (128x64 I2C)
#define SCREEN_WIDTH    128
#define SCREEN_HEIGHT   64
#define OLED_RESET      -1
#define OLED_ADDRESS    0x3C   // Change to 0x3D if screen stays blank

DHT dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
BlynkTimer timer;

// Thresholds (adjust to match your mushroom variety & sensor)
const float TEMP_MAX  = 28.0; // °C
const float HUM_MIN   = 80.0; // Turn Mist Maker ON below 80% humidity
const int   WATER_MAX = 2500; // Raw ADC (0–4095)

float temp = 0.0;
float hum  = 0.0;
int waterRaw = 0;
int waterPct = 0;
bool tempHigh  = false;
bool waterHigh = false;
bool dhtOk     = false;
bool mistOn    = false;

// Read sensors, control alerts & relay, update Blynk and OLED every 2 seconds
void readAndUpdate() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    dhtOk = false;
    Serial.println("DHT11 read failed! Check D4 wiring.");
  } else {
    dhtOk = true;
    temp = t;
    hum  = h;
  }

  waterRaw = analogRead(WATER_PIN);
  waterPct = map(waterRaw, 0, 4095, 0, 100);

  // Evaluate Alerts
  tempHigh  = dhtOk && (temp > TEMP_MAX);
  waterHigh = (waterRaw > WATER_MAX);

  // Control 5V Relay for Mist Maker (Active-LOW: LOW = ON, HIGH = OFF)
  if (dhtOk && hum < HUM_MIN) {
    mistOn = true;
    digitalWrite(MIST_RELAY_PIN, LOW);  // Turn Mist Maker ON
  } else {
    mistOn = false;
    digitalWrite(MIST_RELAY_PIN, HIGH); // Turn Mist Maker OFF
  }

  // Control 3 Status LEDs & Buzzer
  digitalWrite(LED_TEMP,  tempHigh ? HIGH : LOW);
  digitalWrite(LED_WATER, waterHigh ? HIGH : LOW);

  if (tempHigh || waterHigh) {
    digitalWrite(LED_GREEN, LOW);
    tone(BUZZER_PIN, 1000, 150);
  } else {
    digitalWrite(LED_GREEN, HIGH);
    noTone(BUZZER_PIN);
  }

  // Serial Monitor Output
  if (dhtOk) {
    Serial.printf("Temp: %.1f C | Hum: %.1f %% | Water: %d%% (%d) | Mist: %s | Blynk: %s\n",
                  temp, hum, waterPct, waterRaw,
                  mistOn ? "ON" : "OFF",
                  Blynk.connected() ? "ONLINE" : "OFFLINE");
  } else {
    Serial.printf("Temp: ERR | Hum: ERR | Water: %d%% (%d) | Mist: %s | Blynk: %s\n",
                  waterPct, waterRaw,
                  mistOn ? "ON" : "OFF",
                  Blynk.connected() ? "ONLINE" : "OFFLINE");
  }

  // Send Telemetry to Blynk
  if (Blynk.connected()) {
    if (dhtOk) {
      Blynk.virtualWrite(V0, temp);
      Blynk.virtualWrite(V1, hum);
    }
    Blynk.virtualWrite(V2, waterPct);
    Blynk.virtualWrite(V4, tempHigh ? 1 : 0);
    Blynk.virtualWrite(V5, waterHigh ? 1 : 0);
  }

  // Update OLED Display
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("MUSHROOM CHAMBER");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setCursor(0, 14);
  if (dhtOk) {
    display.printf("Temp : %.1f C\n", temp);
    display.setCursor(0, 24);
    display.printf("Hum  : %.1f %%\n", hum);
  } else {
    display.println("Temp : READ ERROR");
    display.setCursor(0, 24);
    display.println("Hum  : CHECK D4");
  }

  display.setCursor(0, 34);
  display.printf("Water: %d%% (%d)\n", waterPct, waterRaw);

  display.setCursor(0, 44);
  display.printf("Mist : %s", mistOn ? "ON" : "OFF");

  display.setCursor(0, 55);
  display.printf("Blynk:%s", Blynk.connected() ? "ON " : "OFF");
  if (tempHigh && waterHigh) display.print(" !TMP/WTR");
  else if (tempHigh)         display.print(" !HI TEMP");
  else if (waterHigh)        display.print(" !HI WTR");
  else                       display.print("  OK");

  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA = D21, SCL = D22
  dht.begin();
  delay(2000); // Stabilize DHT11 after boot

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_GREEN,  OUTPUT);
  pinMode(LED_TEMP,   OUTPUT);
  pinMode(LED_WATER,  OUTPUT);

  pinMode(MIST_RELAY_PIN, OUTPUT);
  digitalWrite(MIST_RELAY_PIN, HIGH); // Start with relay OFF (active-LOW)

  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_TEMP,  LOW);
  digitalWrite(LED_WATER, LOW);
  noTone(BUZZER_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("ERROR: SSD1306 OLED not found! Check SDA(D21)/SCL(D22).");
    for (;;);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println("Connecting WiFi");
  display.println("& Blynk Cloud...");
  display.display();

  // If your Blynk browser URL shows a region (e.g. sgp1.blynk.cloud), use:
  // Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass, "sgp1.blynk.cloud", 80);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(2000L, readAndUpdate);
}

void loop() {
  Blynk.run();
  timer.run();
}
