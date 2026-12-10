/*
  ESP32 COMPACT ENVIRONMENTAL MONITORING DEVICE

  Hardware:
  - ESP32 WROOM
  - DHT22       : GPIO 27
  - DS18B20     : GPIO 18
  - SSD1306 OLED: I2C SDA 21, SCL 22
  - Push Button : GPIO 32

  Firebase:
  - FirebaseClient by Mobizt
  - No authentication (public database rules)
  - Upload interval: 15 minutes
  - Firebase server timestamp in Unix milliseconds

  DS18B20:
  - 10-bit resolution
  - Non-blocking conversion
*/

#define ENABLE_DATABASE

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <math.h>

#include <time.h>
#include <sys/time.h>

// =====================================================
// 1. WIFI CONFIGURATION
// =====================================================

#define WIFI_SSID       "3RTV"
#define WIFI_PASSWORD   "vv110668"

// =====================================================
// 2. FIREBASE CONFIGURATION
// =====================================================

#define DATABASE_URL "https://rhiza-project-default-rtdb.asia-southeast1.firebasedatabase.app/"

// =====================================================
// 3. PIN CONFIGURATION
// =====================================================

#define DHT_PIN       27
#define DHT_TYPE      DHT22

#define DS18B20_PIN   18

#define BUTTON_PIN    32
#define LOG_BUTTON_PIN 26
#define WIFI_BUTTON_PIN 25

#define OLED_SDA      21
#define OLED_SCL      22

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS  0x3C

// =====================================================
// 4. TIMING CONFIGURATION
// =====================================================

const unsigned long DHT_INTERVAL = 2500;

const unsigned long DS_INTERVAL = 2000;
const unsigned long DS_CONVERSION_TIME = 200;

const unsigned long BUTTON_DEBOUNCE = 50;

const unsigned long FIREBASE_INTERVAL = 300000UL; // 5 minutes

const unsigned long WIFI_RETRY_INTERVAL = 10000;

// =====================================================
// 5. SENSOR OBJECTS
// =====================================================

DHT dht(DHT_PIN, DHT_TYPE);

OneWire oneWire(DS18B20_PIN);
DallasTemperature dsSensors(&oneWire);

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);

// =====================================================
// 6. FIREBASE OBJECTS
// =====================================================

WiFiClientSecure sslClient;

AsyncClientClass aClient(sslClient);

NoAuth noAuth;

FirebaseApp app;

RealtimeDatabase Database;

bool firebaseInitialized = false;

// =====================================================
// 7. SENSOR VARIABLES
// =====================================================

float temperatureDHT = NAN;
float humidityDHT = NAN;

float temperatureDS = NAN;

bool dhtValid = false;
bool dsValid = false;

// =====================================================
// 8. DISPLAY VARIABLES
// =====================================================

// false = DS18B20
// true  = DHT22

bool displayMode = true;

bool displayNeedsUpdate = true;

enum ScreenState {
  SCREEN_SENSOR = 0,
  SCREEN_FIREBASE_LOG = 1,
  SCREEN_IMAGE_IF_UH24 = 2,
  SCREEN_IMAGE_CI2026 = 3,
  SCREEN_WIFI_INFO = 4
};

ScreenState currentScreen = SCREEN_SENSOR;

#define MAX_FIREBASE_LOGS 3

struct FirebaseLogEntry {
  char key[24];
  char timestamp[22];
  uint64_t unixMs;
  float temperature;
  float humidity;
  bool hasTemp;
  bool hasHumidity;
  bool valid;
};

FirebaseLogEntry firebaseLogs[MAX_FIREBASE_LOGS];
int firebaseLogCount = 0;

bool firebaseHistoryFetching = false;
bool firebaseHistoryError = false;
bool initialFirebaseHistoryFetched = false;
unsigned long lastFirebaseHistoryFetch = 0;

const uint8_t BITMAP_IF_UH24[] PROGMEM = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xC3, 0x80, 0x03, 0xFF, 0x83, 0xF8, 0x70, 0xFF, 0x0F, 0xFF, 0x83, 0xFF, 0xE0, 0xF1, 0xFF,
  0xFF, 0xC3, 0x80, 0x03, 0xFF, 0x83, 0xF8, 0x70, 0xFE, 0x0F, 0xFE, 0x00, 0xFF, 0xE0, 0xF1, 0xFF,
  0xFF, 0xC3, 0x80, 0x03, 0xFF, 0x83, 0xF8, 0x70, 0xFE, 0x0F, 0xFC, 0x00, 0x7F, 0xC0, 0xF1, 0xFF,
  0xFF, 0xC3, 0x80, 0x03, 0xFF, 0x83, 0xF8, 0x70, 0xFE, 0x0F, 0xFC, 0x00, 0x3F, 0x80, 0xF1, 0xFF,
  0xFF, 0xC3, 0x83, 0xFF, 0xFF, 0x83, 0xF8, 0x70, 0xFE, 0x0F, 0xF8, 0x38, 0x3F, 0x00, 0xF1, 0xFF,
  0xFF, 0xC3, 0x87, 0xFF, 0xFF, 0x83, 0xF8, 0x70, 0xFE, 0x0F, 0xF8, 0x7C, 0x3F, 0x00, 0xF1, 0xFF,
  0xFF, 0xC3, 0x87, 0xFF, 0xFF, 0x83, 0xF8, 0x70, 0xFE, 0x0F, 0xF8, 0x7C, 0x3E, 0x10, 0xF1, 0xFF,
  0xFF, 0xC3, 0x82, 0x0F, 0xFF, 0x83, 0xF8, 0x70, 0x7E, 0x0F, 0xFF, 0xFC, 0x3C, 0x30, 0xFF, 0xFF,
  0xFF, 0xC3, 0x80, 0x07, 0xFF, 0x83, 0xF8, 0x70, 0x00, 0x0F, 0xFF, 0xF8, 0x7C, 0x30, 0xFF, 0xFF,
  0xFF, 0xC3, 0x80, 0x07, 0x01, 0x83, 0xF8, 0x70, 0x00, 0x0F, 0xFF, 0xF0, 0x78, 0x70, 0xFF, 0xFF,
  0xFF, 0xC3, 0x80, 0x06, 0x01, 0x83, 0xF8, 0x70, 0x00, 0x0F, 0xFF, 0xE0, 0xF0, 0xF0, 0xFF, 0xFF,
  0xFF, 0xC3, 0x83, 0xFE, 0x01, 0x83, 0xF8, 0x70, 0x42, 0x0F, 0xFF, 0xC1, 0xF0, 0x00, 0x3F, 0xFF,
  0xFF, 0xC3, 0x87, 0xFE, 0x01, 0x83, 0xF8, 0x70, 0xFE, 0x0F, 0xFF, 0x83, 0xF0, 0x00, 0x3F, 0xFF,
  0xFF, 0xC3, 0x87, 0xFF, 0xFF, 0x83, 0xF0, 0x70, 0xFE, 0x0F, 0xFF, 0x07, 0xF0, 0x00, 0x3F, 0xFF,
  0xFF, 0xC3, 0x87, 0xFF, 0xFF, 0x83, 0xF0, 0x70, 0xFE, 0x0F, 0xFE, 0x0F, 0xF0, 0x00, 0x3F, 0xFF,
  0xFF, 0xC3, 0x87, 0xFF, 0xFF, 0xC0, 0x40, 0xF0, 0xFE, 0x0F, 0xFC, 0x00, 0x1F, 0xF0, 0xFF, 0xFF,
  0xFF, 0xC3, 0x87, 0xFF, 0xFF, 0xC0, 0x00, 0xF0, 0xFE, 0x0F, 0xF8, 0x00, 0x1F, 0xF0, 0xFF, 0xFF,
  0xFF, 0xC3, 0x87, 0xFF, 0xFF, 0xE0, 0x01, 0xF0, 0xFE, 0x0F, 0xF8, 0x00, 0x1F, 0xF0, 0xFF, 0xFF,
  0xFF, 0xC3, 0x87, 0xFF, 0xFF, 0xF8, 0x03, 0xF0, 0xFF, 0x0F, 0xF8, 0x00, 0x1F, 0xF0, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

