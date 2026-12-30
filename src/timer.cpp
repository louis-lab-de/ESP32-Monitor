#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeMono18pt7b.h>
#include "globals.h"

// ============================================================
//  Timer
//  Timer
// ============================================================

// Drehen: Zeit einstellen. Doppelklick: Sekunden/Minuten umschalten.
// Turn: set time. Double click: switch seconds/minutes.
// Einfachklick: Start/Pause. Zurück-Taste: Reset bzw. Menü.
// Single click: start/pause. Back button: reset or menu.
void action2() {
  currentMode = SET_SECONDS;

  // Drehgeber
  // Encoder
  int currentEncoderA = digitalRead(ENC_A);


  if (currentEncoderA != lastEncoderA) {
    unsigned long now = millis();

    if (now - lastEncoderTime >= encoderDebounce) {
      lastEncoderTime = now;

      // Nur auf die steigende Flanke reagieren.
      // React to the rising edge only.
      if (currentEncoderA == HIGH) {
        bool clockwise = (digitalRead(ENC_B) != currentEncoderA);

        if (mode == SET_SECONDS) {
          if (clockwise) {
            timerDuration += 1000;
          }
          else if (timerDuration >= 1000) {
            timerDuration -= 1000;
          }
        }
        else if (mode == SET_MINUTES) {
          if (clockwise) {
            timerDuration += 60000;
          }
          else if (timerDuration >= 60000) {
            timerDuration -= 60000;
          }
        }
      }
    }

    lastEncoderA = currentEncoderA;
  }

  // Taste: Doppelklick erkennen.
  // Button: detect double click.
  bool buttonState = digitalRead(ENC_BUTTON);

  if (timerLastButtonState == HIGH && buttonState == LOW) {
    unsigned long now = millis();

    if (timerWaitingForSecondClick &&
        now - timerLastClickTime < timerDoubleClickTime) {
      timerWaitingForSecondClick = false;

      if (mode == SET_SECONDS)
        mode = SET_MINUTES;
      else if (mode == SET_MINUTES)
        mode = SET_SECONDS;
    }
    else {
      timerWaitingForSecondClick = true;
      timerLastClickTime = now;
    }
  }
  timerLastButtonState = buttonState;


  // Einfachklick: Start/Pause/Weiter.
  // Single click: start/pause/resume.
  if (timerWaitingForSecondClick &&
      millis() - timerLastClickTime > timerDoubleClickTime) {
    timerWaitingForSecondClick = false;

    if (mode == SET_SECONDS || mode == SET_MINUTES) {
      timerTarget = millis() + timerDuration;
      mode = RUN;
    }
    else if (mode == RUN) {
      timerRemaining = timerTarget - millis();
      mode = PAUSE;
    }
    else if (mode == PAUSE) {
      timerTarget = millis() + timerRemaining;
      mode = RUN;
    }
  }

  // Zurücksetzen/Zurück
  // Reset/back
  if (digitalRead(BACK_BUTTON) == LOW && millis() - lastBackPressTime >= backButtonLockTime) {
    if (timerRemaining > 0 || timerDuration > 0) {
      timerDuration = 0;
      timerRemaining = 0;
      timerTarget = 0;
      mode = SET_SECONDS;
      lastBackPressTime = millis();
    }
    else {
      mode = START_MENU;
      updateMenu();
      lastBackPressTime = millis();
    }
  }


  // Restzeit berechnen.
  // Calculate remaining time.
  if (mode == RUN) {
    if (millis() < timerTarget)
      timerRemaining = timerTarget - millis();
    else {
      timerRemaining = 0;
      mode = SET_SECONDS;
    }
  }

  // Anzeige
  // Display
  unsigned long timerDisplayTime;


  if (mode == SET_SECONDS || mode == SET_MINUTES){
    timerDisplayTime = timerDuration;
  }else{
    timerDisplayTime = timerRemaining;
  }
  if(mode == SET_SECONDS || mode == SET_MINUTES){
    tft.setFont(&FreeSans9pt7b);
    tft.setTextSize(1);
    tft.setCursor(10, 40);
    tft.print("timer:");
  }

  timerSeconds = timerDisplayTime / 1000;
  timerMinutes = timerSeconds / 60;
  timerDisplaySeconds = timerSeconds % 60;

  if (timerSeconds != timerLastShownSeconds || forceRedrawTimer == true) {
    timerLastShownSeconds = timerSeconds;
    forceRedrawTimer = false;

    tft.setFont(&FreeMono18pt7b);
    tft.setTextSize(2);
    tft.fillRect(20, 80, 290, 80, ST77XX_WHITE);
    tft.setCursor(40, 120);

    // Minuten
    // Minutes
    tft.setTextColor(ST77XX_BLACK);
    if (timerMinutes < 10) tft.print("0");
    tft.print(timerMinutes);

    tft.print(":");

    // Sekunden
    // Seconds
    if (timerDisplaySeconds < 10) tft.print("0");
    tft.print(timerDisplaySeconds);

    // Aktives Feld markieren.
    // Mark the active field.
    tft.setTextSize(1);
    if (mode == SET_MINUTES) {
      tft.setCursor(50, 160);
      tft.print("^^");
    }
    else if (mode == SET_SECONDS) {
      tft.setCursor(160, 160);
      tft.print("^^");
    }

    // Balken-Parameter (Position und Größe in Pixeln).
    // Progress bar parameters (position and size in pixels).
    int barWidth = 260;
    int barHeight = 10;
    int barX = 20;
    int barY = 200;
    int borderThickness = 3;

    // Fortschritt berechnen.
    // Calculate progress.
    unsigned long totalTime = timerDuration;
    unsigned long elapsedTime = totalTime - timerRemaining;
    float progress = 0;
    if(totalTime > 0) progress = (float)elapsedTime / totalTime;
    int filledWidth = progress * barWidth;

    tft.drawRect(barX - borderThickness, barY - borderThickness, barWidth + 2*borderThickness, barHeight + 2*borderThickness, ST77XX_WHITE);
    tft.fillRect(barX, barY, barWidth, barHeight, ST77XX_BLACK);
    tft.fillRect(barX, barY, filledWidth, barHeight, ST77XX_CYAN);
  }
}
