#pragma once

// ============================================================
//  Shared declarations
//  Gemeinsame Deklarationen
// ============================================================
// Macht Variablen und Funktionen in allen .cpp-Dateien bekannt.
// Makes variables and functions visible in all .cpp files.
// Die Werte stehen in main.cpp. / The values are set in main.cpp.

#include <Arduino.h>
#include <Adafruit_ST7789.h>
#include <ScioSense_ENS160.h>
#include <Adafruit_AHTX0.h>

// ============================================================
//  Pin assignment: inputs
//  Pin-Belegung: Bedienelemente
//
//  Ändern, wenn Encoder oder Taste an anderen GPIOs haengen.
//  Change if the encoder or button use other GPIOs.
//  Taster schalten gegen GND (interner Pull-up).
//  Buttons connect to GND (internal pull-up).
// ============================================================
#define ENC_BUTTON 33
#define ENC_A 4
#define ENC_B 19
#define BACK_BUTTON 26

enum Mode {
  SET, RUN, PAUSE, SET_SECONDS,
  SET_MINUTES, START_MENU, MONITOR, STOPWATCH, STOPWATCH_RUN, STOPWATCH_PAUSE,
};
// Globale Variablen
// Global variables
extern ScioSense_ENS160 ens160;
extern Adafruit_AHTX0 aht;
extern Adafruit_ST7789 tft;
extern Mode mode;
extern Mode currentMode;
extern Mode lastMode;
extern int menu;
extern int currentSelection;
extern int lastSelection;
extern bool forceRedrawTimer;
extern bool forceRedrawStopwatch;
extern bool forceRedrawAir;
extern bool forceRedrawweather;
extern bool forceRedrawicon;
extern bool forceRedrawScale;
extern int lastEncoderA;
extern unsigned long lastEncoderTime;
extern const unsigned long encoderDebounce;
extern unsigned long lastBackPressTime;
extern const unsigned long backButtonLockTime;
extern int clockHour;
extern int clockMinute;
extern int clockSecond;
extern unsigned long lastClockTickMillis;
extern unsigned long clockLastShownSecond;
extern float airTemperature;
extern float airHumidity;
extern float airTemperatureDisplay;
extern int airCo2;
extern int airTvoc;
extern unsigned long lastAirUpdateTime;
extern unsigned long lastScaleUpdateTime;
extern float weatherTemperature;
extern int rainProbability;
extern int weatherCode;
extern unsigned long lastWeatherRequestTime;
extern bool weatherDataAvailable;
extern unsigned long lastWeatherUpdateTime;
extern unsigned long lasticonUpdateTime;
extern const int batteryPin;
extern const float batteryVoltagePoints[];
extern const int batteryPercentPoints[];
extern unsigned long lastBatteryUpdateTime;
extern bool timerLastButtonState;
extern unsigned long timerLastShownSeconds;
extern unsigned long timerDuration;
extern unsigned long timerRemaining;
extern unsigned long timerTarget;
extern unsigned long timerSeconds;
extern unsigned long timerMinutes;
extern unsigned long timerDisplaySeconds;
extern unsigned long timerLastClickTime;
extern const unsigned long timerDoubleClickTime;
extern bool timerWaitingForSecondClick;
extern unsigned long stopwatchElapsed;
extern unsigned long stopwatchDisplayTime;
extern unsigned long stopwatchStartMillis;
extern unsigned long stopwatchMinutes;
extern unsigned long stopwatchDisplaySeconds;
extern unsigned long stopwatchLastShownSeconds;
extern unsigned long lastApiRequestTime;

// Funktionen
// Functions
void action1();
void holeZeitVonAPI();
void berechneInterneUhrzeit();
void zeigeZeit();
void holeWetterVonAPI();
void zeigeWetter();
void zeichneWetterIcons();
void zeigeluft();
void zeichneLuftSkala();
void updateMenu();
void executeAction();
void action2();
void action3();
void displayHardReset();
void displayStart();