const uint8_t BITMAP_CI2026[] PROGMEM = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xF8, 0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0x00, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFC, 0x00, 0x00, 0x3F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xF0, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xC0, 0x00, 0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0x80, 0x00, 0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFE, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFC, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xFC, 0x0F, 0xFF, 0x9F, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xF8, 0x00, 0x00, 0x00, 0x1F, 0xFF, 0xFF, 0xFC, 0xC7, 0xFF, 0x9F, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xF0, 0x00, 0x00, 0x00, 0x3F, 0xFF, 0xFF, 0xF9, 0xEC, 0x1C, 0x18, 0x61, 0xFF, 0xFF, 0xFF,
  0xFF, 0xF0, 0x00, 0x00, 0x00, 0x3F, 0xFF, 0xFF, 0xF9, 0xFC, 0xC9, 0x93, 0x23, 0xFF, 0xFF, 0xFF,
  0xFF, 0xE0, 0x00, 0x00, 0x00, 0x7F, 0xFF, 0xFF, 0xF9, 0xFD, 0xC9, 0x90, 0x27, 0xFF, 0xFF, 0xFF,
  0xFF, 0xC0, 0x00, 0x00, 0x00, 0x7F, 0xFF, 0xFF, 0xF8, 0xC4, 0xC9, 0x93, 0xE7, 0xFF, 0xFF, 0xFF,
  0xFF, 0xC0, 0x00, 0x3F, 0xF0, 0xFF, 0xFF, 0xFF, 0xFC, 0x0C, 0x18, 0x10, 0x27, 0xFF, 0xFF, 0xFF,
  0xFF, 0x80, 0x00, 0xFF, 0xFD, 0xFF, 0xFF, 0xFF, 0xFE, 0x1E, 0x3C, 0x18, 0x67, 0xFF, 0xFF, 0xFF,
  0xFF, 0x80, 0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0x00, 0x0F, 0xDE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFE, 0x00, 0x1F, 0x0E, 0x3F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFE, 0x00, 0x3F, 0x3F, 0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFE, 0x00, 0x3F, 0x3F, 0x9F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFE, 0x00, 0x7F, 0x3F, 0x9F, 0xFF, 0xFF, 0xFF, 0xF9, 0xFF, 0xFC, 0xCD, 0xFF, 0x9F, 0xFF, 0xFF,
  0xFE, 0x00, 0x7F, 0x3F, 0x9F, 0xFF, 0xFF, 0xFF, 0xF9, 0xFF, 0xFC, 0xCC, 0xFF, 0x9F, 0xFF, 0xFF,
  0xFC, 0x00, 0xFF, 0x3F, 0x9F, 0xFF, 0xFF, 0xFF, 0xF9, 0x87, 0x18, 0x48, 0xD9, 0x0C, 0x7F, 0xFF,
  0xFC, 0x00, 0xFF, 0x7F, 0x9F, 0xFF, 0xFF, 0xFF, 0xF9, 0x82, 0x4C, 0x48, 0x99, 0x19, 0x3F, 0xFF,
  0xFC, 0x00, 0xFF, 0x7F, 0x9F, 0xFF, 0xFF, 0xFF, 0xF9, 0xB2, 0x3C, 0xCD, 0x99, 0x98, 0x1F, 0xFF,
  0xFC, 0x00, 0xFE, 0x7F, 0x9F, 0xFF, 0xFF, 0xFF, 0xF9, 0xB3, 0x8C, 0xCD, 0x99, 0x91, 0x3F, 0xFF,
  0xFC, 0x01, 0xFC, 0xFF, 0xC7, 0xFF, 0xFF, 0xFF, 0xF9, 0xB2, 0x64, 0xCC, 0xC9, 0x99, 0xBF, 0xFF,
  0xFE, 0x01, 0xF8, 0xFF, 0xE7, 0xFF, 0xFF, 0xFF, 0xF9, 0xB3, 0x0C, 0x4C, 0x41, 0x88, 0x3F, 0xFF,
  0xFE, 0x00, 0xFC, 0x7F, 0xCF, 0xFF, 0xFF, 0xFF, 0xFD, 0xBB, 0xFF, 0x7E, 0xFD, 0xDF, 0xFF, 0xFF,
  0xFE, 0x00, 0xFE, 0x7F, 0x9F, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFE, 0x00, 0xFF, 0x7F, 0x9F, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFE, 0x00, 0xFF, 0x7F, 0x9F, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0x00, 0xFF, 0x3F, 0x9F, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0x00, 0x7F, 0x3F, 0x9F, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0x00, 0x7F, 0x7F, 0x9F, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0x80, 0x3F, 0x3F, 0x9F, 0xFF, 0xFF, 0xFF, 0xFC, 0x38, 0x70, 0xE0, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0x80, 0x3F, 0x0E, 0x3F, 0xFF, 0xFF, 0xFF, 0xF9, 0x91, 0x26, 0x64, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xC0, 0x1F, 0x84, 0x7E, 0x01, 0xFF, 0xFF, 0xF9, 0x93, 0x36, 0x4F, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xC0, 0x0F, 0xFF, 0xFE, 0x01, 0xFF, 0xFF, 0xFF, 0x33, 0x3E, 0x40, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xE0, 0x07, 0xFF, 0xFC, 0x00, 0xFF, 0xFF, 0xFF, 0x33, 0x3C, 0xCC, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xF0, 0x01, 0xFF, 0xF0, 0x00, 0xFF, 0xFF, 0xFC, 0x73, 0x39, 0xCC, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xF8, 0x03, 0x9F, 0xC0, 0x00, 0x7B, 0xFF, 0xF8, 0x18, 0x30, 0x60, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFC, 0x03, 0x00, 0x00, 0x00, 0x03, 0xFF, 0xF8, 0x1C, 0x60, 0x71, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFE, 0x07, 0x00, 0x00, 0x08, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0x06, 0x00, 0x00, 0x18, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0x8E, 0x00, 0x00, 0x38, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFC, 0x00, 0x00, 0x7C, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xF8, 0x00, 0x00, 0xFE, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFC, 0x00, 0x03, 0xFE, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0x00, 0x0F, 0xFF, 0x83, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xF8, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

