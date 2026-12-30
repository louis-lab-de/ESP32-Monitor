// ============================================================
//  Libraries
//  Bibliotheken
// ============================================================
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include <Wire.h>
#include <ScioSense_ENS160.h>
#include <Adafruit_AHTX0.h>
#include "secrets.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/FreeMono12pt7b.h>
#include <Fonts/FreeMono18pt7b.h>
#include <Fonts/TomThumb.h>

#include "globals.h"

// ============================================================
//  Sensors
//  Sensoren
//
//  I2C-Adresse des ENS160: je nach Modul ENS160_I2CADDR_0 oder _1.
//  ENS160 I2C address: ENS160_I2CADDR_0 or _1, depending on the module.
// ============================================================
ScioSense_ENS160 ens160(ENS160_I2CADDR_1);
Adafruit_AHTX0 aht;

// ============================================================
//  Display settings
//  Display-Einstellungen
//
//  Pins an die eigene Verdrahtung anpassen.
//  Adjust the pins to match your wiring.
// ============================================================
#define TFT_CS   5
#define TFT_DC   16
#define TFT_RST  27

// Anzahl der Display-Starts und Pause dazwischen (ms).
// Number of display start attempts and pause between them (ms).
// Klappte nach 5-7 Versuchen. Bleibt der Bildschirm weiss: DISPLAY_START_ATTEMPTS
// erhöhen oder DISPLAY_START_PAUSE auf 500 setzen.
// Worked after 5-7 attempts. If the screen stays white, raise DISPLAY_START_ATTEMPTS
// or set DISPLAY_START_PAUSE to 500.
#define DISPLAY_START_ATTEMPTS 30
#define DISPLAY_START_PAUSE    100

// RST wird in displayHardReset() selbst gepulst, daher -1.
// RST is pulsed manually in displayHardReset(), hence -1.
Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, -1);

// ============================================================
//  Global states and variables
//  Globale Zustände und Variablen
// ============================================================

// Menü und Modus
// Menu and mode
Mode mode = START_MENU;
Mode currentMode = START_MENU;
Mode lastMode = START_MENU;

int menu = 1;
int currentSelection = 1;
int lastSelection = 1;

// Neuzeichnen-Flags
// Redraw flags
bool forceRedrawTimer = false;
bool forceRedrawStopwatch = false;
bool forceRedrawAir = false;
bool forceRedrawweather = false;
bool forceRedrawicon = false;
bool forceRedrawScale = false;

// Drehgeber. encoderDebounce = Entprellzeit in ms (bei Prellen erhöhen).
// Rotary encoder. encoderDebounce = debounce time in ms (raise if it bounces).
int lastEncoderA;
unsigned long lastEncoderTime = 0;
const unsigned long encoderDebounce = 3;

// Zurück-Taste: Sperrzeit in ms nach einem Druck (ohne delay).
// Back button: lock time in ms after a press (without delay).
unsigned long lastBackPressTime = 0;
const unsigned long backButtonLockTime = 200;

// Uhr
// Clock
int clockHour = 0;
int clockMinute = 0;
int clockSecond = 0;

unsigned long lastClockTickMillis = 0;
unsigned long clockLastShownSecond = 9999;

String clockTimeText;
String clockDateText;

// Luftqualität
// Air quality
float airTemperature;
float airHumidity;
float airTemperatureDisplay;
int airCo2;
int airTvoc;
unsigned long lastAirUpdateTime = 0;
unsigned long lastScaleUpdateTime =0;

// Wetter
// Weather
float weatherTemperature = 0.0;
int rainProbability = 0;
int weatherCode = 0;
unsigned long lastWeatherRequestTime = 0;
bool weatherDataAvailable = false;
unsigned long lastWeatherUpdateTime = 0;
unsigned long lasticonUpdateTime = 0;
// Batterie. batteryPin = ADC-Eingang (bei anderer Verdrahtung aendern).
// Battery. batteryPin = ADC input (change for different wiring).
const int batteryPin = 34;

// Kennlinie Spannung (V) zu Ladestand (%), passend zum eigenen Akku.
// Voltage (V) to charge (%) curve, should match your battery.
// Beide Tabellen haben 10 zusammengehörige Eintraege.
// Both tables hold 10 matching entries.
const float batteryVoltagePoints[] = {
  4.20, 4.10, 4.00, 3.90, 3.80,
  3.70, 3.60, 3.50, 3.40, 3.30
};

const int batteryPercentPoints[] = {
  100, 90, 80, 65, 45,
  30, 15, 8, 4, 0
};

unsigned long lastBatteryUpdateTime = 0;

