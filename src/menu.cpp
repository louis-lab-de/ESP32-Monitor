#include <Fonts/FreeSans9pt7b.h>
#include "globals.h"

// ============================================================
//  Menu and function dispatch
//  Menü und Funktionsauswahl
// ============================================================

// Zeichnet das Startmenue und begrenzt die Auswahl auf 1 bis 3.
// Draws the start menu and limits the selection to 1-3.
void updateMenu() {
  switch (menu) {
    case 0:
      menu = 1;
      currentSelection = 0;
      break;

    case 1:
      currentSelection = 1;
      tft.fillScreen(ST77XX_WHITE);
      tft.setFont(&FreeSans9pt7b);
      tft.setTextSize(3);
      tft.setTextColor(ST77XX_BLACK);
      tft.setCursor(5, 45);
      tft.print("Monitor");
      tft.drawRect(0, 5, 240, 55, ST77XX_BLACK);
      tft.setCursor(5, 105);
      tft.print("Timer");
      tft.setCursor(5, 160);
      tft.print("Stopwatch");
      break;

    case 2:
      currentSelection = 2;
      tft.fillScreen(ST77XX_WHITE);
      tft.setFont(&FreeSans9pt7b);
      tft.setTextSize(3);
      tft.setTextColor(ST77XX_BLACK);
      tft.setCursor(5, 45);
      tft.print("Monitor");
      tft.drawRect(0, 60, 190, 55, ST77XX_BLACK);
      tft.setCursor(5, 105);
      tft.print("Timer");
      tft.setCursor(5, 160);
      tft.print("Stopwatch");
      break;

    case 3:
      currentSelection = 3;
      tft.fillScreen(ST77XX_WHITE);
      tft.setFont(&FreeSans9pt7b);
      tft.setTextSize(3);
      tft.setTextColor(ST77XX_BLACK);
      tft.setCursor(5, 45);
      tft.print("Monitor");
      tft.drawRect(0, 120, 300, 55, ST77XX_BLACK);
      tft.setCursor(5, 105);
      tft.print("Timer");
      tft.setCursor(5, 160);
      tft.print("Stopwatch");
      break;

    case 4:
      menu = 3;
      currentSelection = 4;
      break;
  }
}


// Ruft die Funktion zum gewaehlten Menüpunkt auf.
// Runs the function for the selected menu entry.
// 1 = Monitor, 2 = Timer, 3 = Stoppuhr / stopwatch
// 1 = Monitor, 2 = Timer, 3 = Stopwatch
void executeAction() {
  switch(menu){
    case 1:
      action1();
      break;

    case 2:
      action2();
      break;

    case 3:
      action3();
      break;
  }
}