// =====================================================
// 9. SENSOR TIMERS
// =====================================================

unsigned long lastDHTRead = 0;

unsigned long lastDSRequest = 0;
unsigned long dsRequestStarted = 0;

bool dsConversionPending = false;

// =====================================================
// 10. BUTTON VARIABLES
// =====================================================

bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;

unsigned long lastButtonChange = 0;

bool lastLogButtonReading = HIGH;
bool stableLogButtonState = HIGH;

unsigned long lastLogButtonChange = 0;

bool lastWifiButtonReading = HIGH;
bool stableWifiButtonState = HIGH;

unsigned long lastWifiButtonChange = 0;

bool lastWifiScreenConnected = false;
unsigned long lastWifiScreenRefresh = 0;

// =====================================================
// 11. FIREBASE TIMER
// =====================================================

unsigned long lastFirebaseUpload = 0;

// =====================================================
// 12. WIFI TIMER
// =====================================================

unsigned long lastWiFiAttempt = 0;

// =====================================================
// 13. FUNCTION DECLARATIONS
// =====================================================

void connectWiFi();

void initializeFirebase();

void maintainWiFi();

void readDHT22();

void startDS18B20();

void readDS18B20();

void checkButton();

void checkLogButton();

void checkWifiButton();

void updateDisplay();

void drawWifiInfoScreen();

void drawFirebaseLogScreen();

void fetchFirebaseHistory();

const char* skipJsonWhitespace(const char *p, const char *end);

const char* parseJsonString(const char *p, const char *end, char *out, size_t outSize);

const char* findJsonValueEnd(const char *p, const char *end);

bool findJsonKeyValue(
  const char *objStart,
  const char *objEnd,
  const char *targetKey,
  const char **valStart,
  const char **valEnd
);

bool parseJsonNumber(const char *valStart, const char *valEnd, float *outVal);

bool parseJsonUint64(const char *valStart, const char *valEnd, uint64_t *outVal);

void formatFirebaseTimestamp(
  const char *rawTs,
  const char *fallbackKey,
  char *out,
  size_t outSize
);

bool isNewerLogEntry(const FirebaseLogEntry &a, const FirebaseLogEntry &b);

void parseFirebaseHistory(const char *json);

void uploadToFirebase();

void firebaseCallback(AsyncResult &result);

// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  Serial.println();
  Serial.println("============================");
  Serial.println("   ESP32 SENSOR SYSTEM");
  Serial.println("============================");

  Serial.println("INITIALIZING...");

  // -----------------------------------------------
  // BUTTON
  // -----------------------------------------------

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LOG_BUTTON_PIN, INPUT_PULLUP);
  pinMode(WIFI_BUTTON_PIN, INPUT_PULLUP);

  // -----------------------------------------------
  // OLED
  // -----------------------------------------------

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS
      )) {

    Serial.println("OLED INITIALIZATION FAILED!");

    while (true) {
      delay(1000);
    }
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);

  display.println("ESP32 SENSOR SYSTEM");
  display.println("Initializing...");
  display.display();

  // -----------------------------------------------
  // DHT22
  // -----------------------------------------------

  dht.begin();

  Serial.println("DHT22 READY");

  // -----------------------------------------------
  // DS18B20
  // -----------------------------------------------

  dsSensors.begin();

  dsSensors.setResolution(10);

  dsSensors.setWaitForConversion(false);

  Serial.println("DS18B20 READY");

  // -----------------------------------------------
  // INITIAL SENSOR READ
  // -----------------------------------------------

  readDHT22();

  startDS18B20();

  // -----------------------------------------------
  // WIFI
  // -----------------------------------------------

  connectWiFi();

  // -----------------------------------------------
  // NTP TIME SYNCHRONIZATION
  // -----------------------------------------------

  configTime(8 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  struct tm timeinfo;

  if (getLocalTime(&timeinfo, 10000)) {
    Serial.println("NTP TIME SYNCHRONIZED!");
  } else {
    Serial.println("NTP TIME SYNCHRONIZATION FAILED!");
  }

  // -----------------------------------------------
  // FIREBASE
  // -----------------------------------------------

  initializeFirebase();

  // Start the 15-minute interval from setup.
  lastFirebaseUpload = millis();

  Serial.println("SYSTEM READY");

  displayNeedsUpdate = true;
}

// =====================================================
// LOOP
// =====================================================

