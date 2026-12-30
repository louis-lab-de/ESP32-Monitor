#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeMono18pt7b.h>
#include "globals.h"

// ============================================================
//  Stopwatch
//  Stoppuhr
// ============================================================

// Encoder-Taste: Start/Pause. Zurück-Taste: Reset bzw. Menü.
// Encoder button: start/pause. Back button: reset or menu.
void action3() {
  currentMode = STOPWATCH;

  if (mode == STOPWATCH) {
    stopwatchStartMillis = millis();
    stopwatchElapsed = 0;
  }

  // Start/Pause-Taste
  // Start/pause button
  if (digitalRead(ENC_BUTTON) == LOW) {
    if (mode == STOPWATCH_RUN) {
      stopwatchElapsed = millis() - stopwatchStartMillis;
      mode = STOPWATCH_PAUSE;
    }
    else if (mode == STOPWATCH || mode == STOPWATCH_PAUSE) {
      mode = STOPWATCH_RUN;
    }
    delay(200);
  }

  stopwatchDisplayTime = stopwatchElapsed / 1000;
  stopwatchMinutes = stopwatchDisplayTime / 60;
  stopwatchDisplaySeconds = stopwatchDisplayTime % 60;

  // Zeit berechnen
  // Calculate time
  if (mode == STOPWATCH_RUN) {
    stopwatchElapsed = millis() - stopwatchStartMillis;
  }

  if (mode == STOPWATCH_PAUSE) {
    stopwatchStartMillis = millis() - stopwatchElapsed;
  }

  // Anzeige
  // Display
  if (stopwatchDisplaySeconds != stopwatchLastShownSeconds || forceRedrawStopwatch == true) {
    stopwatchLastShownSeconds = stopwatchDisplaySeconds;
    forceRedrawStopwatch = false;

    tft.setFont(&FreeMono18pt7b);
    tft.setTextColor(ST77XX_BLACK);
    tft.setTextSize(2);
    tft.fillRect(20, 80, 290, 80, ST77XX_WHITE);
    tft.setCursor(40, 130);

    if (stopwatchMinutes < 10)
      tft.print("0");
    tft.print(stopwatchMinutes);

    tft.print(":");

    if (stopwatchDisplaySeconds < 10)
      tft.print("0");
    tft.print(stopwatchDisplaySeconds);

    tft.setFont(&FreeSans9pt7b);
    tft.setTextSize(1);
    tft.setCursor(10, 40);
    tft.print("stopwatch:");
  }

  // Zurück/Reset-Taste
  // Back/reset button
  if (digitalRead(BACK_BUTTON) == LOW && millis() - lastBackPressTime >= backButtonLockTime) {
    if (stopwatchElapsed > 0){
      mode = STOPWATCH;
      lastBackPressTime = millis();
    }
    else{
      stopwatchLastShownSeconds = 9999;
      mode = START_MENU;
      updateMenu();
      lastBackPressTime = millis();
    }
  }
}