// Timer. timerDoubleClickTime = maximaler Abstand eines Doppelklicks (ms).
// Timer. timerDoubleClickTime = maximum gap for a double click (ms).
bool timerLastButtonState = HIGH;
unsigned long timerLastShownSeconds = 9999;
unsigned long timerDuration = 0;
unsigned long timerRemaining = 0;
unsigned long timerTarget = 0;
unsigned long timerSeconds;
unsigned long timerMinutes;
unsigned long timerDisplaySeconds;
unsigned long timerLastClickTime = 0;
const unsigned long timerDoubleClickTime = 300;
bool timerWaitingForSecondClick = false;

// Stoppuhr
// Stopwatch
unsigned long stopwatchElapsed = 0;
unsigned long stopwatchDisplayTime = 0;
unsigned long stopwatchStartMillis = 0;
unsigned long stopwatchMinutes;
unsigned long stopwatchDisplaySeconds;
unsigned long stopwatchLastShownSeconds;

// ============================================================
//  WiFi settings
//  WLAN-Einstellungen
//
//  SSID und Passwort in secrets.h eintragen, nicht hier.
//  Enter SSID and password in secrets.h, not here.
//  Der ESP32 benötigt ein 2,4-GHz-Netz (klassischer ESP32).
//  The classic ESP32 needs a 2.4 GHz network.
// ============================================================
const char* wifiSsid = WIFI_SSID;
const char* wifiPassword = WIFI_PASSWORD;
unsigned long lastApiRequestTime = 0;

// ============================================================
//  Display functions
//  Display-Funktionen
// ============================================================
// Setzt das Display per RST-Pin zurück.
// Resets the display via the RST pin.
void displayHardReset() {
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_RST, HIGH); delay(50);
  digitalWrite(TFT_RST, LOW);  delay(50);
  digitalWrite(TFT_RST, HIGH); delay(150);
}

// Initialisiert das Display mehrfach (240x320, Querformat).
// Initializes the display repeatedly (240x320, landscape).
// Auflösung und Rotation an das eigene Display anpassen.
// Adjust resolution and rotation to your display.
void displayStart() {
  for (int i = 1; i <= DISPLAY_START_ATTEMPTS; i++) {
    Serial.printf("Display-Start %d/%d\n", i, DISPLAY_START_ATTEMPTS);
    displayHardReset();
    tft.init(240, 320);
    tft.setRotation(3);
    tft.invertDisplay(true);
    tft.fillScreen(ST77XX_BLACK);
    delay(DISPLAY_START_PAUSE);
  }
}

// ============================================================
//  Setup
//  Initialisierung
// ============================================================

// Startet Sensoren, Display, Eingaben und WLAN.
// Starts sensors, display, inputs and WiFi.
void setup() {
  Serial.begin(115200);
  Serial.println("Start");

  // -- Sensors / Sensoren --
  // SPI: SCK 18, MOSI 23 | I2C: SDA 21, SCL 22 (bei Bedarf anpassen).
  // SPI: SCK 18, MOSI 23 | I2C: SDA 21, SCL 22 (adjust if needed).
  SPI.begin(18, -1, 23);
  Wire.begin(21, 22);
  ens160.setMode(ENS160_OPMODE_STD);
  analogReadResolution(12);
  analogSetPinAttenuation(batteryPin, ADC_11db);

  if (!aht.begin()) {
    Serial.println("AHT21 nicht gefunden!");
    while (1) delay(10);
  }

  if (!ens160.begin()) {
    Serial.println("ENS160 nicht gefunden!");
    while (1) delay(10);
  }

  ens160.setMode(ENS160_OPMODE_STD);

  // -- Display / Display --
  displayStart();
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print("Verbinde WLAN...");
  Serial.println("Display init fertig");

  // -- Inputs / Eingaben --
  pinMode(ENC_BUTTON, INPUT_PULLUP);
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(BACK_BUTTON, INPUT_PULLUP);
  lastEncoderA = digitalRead(ENC_A);

  // -- WiFi / WLAN --
  WiFi.begin(wifiSsid, wifiPassword);
  // Maximal 15 s auf die Verbindung warten.
  // Wait up to 15 s for the connection.
  unsigned long wifiConnectStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiConnectStart < 15000) {
    Serial.print("WiFi-Status: "); Serial.println(WiFi.status());
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? "\nWLAN verbunden!" : "\nWLAN Timeout");

  if (WiFi.status() == WL_CONNECTED) holeZeitVonAPI();
  updateMenu();
}

// ============================================================
//  Main loop
//  Hauptprogramm
// ============================================================