void loop() {

  // Maintain Firebase background tasks.
  app.loop();

  // Maintain Wi-Fi connection.
  maintainWiFi();

  // Check button.
  checkButton();

  // Check log/image button (GPIO 26).
  checkLogButton();

  // Check Wi-Fi info button (GPIO 25).
  checkWifiButton();

  unsigned long currentMillis = millis();

  // -----------------------------------------------
  // DHT22 READING
  // -----------------------------------------------

  if (currentMillis - lastDHTRead >= DHT_INTERVAL) {

    lastDHTRead = currentMillis;

    readDHT22();
  }

  // -----------------------------------------------
  // DS18B20 CONVERSION
  // -----------------------------------------------

  if (dsConversionPending) {

    if (currentMillis - dsRequestStarted >=
        DS_CONVERSION_TIME) {

      readDS18B20();

      dsConversionPending = false;
    }
  }

  // Start the next DS18B20 conversion.
  if (!dsConversionPending &&
      currentMillis - lastDSRequest >= DS_INTERVAL) {

    startDS18B20();
  }

  // -----------------------------------------------
  // FIREBASE UPLOAD
  // -----------------------------------------------

  if (currentMillis - lastFirebaseUpload >=
      FIREBASE_INTERVAL) {

    if (WiFi.status() == WL_CONNECTED &&
        app.ready()) {

      lastFirebaseUpload = currentMillis;

      uploadToFirebase();
    }
  }

  // Fetch initial Firebase upload history once ready.
  if (!initialFirebaseHistoryFetched &&
      WiFi.status() == WL_CONNECTED &&
      app.ready()) {

    initialFirebaseHistoryFetched = true;

    fetchFirebaseHistory();
  }

  // Timeout guard for history fetch.
  if (firebaseHistoryFetching &&
      (currentMillis - lastFirebaseHistoryFetch >= 15000UL)) {

    firebaseHistoryFetching = false;
    firebaseHistoryError = true;

    if (currentScreen == SCREEN_FIREBASE_LOG) {
      displayNeedsUpdate = true;
    }
  }

    // Refresh Wi-Fi screen on connection change or every 1s.
  if (currentScreen == SCREEN_WIFI_INFO) {

    bool wifiConnectedNow = (WiFi.status() == WL_CONNECTED);

    if (wifiConnectedNow != lastWifiScreenConnected ||
        (currentMillis - lastWifiScreenRefresh >= 1000UL)) {

      lastWifiScreenConnected = wifiConnectedNow;
      lastWifiScreenRefresh = currentMillis;

      displayNeedsUpdate = true;
    }
  }

  // -----------------------------------------------
  // OLED
  // -----------------------------------------------

  if (displayNeedsUpdate) {

    updateDisplay();

    displayNeedsUpdate = false;
  }
}

// =====================================================
// WIFI CONNECTION
// =====================================================

void connectWiFi() {

  Serial.println();
  Serial.println("CONNECTING TO WIFI...");

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {

    Serial.print(".");

    delay(300);
  }

  Serial.println();

  Serial.println("WIFI CONNECTED!");

  Serial.print("IP ADDRESS: ");

  Serial.println(WiFi.localIP());
}

// =====================================================
// WIFI RECONNECTION
// =====================================================

void maintainWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  if (millis() - lastWiFiAttempt >=
      WIFI_RETRY_INTERVAL) {

    lastWiFiAttempt = millis();

    Serial.println("WIFI DISCONNECTED!");

    Serial.println("RECONNECTING...");

    WiFi.reconnect();
  }
}

// =====================================================
// FIREBASE INITIALIZATION
// =====================================================

void initializeFirebase() {

  Serial.println();
  Serial.println("INITIALIZING FIREBASE...");

  Serial.print("Firebase Client Version: ");

  Serial.println(FIREBASE_CLIENT_VERSION);

  // Skip certificate verification.
  // Suitable for testing, but use certificate
  // verification in a production deployment.

  sslClient.setInsecure();

  // Configure timeout for ESP32 Core 3.x.
  sslClient.setConnectionTimeout(10000);

  sslClient.setHandshakeTimeout(15);

  // Initialize unauthenticated Firebase access.
  initializeApp(
    aClient,
    app,
    getAuth(noAuth)
  );

  // Bind Firebase Realtime Database.
  app.getApp<RealtimeDatabase>(Database);

  Database.url(DATABASE_URL);

  firebaseInitialized = true;

  Serial.println("FIREBASE INITIALIZED");
}

// =====================================================
// DHT22 READING
// =====================================================

void readDHT22() {

  float newTemperature = dht.readTemperature();

  float newHumidity = dht.readHumidity();

  if (isnan(newTemperature) || isnan(newHumidity)) {

    dhtValid = false;

    Serial.println("DHT22 ERROR!");

  } else {

    temperatureDHT = newTemperature;

    humidityDHT = newHumidity;

    dhtValid = true;

    Serial.println("DHT22:");

    Serial.print("Temperature: ");

    Serial.print(temperatureDHT, 2);

    Serial.println(" C");

    Serial.print("Humidity: ");

    Serial.print(humidityDHT, 2);

    Serial.println(" %");
  }

  if (currentScreen == SCREEN_SENSOR && displayMode) {

    displayNeedsUpdate = true;
  }
}

// =====================================================
// START DS18B20 CONVERSION
// =====================================================

void startDS18B20() {

  dsSensors.requestTemperatures();

  dsConversionPending = true;

  dsRequestStarted = millis();

  lastDSRequest = millis();
}

// =====================================================
// READ DS18B20
// =====================================================

void readDS18B20() {

  float newTemperature =
    dsSensors.getTempCByIndex(0);

  if (newTemperature == DEVICE_DISCONNECTED_C ||
      isnan(newTemperature) ||
      newTemperature < -55 ||
      newTemperature > 125) {

    dsValid = false;

    Serial.println("DS18B20 ERROR!");

  } else {

    temperatureDS = newTemperature;

    dsValid = true;

    Serial.print("DS18B20: ");

    Serial.print(temperatureDS, 2);

    Serial.println(" C");
  }

  if (currentScreen == SCREEN_SENSOR && !displayMode) {

    displayNeedsUpdate = true;
  }
}

// =====================================================
// BUTTON HANDLING
// =====================================================

void checkButton() {

  bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonReading) {

    lastButtonChange = millis();

    lastButtonReading = reading;
  }

  if (millis() - lastButtonChange >=
      BUTTON_DEBOUNCE) {

    if (reading != stableButtonState) {

      stableButtonState = reading;

      // Active LOW button press.
      if (stableButtonState == LOW) {

        if (currentScreen == SCREEN_SENSOR) {

          if (displayMode) {

            // DHT22 -> DS18B20
            displayMode = false;

            Serial.println();
            Serial.println("DISPLAY MODE: DS18B20");

          } else {

            // DS18B20 -> WIFI INFO
            currentScreen = SCREEN_WIFI_INFO;

            lastWifiScreenConnected = (WiFi.status() == WL_CONNECTED);
            lastWifiScreenRefresh = millis();

            Serial.println();
            Serial.println("DISPLAY MODE: WIFI INFO");
          }

        } else {

          // WIFI INFO (atau dari Log/Gambar GPIO 26) -> kembali ke DHT22
          currentScreen = SCREEN_SENSOR;
          displayMode = true;

          Serial.println();
          Serial.println("DISPLAY MODE: DHT22");
        }

        displayNeedsUpdate = true;
      }
    }
  }
}