// Verarbeitet das Startmenue bzw. die aktive Funktion,
// Handles the start menu or the active function,
// zählt die Uhr weiter und aktualisiert die Batterieanzeige.
// keeps the clock running and updates the battery indicator.
void loop() {
  if (mode == START_MENU) {
    currentMode = START_MENU;
    forceRedrawTimer = true;
    forceRedrawStopwatch = true;
    forceRedrawAir = true;
    forceRedrawweather = true;
    forceRedrawicon = true;
    forceRedrawScale = true;

    // Drehgeber: Menüpunkt wählen.
    // Encoder: select menu entry.
    int currentEncoderA = digitalRead(ENC_A);
    if (currentEncoderA != lastEncoderA) {
      unsigned long now = millis();
      if (now - lastEncoderTime >= encoderDebounce) {
        lastEncoderTime = now;
        if (currentEncoderA == HIGH) {
          if (digitalRead(ENC_B) != currentEncoderA) {
            menu++;
          } else {
            menu--;
          }
          updateMenu();
        }
      }
      lastEncoderA = currentEncoderA;
    }

    // Taster: Auswahl bestätigen.
    // Button: confirm selection.
    if (digitalRead(ENC_BUTTON) == LOW) {
      delay(200);
      tft.fillScreen(ST77XX_WHITE);

      if (menu == 1) {
        mode = MONITOR;
      } else if (menu == 2) {
        mode = SET_SECONDS;
      }
      else if (menu == 3){
        mode = STOPWATCH;
      }
    }
  }
  else {
    executeAction();
  }
  berechneInterneUhrzeit();

  // ============================================================
  //  Battery indicator (every 5 s or on mode change)
  //  Batterieanzeige (alle 5 s oder bei Moduswechsel)
  // ============================================================
  if (millis() - lastBatteryUpdateTime >= 5000 || currentMode != lastMode || currentSelection != lastSelection) {
    lastBatteryUpdateTime = millis();
    lastMode = currentMode;
    lastSelection = currentSelection;

    // Mittelwert aus 20 Messungen.
    // Average of 20 readings.
    // Faktor 2.0 = Spannungsteiler 1:1; an die eigene Schaltung anpassen.
    // Factor 2.0 = 1:1 voltage divider; adjust to your circuit.
    unsigned long voltageSum = 0;
    for (int s = 0; s < 20; s++) {
      voltageSum += analogReadMilliVolts(batteryPin);
    }
    float voltage = (voltageSum / 20.0) / 1000.0 * 2.0;


    int percent = 0;

    if (voltage >= 4.20) {
      percent = 100;
    }

    else if (voltage <= 3.30) {
      percent = 0;
    }

    else {
      // Lineare Interpolation zwischen Stützpunkten.
      // Linear interpolation between curve points.
      for (int i = 0; i < 9; i++) {
        if (voltage <= batteryVoltagePoints[i] &&
            voltage >= batteryVoltagePoints[i + 1]) {
          float difference =
            (voltage - batteryVoltagePoints[i]) /
            (batteryVoltagePoints[i + 1] - batteryVoltagePoints[i]);

          percent = batteryPercentPoints[i] +
            difference * (batteryPercentPoints[i + 1] - batteryPercentPoints[i]);

          break;
        }
      }
    }


    int bars = map(percent, 0, 100, 0, 10);

    // Batterie-Balken
    // Battery bars
    for (int i = 0; i < 10; i++) {
      if (mode == MONITOR) {
        // Senkrechte Batterie (Monitor)
        // Vertical battery (monitor)
        if (i < bars) {
          tft.fillRect(177, 188 - i * 3, 10, 4, ST77XX_BLACK);
        }
        else {
          tft.fillRect(177, 188 - i * 3, 10, 4, ST77XX_WHITE);
        }
      }

      else {
        // Waagerechte Batterie (oben rechts)
        // Horizontal battery (top right)
        if (i < bars) {
          tft.fillRect(265 + i * 3, 15, 4, 10, ST77XX_BLACK);
        }
        else {
          tft.fillRect(265 + i * 3, 15, 4, 10, ST77XX_WHITE);
        }
      }
    }

    // Batterie-Rahmen: immer zeichnen, auch bei 0 Balken.
    // Battery frame: always drawn, even with 0 bars.
    if (mode == MONITOR) {
      tft.drawRect(174, 160, 16, 35, ST77XX_BLACK);
      tft.drawRect(177, 155, 10, 5, ST77XX_BLACK);
    }
    else {
      tft.drawRect(262, 12, 35, 16, ST77XX_BLACK);
      tft.drawRect(295, 15, 6, 10, ST77XX_BLACK);
    }
  }
}