void checkLogButton() {

  bool reading = digitalRead(LOG_BUTTON_PIN);

  if (reading != lastLogButtonReading) {

    lastLogButtonChange = millis();

    lastLogButtonReading = reading;
  }

  if (millis() - lastLogButtonChange >=
      BUTTON_DEBOUNCE) {

    if (reading != stableLogButtonState) {

      stableLogButtonState = reading;

      // Active LOW button press.
      if (stableLogButtonState == LOW) {

        if (currentScreen == SCREEN_FIREBASE_LOG) {

          currentScreen = SCREEN_IMAGE_IF_UH24;

          Serial.println();
          Serial.println("DISPLAY MODE: IMAGE IF-UH24");

        } else if (currentScreen == SCREEN_IMAGE_IF_UH24) {

          currentScreen = SCREEN_IMAGE_CI2026;

          Serial.println();
          Serial.println("DISPLAY MODE: IMAGE CI2026");

        } else {

          currentScreen = SCREEN_FIREBASE_LOG;

          fetchFirebaseHistory();

          Serial.println();
          Serial.println("DISPLAY MODE: FIREBASE LOG");
        }

        displayNeedsUpdate = true;
      }
    }
  }
}

void checkWifiButton() {

  bool reading = digitalRead(WIFI_BUTTON_PIN);

  if (reading != lastWifiButtonReading) {

    lastWifiButtonChange = millis();

    lastWifiButtonReading = reading;
  }

  if (millis() - lastWifiButtonChange >=
      BUTTON_DEBOUNCE) {

    if (reading != stableWifiButtonState) {

      stableWifiButtonState = reading;

      // Active LOW button press.
      if (stableWifiButtonState == LOW) {

        currentScreen = SCREEN_WIFI_INFO;

        lastWifiScreenConnected = (WiFi.status() == WL_CONNECTED);
        lastWifiScreenRefresh = millis();

        displayNeedsUpdate = true;

        Serial.println();
        Serial.println("DISPLAY MODE: WIFI INFO");
      }
    }
  }
}

// =====================================================
// OLED DISPLAY
// =====================================================

void updateDisplay() {

  if (currentScreen == SCREEN_IMAGE_IF_UH24) {

    display.clearDisplay();
    display.drawBitmap(0, 0, BITMAP_IF_UH24, 128, 64, SSD1306_WHITE);
    display.display();
    return;
  }

  if (currentScreen == SCREEN_IMAGE_CI2026) {

    display.clearDisplay();
    display.drawBitmap(0, 0, BITMAP_CI2026, 128, 64, SSD1306_WHITE);
    display.display();
    return;
  }

  if (currentScreen == SCREEN_FIREBASE_LOG) {

    drawFirebaseLogScreen();
    return;
  }

  if (currentScreen == SCREEN_WIFI_INFO) {

    drawWifiInfoScreen();
    return;
  }

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(0, 0);

  display.println("ENVIRONMENT MONITOR");

  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  // -----------------------------------------------
  // DHT22 DISPLAY
  // -----------------------------------------------

  if (displayMode) {

    display.setCursor(0, 17);

    display.println("DHT22 SENSOR");

    display.setCursor(0, 31);

    display.print("Temperature: ");

    if (dhtValid) {

      display.print(temperatureDHT, 1);

      display.println(" C");

    } else {

      display.println("ERROR");
    }

    display.setCursor(0, 43);

    display.print("Humidity: ");

    if (dhtValid) {

      display.print(humidityDHT, 1);

      display.println(" %");

    } else {

      display.println("ERROR");
    }
  }

  // -----------------------------------------------
  // DS18B20 DISPLAY
  // -----------------------------------------------

  else {

    display.setCursor(0, 17);

    display.println("DS18B20 SENSOR");

    display.setCursor(0, 34);

    display.print("Temperature: ");

    if (dsValid) {

      display.print(temperatureDS, 2);

      display.println(" C");

    } else {

      display.println("ERROR");
    }
  }

  display.drawLine(0, 53, 127, 53, SSD1306_WHITE);

  display.setCursor(0, 56);

  display.print("WiFi: ");

  if (WiFi.status() == WL_CONNECTED) {

    display.print("CONNECTED");

  } else {

    display.print("OFFLINE");
  }

  display.display();
}

// =====================================================
// WIFI INFO DISPLAY
// =====================================================

void drawWifiInfoScreen() {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("WIFI STATUS & INFO");

  display.drawLine(0, 8, 127, 8, SSD1306_WHITE);

  bool connected = (WiFi.status() == WL_CONNECTED);

  display.setCursor(0, 10);
  display.print("Status: ");
  display.println(connected ? "CONNECTED" : "DISCONNECTED");

  display.setCursor(0, 19);
  display.print("SSID  : ");
  display.println(WIFI_SSID);

  display.setCursor(0, 28);
  display.print("Pass  : ");
  display.println(WIFI_PASSWORD);

  display.setCursor(0, 37);
  display.print("IP    : ");
  if (connected) {
    display.println(WiFi.localIP());
  } else {
    display.println("-");
  }

  display.setCursor(0, 46);
  display.print("RSSI  : ");
  if (connected) {
    display.print(WiFi.RSSI());
    display.println(" dBm");
  } else {
    display.println("OFFLINE");
  }

  unsigned long elapsed = millis() - lastFirebaseUpload;
  unsigned long remainingMs = (elapsed < FIREBASE_INTERVAL)
                                ? (FIREBASE_INTERVAL - elapsed)
                                : 0;
  unsigned long remainingSec = (remainingMs + 999UL) / 1000UL;
  unsigned int minutes = remainingSec / 60UL;
  unsigned int seconds = remainingSec % 60UL;

  display.setCursor(0, 55);
  display.print("Upload: ");
  if (remainingMs == 0) {
    if (!connected || !app.ready()) {
      display.println("WAIT SYNC");
    } else {
      display.println("NOW...");
    }
  } else {
    char countdownBuf[12];
    snprintf(countdownBuf, sizeof(countdownBuf), "%02u:%02u", minutes, seconds);
    display.println(countdownBuf);
  }

  display.display();
}

// =====================================================
// FIREBASE HISTORY DISPLAY & FETCH
// =====================================================

void drawFirebaseLogScreen() {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("FIREBASE LOG");

  display.setCursor(84, 0);
  if (WiFi.status() != WL_CONNECTED) {
    display.print("OFFLINE");
  } else if (firebaseHistoryFetching) {
    display.print("SYNC...");
  } else if (firebaseHistoryError && firebaseLogCount == 0) {
    display.print("FB ERR");
  } else if (firebaseLogCount > 0) {
    display.print("OK");
  }

  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  if (firebaseLogCount == 0) {

    display.setCursor(0, 24);

    if (firebaseHistoryFetching) {
      display.println("Loading history");
      display.println("from Firebase...");
    } else if (WiFi.status() != WL_CONNECTED) {
      display.println("WiFi disconnected.");
      display.println("No cached logs.");
    } else if (firebaseHistoryError) {
      display.println("Failed to load");
      display.println("Firebase history.");
    } else {
      display.println("No upload history");
      display.println("in Firebase yet.");
    }

  } else {

    for (int i = 0; i < firebaseLogCount; i++) {

      int baseY = 11 + (i * 18);

      display.setCursor(0, baseY);
      display.print(firebaseLogs[i].timestamp);

      char tempStr[10];
      char humStr[10];
      char dataLine[24];

      if (firebaseLogs[i].hasTemp) {
        snprintf(tempStr, sizeof(tempStr), "%.1fC", firebaseLogs[i].temperature);
      } else {
        snprintf(tempStr, sizeof(tempStr), "ERR");
      }

      if (firebaseLogs[i].hasHumidity) {
        snprintf(humStr, sizeof(humStr), "%.1f%%", firebaseLogs[i].humidity);
      } else {
        snprintf(humStr, sizeof(humStr), "ERR");
      }

      snprintf(dataLine, sizeof(dataLine), "T:%-6s H:%s", tempStr, humStr);

      display.setCursor(0, baseY + 8);
      display.print(dataLine);

      if (i < firebaseLogCount - 1) {
        display.drawLine(0, baseY + 16, 127, baseY + 16, SSD1306_WHITE);
      }
    }
  }

  display.display();
}

void fetchFirebaseHistory() {

  if (firebaseHistoryFetching &&
      (millis() - lastFirebaseHistoryFetch < 15000UL)) {
    return;
  }

  if (!firebaseInitialized ||
      !app.ready() ||
      WiFi.status() != WL_CONNECTED) {
    return;
  }

  firebaseHistoryFetching = true;
  firebaseHistoryError = false;
  lastFirebaseHistoryFetch = millis();

  DatabaseOptions options;
  options.filter.orderBy("$key");
  options.filter.limitToLast(MAX_FIREBASE_LOGS);

  Database.get(
    aClient,
    "/SensorHistory",
    options,
    firebaseCallback,
    "sensorHistoryFetch"
  );
}

const char* skipJsonWhitespace(const char *p, const char *end) {

  while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
    p++;
  }

  return p;
}

const char* parseJsonString(const char *p, const char *end, char *out, size_t outSize) {

  if (p >= end || *p != '"') {
    return nullptr;
  }

  p++;

  size_t idx = 0;

  while (p < end) {

    char c = *p++;

    if (c == '"') {

      if (out != nullptr && outSize > 0) {
        out[idx] = '\0';
      }

      return p;
    }

    if (c == '\\' && p < end) {
      c = *p++;
    }

    if (out != nullptr && idx + 1 < outSize) {
      out[idx++] = c;
    }
  }

  return nullptr;
}

const char* findJsonValueEnd(const char *p, const char *end) {

  if (p >= end) {
    return end;
  }

  if (*p == '"') {
    const char *next = parseJsonString(p, end, nullptr, 0);
    return (next != nullptr) ? next : end;
  }

  if (*p == '{' || *p == '[') {

    int depth = 0;
    bool inString = false;

    while (p < end) {

      char c = *p++;

      if (inString) {

        if (c == '\\' && p < end) {
          p++;
        } else if (c == '"') {
          inString = false;
        }

      } else {

        if (c == '"') {
          inString = true;
        } else if (c == '{' || c == '[') {
          depth++;
        } else if (c == '}' || c == ']') {
          depth--;
          if (depth == 0) {
            return p;
          }
        }
      }
    }

    return end;
  }

  while (p < end && *p != ',' && *p != '}' && *p != ']' &&
         *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') {
    p++;
  }

  return p;
}

bool findJsonKeyValue(
  const char *objStart,
  const char *objEnd,
  const char *targetKey,
  const char **valStart,
  const char **valEnd
) {

  const char *p = skipJsonWhitespace(objStart, objEnd);

  if (p >= objEnd || *p != '{') {
    return false;
  }

  p++;

  while (p < objEnd) {

    p = skipJsonWhitespace(p, objEnd);

    if (p < objEnd && *p == ',') {
      p++;
      p = skipJsonWhitespace(p, objEnd);
    }

    if (p >= objEnd || *p == '}') {
      break;
    }

    char keyBuf[48];
    const char *afterKey = parseJsonString(p, objEnd, keyBuf, sizeof(keyBuf));

    if (afterKey == nullptr) {
      break;
    }

    p = skipJsonWhitespace(afterKey, objEnd);

    if (p >= objEnd || *p != ':') {
      break;
    }

    p = skipJsonWhitespace(p + 1, objEnd);

    const char *vStart = p;
    const char *vEnd = findJsonValueEnd(vStart, objEnd);

    if (strcmp(keyBuf, targetKey) == 0) {
      *valStart = vStart;
      *valEnd = vEnd;
      return true;
    }

    p = vEnd;
  }

  return false;
}

bool parseJsonNumber(const char *valStart, const char *valEnd, float *outVal) {

  if (valStart >= valEnd) {
    return false;
  }

  char numBuf[32];
  size_t len = (size_t)(valEnd - valStart);

  if (len >= sizeof(numBuf)) {
    len = sizeof(numBuf) - 1;
  }

  memcpy(numBuf, valStart, len);
  numBuf[len] = '\0';

  char *endPtr = nullptr;
  float val = strtof(numBuf, &endPtr);

  if (endPtr == numBuf || isnan(val) || isinf(val)) {
    return false;
  }

  *outVal = val;
  return true;
}

bool parseJsonUint64(const char *valStart, const char *valEnd, uint64_t *outVal) {

  if (valStart >= valEnd) {
    return false;
  }

  char numBuf[32];
  size_t len = (size_t)(valEnd - valStart);

  if (len >= sizeof(numBuf)) {
    len = sizeof(numBuf) - 1;
  }

  memcpy(numBuf, valStart, len);
  numBuf[len] = '\0';

  char *endPtr = nullptr;
  unsigned long long val = strtoull(numBuf, &endPtr, 10);

  if (endPtr == numBuf) {
    return false;
  }

  *outVal = (uint64_t)val;
  return true;
}

void formatFirebaseTimestamp(
  const char *rawTs,
  const char *fallbackKey,
  char *out,
  size_t outSize
) {

  if (outSize == 0) {
    return;
  }

  if (rawTs != nullptr && rawTs[0] != '\0') {

    size_t len = strlen(rawTs);

    if (len >= 19 && rawTs[4] == '-' && rawTs[7] == '-' &&
        (rawTs[10] == ' ' || rawTs[10] == 'T')) {

      size_t copyLen = (19 < outSize - 1) ? 19 : (outSize - 1);
      memcpy(out, rawTs, copyLen);
      if (copyLen > 10) {
        out[10] = ' ';
      }
      out[copyLen] = '\0';
      return;
    }

    size_t copyLen = (len < outSize - 1) ? len : (outSize - 1);
    memcpy(out, rawTs, copyLen);
    out[copyLen] = '\0';
    return;
  }

  if (fallbackKey != nullptr && fallbackKey[0] != '\0') {

    size_t len = strlen(fallbackKey);
    size_t copyLen = (len < outSize - 1) ? len : (outSize - 1);

    memcpy(out, fallbackKey, copyLen);
    out[copyLen] = '\0';

    if (copyLen >= 19 && out[4] == '-' && out[7] == '-' && out[10] == '_') {
      out[10] = ' ';
      if (out[13] == '-') out[13] = ':';
      if (out[16] == '-') out[16] = ':';
    }

    return;
  }

  snprintf(out, outSize, "Unknown time");
}

bool isNewerLogEntry(const FirebaseLogEntry &a, const FirebaseLogEntry &b) {

  if (a.unixMs != b.unixMs) {
    return a.unixMs > b.unixMs;
  }

  return strcmp(a.key, b.key) > 0;
}

void parseFirebaseHistory(const char *json) {

  firebaseLogCount = 0;
  firebaseHistoryError = false;

  for (int i = 0; i < MAX_FIREBASE_LOGS; i++) {
    firebaseLogs[i].valid = false;
  }

  if (json == nullptr) {
    return;
  }

  const char *end = json + strlen(json);
  const char *p = skipJsonWhitespace(json, end);

  if (p >= end || strncmp(p, "null", 4) == 0 || *p != '{') {
    return;
  }

  p++;

  while (p < end) {

    p = skipJsonWhitespace(p, end);

    if (p < end && *p == ',') {
      p++;
      p = skipJsonWhitespace(p, end);
    }

    if (p >= end || *p == '}') {
      break;
    }

    FirebaseLogEntry entry;
    memset(&entry, 0, sizeof(entry));

    const char *afterKey = parseJsonString(p, end, entry.key, sizeof(entry.key));

    if (afterKey == nullptr) {
      break;
    }

    p = skipJsonWhitespace(afterKey, end);

    if (p >= end || *p != ':') {
      break;
    }

    p = skipJsonWhitespace(p + 1, end);

    const char *vStart = p;
    const char *vEnd = findJsonValueEnd(vStart, end);

    if (vStart < vEnd && *vStart == '{') {

      const char *tsStart = nullptr;
      const char *tsEnd = nullptr;
      char rawTs[40] = "";

      if (findJsonKeyValue(vStart, vEnd, "TimestampReadable", &tsStart, &tsEnd)) {
        parseJsonString(tsStart, tsEnd, rawTs, sizeof(rawTs));
      } else if (findJsonKeyValue(vStart, vEnd, "Timestamp", &tsStart, &tsEnd)) {
        parseJsonString(tsStart, tsEnd, rawTs, sizeof(rawTs));
      }

      formatFirebaseTimestamp(rawTs, entry.key, entry.timestamp, sizeof(entry.timestamp));

      const char *unixStart = nullptr;
      const char *unixEnd = nullptr;

      if (findJsonKeyValue(vStart, vEnd, "TimestampUnixMs", &unixStart, &unixEnd)) {
        parseJsonUint64(unixStart, unixEnd, &entry.unixMs);
      }

      const char *dhtStart = nullptr;
      const char *dhtEnd = nullptr;

      if (findJsonKeyValue(vStart, vEnd, "DHT22", &dhtStart, &dhtEnd) &&
          dhtStart < dhtEnd && *dhtStart == '{') {

        const char *fStart = nullptr;
        const char *fEnd = nullptr;

        if (findJsonKeyValue(dhtStart, dhtEnd, "Temperature", &fStart, &fEnd)) {
          entry.hasTemp = parseJsonNumber(fStart, fEnd, &entry.temperature);
        }

        if (findJsonKeyValue(dhtStart, dhtEnd, "Humidity", &fStart, &fEnd)) {
          entry.hasHumidity = parseJsonNumber(fStart, fEnd, &entry.humidity);
        }
      }

      if (!entry.hasTemp) {

        const char *dsStart = nullptr;
        const char *dsEnd = nullptr;

        if (findJsonKeyValue(vStart, vEnd, "DS18B20", &dsStart, &dsEnd) &&
            dsStart < dsEnd && *dsStart == '{') {

          const char *fStart = nullptr;
          const char *fEnd = nullptr;

          if (findJsonKeyValue(dsStart, dsEnd, "Temperature", &fStart, &fEnd)) {
            entry.hasTemp = parseJsonNumber(fStart, fEnd, &entry.temperature);
          }
        }
      }

      entry.valid = true;

      if (firebaseLogCount < MAX_FIREBASE_LOGS) {
        firebaseLogs[firebaseLogCount++] = entry;
      } else if (isNewerLogEntry(entry, firebaseLogs[MAX_FIREBASE_LOGS - 1])) {
        firebaseLogs[MAX_FIREBASE_LOGS - 1] = entry;
      }

      for (int i = firebaseLogCount - 1; i > 0; i--) {
        if (isNewerLogEntry(firebaseLogs[i], firebaseLogs[i - 1])) {
          FirebaseLogEntry tmp = firebaseLogs[i - 1];
          firebaseLogs[i - 1] = firebaseLogs[i];
          firebaseLogs[i] = tmp;
        }
      }
    }

    p = vEnd;
  }
}

// =====================================================
// FIREBASE UPLOAD
// =====================================================

void uploadToFirebase() {

  if (!firebaseInitialized || !app.ready()) {

    Serial.println("FIREBASE NOT READY!");

    return;
  }

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("WIFI NOT CONNECTED!");

    return;
  }

  Serial.println();

  Serial.println("============================");

  Serial.println("FIREBASE UPLOAD");

  Serial.println("============================");

  // -----------------------------------------------
  // GENERATE SHARED TIMESTAMPS
  // -----------------------------------------------

  struct timeval tv;

  if (gettimeofday(&tv, nullptr) != 0 || tv.tv_sec < 1700000000) {
    Serial.println("INVALID SYSTEM TIME!");
    return;
  }

  // Unix timestamp in milliseconds
  uint64_t timestampUnixMs =
      ((uint64_t)tv.tv_sec * 1000ULL) +
      (tv.tv_usec / 1000);

  // Convert to local time (UTC+8)
  struct tm timeinfo;
  localtime_r(&tv.tv_sec, &timeinfo);

  // Human-readable timestamp
  char timestampBuffer[40];

  strftime(
    timestampBuffer,
    sizeof(timestampBuffer),
    "%Y-%m-%d %H:%M:%S",
    &timeinfo
  );

  char timestampReadable[50];

  snprintf(
    timestampReadable,
    sizeof(timestampReadable),
    "%s.%03ld +08:00",
    timestampBuffer,
    (long)(tv.tv_usec / 1000)
  );

  // Firebase JSON writer
  JsonWriter writer;

  // History key: YYYY-MM-DD_HH-MM-SS
  char historyKey[30];

  strftime(
    historyKey,
    sizeof(historyKey),
    "%Y-%m-%d_%H-%M-%S",
    &timeinfo
  );

  Serial.print("Unix Timestamp: ");
  Serial.println((unsigned long long)timestampUnixMs);

  Serial.print("Readable Timestamp: ");
  Serial.println(timestampReadable);

  // -----------------------------------------------
  // DHT22 JSON
  // -----------------------------------------------

  object_t dhtStatus;
  object_t dhtTemperature;
  object_t dhtHumidity;

  object_t dhtJSON;

  writer.create(
    dhtStatus,
    "Status",
    string_t(dhtValid ? "OK" : "ERROR")
  );

  if (dhtValid) {

    writer.create(
      dhtTemperature,
      "Temperature",
      number_t(temperatureDHT, 2)
    );

    writer.create(
      dhtHumidity,
      "Humidity",
      number_t(humidityDHT, 2)
    );

    writer.join(
      dhtJSON,
      3,
      dhtTemperature,
      dhtHumidity,
      dhtStatus
    );

  } else {

    writer.join(
      dhtJSON,
      1,
      dhtStatus
    );
  }

  // -----------------------------------------------
  // DS18B20 JSON
  // -----------------------------------------------

  object_t dsStatus;
  object_t dsTemperature;

  object_t dsJSON;

  writer.create(
    dsStatus,
    "Status",
    string_t(dsValid ? "OK" : "ERROR")
  );

  if (dsValid) {

    writer.create(
      dsTemperature,
      "Temperature",
      number_t(temperatureDS, 2)
    );

    writer.join(
      dsJSON,
      2,
      dsTemperature,
      dsStatus
    );

  } else {

    writer.join(
      dsJSON,
      1,
      dsStatus
    );
  }

  // -----------------------------------------------
  // COMBINE SENSOR DATA AND TIMESTAMPS
  // -----------------------------------------------

  object_t dhtNode;
  object_t dsNode;

  object_t unixTimestampNode;
  object_t readableTimestampNode;

  object_t finalJSON;

  // Sensor nodes
  writer.create(dhtNode, "DHT22", dhtJSON);
  writer.create(dsNode, "DS18B20", dsJSON);

  // Shared timestamp nodes
  writer.create(
    unixTimestampNode,
    "TimestampUnixMs",
    number_t((double)timestampUnixMs, 0)
  );

  writer.create(
    readableTimestampNode,
    "TimestampReadable",
    string_t(timestampReadable)
  );

  // Combine everything into one JSON object
  writer.join(
    finalJSON,
    4,
    unixTimestampNode,
    readableTimestampNode,
    dhtNode,
    dsNode
  );

  // -----------------------------------------------
  // UPDATE LATEST SENSOR DATA
  // -----------------------------------------------

  Serial.println("Updating latest sensor data...");

  Database.set<object_t>(
    aClient,
    "/Sensors",
    finalJSON,
    firebaseCallback,
    "sensorUpload"
  );

  // -----------------------------------------------
  // SAVE HISTORICAL SENSOR DATA
  // -----------------------------------------------

  Serial.println("Saving historical sensor data...");

  String historyPath =
      "/SensorHistory/" + String(historyKey);

  Database.set<object_t>(
    aClient,
    historyPath,
    finalJSON,
    firebaseCallback,
    "sensorHistoryUpload"
  );

  Serial.print("History path: ");
  Serial.println(historyPath);
}
// =====================================================
// FIREBASE CALLBACK
// =====================================================

void firebaseCallback(AsyncResult &result) {

  if (result.isError()) {

    Serial.println();

    Serial.println("FIREBASE UPLOAD FAILED!");

    Serial.print("Error: ");

    Serial.println(result.error().message());

    Serial.print("Error code: ");

    Serial.println(result.error().code());

    if (result.uid() == "sensorHistoryFetch") {

      firebaseHistoryFetching = false;
      firebaseHistoryError = true;

      if (currentScreen == SCREEN_FIREBASE_LOG) {
        displayNeedsUpdate = true;
      }
    }
  }

  if (result.isEvent()) {

    Serial.print("Firebase event: ");

    Serial.println(result.eventLog().message());
  }

  if (result.isDebug()) {

    Serial.print("Firebase debug: ");

    Serial.println(result.debug());
  }

  if (result.available()) {

    Serial.println();

    Serial.println("FIREBASE RESPONSE:");

    Serial.println(result.c_str());

    if (result.uid() == "sensorHistoryFetch") {

      Serial.println("HISTORY RESPONSE RECEIVED");

      firebaseHistoryFetching = false;

      parseFirebaseHistory(result.c_str());

      if (currentScreen == SCREEN_FIREBASE_LOG) {
        displayNeedsUpdate = true;
      }

    } else {

      Serial.println("UPLOAD RESPONSE RECEIVED");

      if (result.uid() == "sensorHistoryUpload") {
        fetchFirebaseHistory();
      }
    }
  }
}