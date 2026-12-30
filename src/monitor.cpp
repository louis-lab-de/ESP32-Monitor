#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "secrets.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/TomThumb.h>
#include "globals.h"

// ============================================================
//  Monitor view
//  Monitor-Ansicht
// ============================================================

// Aktualisiert Zeit, Wetter und Raumluft; Zurück-Taste führt ins Menü.
// Updates time, weather and indoor air; back button returns to the menu.
void action1() {
  currentMode = MONITOR;

  if (digitalRead(BACK_BUTTON) == LOW && millis() - lastBackPressTime >= backButtonLockTime) {
    mode = START_MENU;
    updateMenu();
    lastBackPressTime = millis();
    return;   // Sofort beenden / exit immediately
  }
  holeZeitVonAPI();
  holeWetterVonAPI();
  zeigeZeit();
  zeigeluft();
  zeigeWetter();
  zeichneWetterIcons();
  zeichneLuftSkala();
}


// ============================================================
//  Clock
//  Uhrzeit
// ============================================================
// Uhrzeit alle 10 min per API abrufen (bei Fehler nach 30 s erneut).
// Fetch time from the API every 10 min (retry after 30 s on failure).
// Für eine andere Zeitzone "timeZone=Europe/Berlin" in der URL aendern.
// For another time zone, change "timeZone=Europe/Berlin" in the URL.
void holeZeitVonAPI() {
  if (millis() - lastApiRequestTime >= 600000 || lastApiRequestTime == 0) {
    lastApiRequestTime = millis();


    if (WiFi.status() != WL_CONNECTED) {
      // Retry in 30 s / Neuer Versuch in 30 s
      lastApiRequestTime = millis() - 570000;
      return;
    }

    bool timeWasSet = false;

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.begin(client, "https://timeapi.io/api/v1/time/current/zone?timeZone=Europe/Berlin");
    http.addHeader("User-Agent", "ESP32-Clock");
    http.setTimeout(10000);

    int statusCode = http.GET();
    Serial.printf("API-Status: %d\n", statusCode);

    if (statusCode == 200) {
      String response = http.getString();

      JsonDocument doc;
      DeserializationError jsonError = deserializeJson(doc, response);

      if (!jsonError && !doc["time"].isNull()) {
        String timeText = doc["time"].as<String>();

        clockHour = timeText.substring(0, 2).toInt();
        clockMinute = timeText.substring(3, 5).toInt();
        clockSecond = timeText.substring(6, 8).toInt();

        lastClockTickMillis = millis();
        timeWasSet = true;
      }
    }

    http.end();

    // Retry in 30 s if it failed / Bei Fehler neuer Versuch in 30 s
    if (!timeWasSet) {
      lastApiRequestTime = millis() - 570000;
    }
  }
}


// Uhr zwischen den Abrufen intern weiterzählen.
// Keep the clock running internally between API calls.
void berechneInterneUhrzeit() {
  if (millis() - lastClockTickMillis >= 1000) {
    lastClockTickMillis += 1000;

    clockSecond++;

    if (clockSecond >= 60) {
      clockSecond = 0;
      clockMinute++;

      if (clockMinute >= 60) {
        clockMinute = 0;
        clockHour++;

        if (clockHour >= 24) {
          clockHour = 0;
        }
      }
    }
  }
}


// Uhrzeit sowie die festen Beschriftungen und Linien des Monitors zeichnen.
// Draw the time plus the static labels and lines of the monitor screen.
void zeigeZeit() {
  if (clockSecond != clockLastShownSecond) {
    clockLastShownSecond = clockSecond;

    tft.fillRect(30, 0, 280, 65, ST77XX_WHITE);

    tft.setFont(&FreeSans9pt7b);
    tft.setTextColor(ST77XX_BLACK);
    tft.setTextSize(1);
    tft.setCursor(8, 80);
    tft.print("Air Quality:");

    tft.setTextSize(1);

    tft.setCursor(8, 108);
    tft.print("temp:");

    tft.setCursor(90, 108);
    tft.print("Hum:");

    tft.setCursor(8, 162);
    tft.print("co2:");

    tft.setCursor(90, 162);
    tft.print("tvoc:");

    tft.drawLine(0, 90, 320, 90, ST77XX_BLACK);
    tft.drawLine(80, 90, 80, 200, ST77XX_BLACK);
    tft.drawLine(167, 90, 167, 200, ST77XX_BLACK);
    tft.drawLine(0, 145, 320, 145, ST77XX_BLACK);
    tft.drawLine(0, 200, 320, 200, ST77XX_BLACK);
    tft.drawLine(243, 90, 243, 145, ST77XX_BLACK);


    tft.setFont(&FreeMono9pt7b);
    tft.setTextSize(3);
    tft.setTextColor(0xF800);
    tft.setCursor(30, 50);

    if (clockHour < 10) {
      tft.print("0");
    }
    tft.print(clockHour);
    tft.print(":");

    if (clockMinute < 10) {
      tft.print("0");
    }
    tft.print(clockMinute);
    tft.print(":");

    if (clockSecond < 10) {
      tft.print("0");
    }
    tft.print(clockSecond);
  }
}


// ============================================================
//  Weather
//  Wetter
// ============================================================
// Wetter alle 10 min von Open-Meteo abrufen und Regenrisiko berechnen.
// Fetch weather from Open-Meteo every 10 min and compute the rain risk.
//
// STANDORT: LATITUDE und LONGITUDE in secrets.h eintragen (Dezimalgrad).
// LOCATION: set LATITUDE and LONGITUDE in secrets.h (decimal degrees).
// Bei anderer Zeitzone auch "timezone=" in der URL anpassen.
// For another time zone, also adjust "timezone=" in the URL.
void holeWetterVonAPI() {
  if (millis() - lastWeatherRequestTime >= 600000 || lastWeatherRequestTime == 0) {
    lastWeatherRequestTime = millis();

    if (WiFi.status() != WL_CONNECTED) {
      // Retry in 30 seconds / Neuer Versuch in 30 Sekunden
      lastWeatherRequestTime = millis() - 570000;
      return;
    }

    bool weatherWasSet = false;

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;

    http.begin(client, "https://api.open-meteo.com/v1/forecast?latitude=" LATITUDE "&longitude=" LONGITUDE "&current=temperature_2m,weather_code&daily=precipitation_probability_max&hourly=precipitation_probability,precipitation&forecast_hours=24&timezone=Europe%2FBerlin&forecast_days=1");

    http.addHeader("User-Agent", "ESP32-Weather");
    http.setTimeout(10000);

    int statusCode = http.GET();

    Serial.printf("Wetter API-Status: %d\n", statusCode);

    if (statusCode == 200) {
      String response = http.getString();

      JsonDocument doc;

      DeserializationError jsonError = deserializeJson(doc, response);

      if (!jsonError &&
          !doc["current"]["temperature_2m"].isNull() &&
          !doc["daily"]["precipitation_probability_max"][0].isNull()) {
        weatherTemperature = doc["current"]["temperature_2m"].as<float>();

        // -- Rain Risk Index / Regenrisiko-Index --
        JsonArray probabilities = doc["hourly"]["precipitation_probability"];
        JsonArray precipitation = doc["hourly"]["precipitation"];

        const size_t total = probabilities.size();
        const float MM_FULL_INTENSITY = 2.0;   // mm/h = full intensity / mm/h = volle Intensität
        const float WEIGHT_FIRST = 1.0;        // weight of next hour / Gewicht der nächsten Stunde
        const float WEIGHT_LAST = 0.7;         // weight of last hour / Gewicht der letzten Stunde

        float weightedRisk = 0.0;
        float weightSum = 0.0;
        int validHours = 0;

        for (size_t i = 0; i < total; i++) {
          // Skip invalid hour / Ungültige Stunde überspringen
          if (probabilities[i].isNull()) continue;

          float p = probabilities[i].as<float>();
          p = fminf(fmaxf(p, 0.0), 100.0) / 100.0;

          // Missing amount = neutral intensity / Fehlende Menge = neutrale Intensität
          float intensity = 0.5;
          if (i < precipitation.size() && !precipitation[i].isNull()) {
            float mm = fmaxf(precipitation[i].as<float>(), 0.0);
            intensity = fminf(mm / MM_FULL_INTENSITY, 1.0);
          }

          float hourRisk = p * sqrtf(p) * (0.7 + 0.3 * intensity);   // p^1.5

          float position = (total > 1) ? (float)i / (float)(total - 1) : 0.0;
          float weight = WEIGHT_FIRST - (WEIGHT_FIRST - WEIGHT_LAST) * position;

          weightedRisk += weight * hourRisk;
          weightSum += weight;
          validHours++;
        }

        // Only update if enough valid data / Nur aktualisieren, wenn genug gültige Daten
        if (total > 0 && validHours > 0 && validHours >= (int)(total / 2) && weightSum > 0.0) {
          // Normalize so average weight is 1 / Normieren, damit Durchschnitt der Gewichte 1 ist
          float effectiveHours = weightedRisk * (float)validHours / weightSum;
          float scale = (float)validHours / 4.0;   // 6 for 24 hours / 6 bei 24 Stunden

          float index = 1.0 - expf(-effectiveHours / scale);
          int result = (int)roundf(index * 100.0);
          rainProbability = constrain(result, 0, 100);
        }

        weatherCode = doc["current"]["weather_code"].as<int>();

        weatherWasSet = true;
        weatherDataAvailable = true;
      }
    }

    http.end();

    // Retry in 30 seconds if the request failed / Bei Fehler neuer Versuch in 30 Sekunden
    if (!weatherWasSet) {
      lastWeatherRequestTime = millis() - 570000;
    }
  }
}


// Außentemperatur und Regenrisiko anzeigen.
// Show outdoor temperature and rain risk.
void zeigeWetter(){
  if (millis() - lastWeatherUpdateTime >= 600000 || forceRedrawweather == true) {
    lastWeatherUpdateTime = millis();
    forceRedrawweather = false;

    tft.fillRect(175, 115, 60, 25, ST77XX_WHITE);
    tft.fillRect(250, 115, 60, 25, ST77XX_WHITE);

    tft.setFont(&FreeSans9pt7b);
    tft.setTextSize(1);
    tft.setTextColor(ST77XX_BLACK);

    tft.setCursor(175, 80);
    tft.print("Weather:");

    tft.setCursor(180, 108);
    tft.print("temp:");

    tft.setCursor(255, 108);
    tft.print("rain:");

    tft.setCursor(180, 130);
    tft.print(weatherTemperature);

    if(weatherTemperature < 10){
      tft.drawCircle(225, 117, 2, ST77XX_BLACK);
    }else{
      tft.drawCircle(228, 117, 2, ST77XX_BLACK);
    }

    tft.setCursor(255, 130);
    tft.print(rainProbability);
    tft.print("%");

  }
}


// Wettersymbol passend zum WMO-Wettercode zeichnen.
// Draw the weather icon for the WMO weather code.
void zeichneWetterIcons() {
  if (millis() - lasticonUpdateTime >= 600000 || forceRedrawicon == true) {
    lasticonUpdateTime = millis();
    forceRedrawicon = false;

    tft.fillRect(225, 158, 65, 40,  ST77XX_WHITE);

    int x = 250;
    int y = 175;

    // Zeichnet eine weiche Wolkenkontur (Bezier-Kurve).
    // Draws a soft cloud outline segment (Bezier curve).
    auto kurve = [&](float x0, float y0,
                     float x1, float y1,
                     float x2, float y2,
                     float x3, float y3) {
      float altX = x0;
      float altY = y0;

      for (int i = 1; i <= 12; i++) {
        float t = i / 12.0;
        float mt = 1.0 - t;

        float neuX =
          mt * mt * mt * x0 +
          3 * mt * mt * t * x1 +
          3 * mt * t * t * x2 +
          t * t * t * x3;

        float neuY =
          mt * mt * mt * y0 +
          3 * mt * mt * t * y1 +
          3 * mt * t * t * y2 +
          t * t * t * y3;

        tft.drawLine(altX, altY, neuX, neuY, ST77XX_BLACK);

        altX = neuX;
        altY = neuY;
      }
    };

    // Zeichnet eine komplette Wolke ohne Kreise.
    // Draws a complete cloud without circles.
    auto wolke = [&](int cx, int cy) {
      kurve(cx - 18, cy + 7, cx - 23, cy + 4,
            cx - 22, cy - 1, cx - 15, cy - 3);

      kurve(cx - 15, cy - 3, cx - 14, cy - 10,
            cx - 7, cy - 13, cx - 2, cy - 10);

      kurve(cx - 2, cy - 10, cx + 4, cy - 15,
            cx + 13, cy - 11, cx + 14, cy - 4);

      kurve(cx + 14, cy - 4, cx + 22, cy - 3,
            cx + 23, cy + 4, cx + 18, cy + 7);

      tft.drawLine(cx + 18, cy + 7,
                   cx - 18, cy + 7, ST77XX_BLACK);
    };


    // Sonne
    // Sun
    if (weatherCode == 0) {
      tft.drawCircle(x, y, 10, ST77XX_BLACK);

      tft.drawLine(x, y - 17, x, y - 13, ST77XX_BLACK);
      tft.drawLine(x, y + 13, x, y + 17, ST77XX_BLACK);
      tft.drawLine(x - 17, y, x - 13, y, ST77XX_BLACK);
      tft.drawLine(x + 13, y, x + 17, y, ST77XX_BLACK);

      tft.drawLine(x - 12, y - 12, x - 9, y - 9, ST77XX_BLACK);
      tft.drawLine(x + 12, y - 12, x + 9, y - 9, ST77XX_BLACK);
      tft.drawLine(x - 12, y + 12, x - 9, y + 9, ST77XX_BLACK);
      tft.drawLine(x + 12, y + 12, x + 9, y + 9, ST77XX_BLACK);
    }


    // Teilweise bewölkt
    // Partly cloudy
    else if (weatherCode == 1 || weatherCode == 2) {
      tft.drawCircle(x - 10, y - 9, 7, ST77XX_BLACK);

      tft.drawLine(x - 10, y - 20, x - 10, y - 17, ST77XX_BLACK);
      tft.drawLine(x - 20, y - 9, x - 17, y - 9, ST77XX_BLACK);
      tft.drawLine(x - 3, y - 16, x - 1, y - 14, ST77XX_BLACK);

      wolke(x + 4, y + 5);
    }


    // Bewölkt
    // Cloudy
    else if (weatherCode == 3) {
      wolke(x, y);
    }


    // Nebel
    // Fog
    else if (weatherCode == 45 || weatherCode == 48) {
      tft.drawLine(x - 18, y - 8, x + 18, y - 8, ST77XX_BLACK);
      tft.drawLine(x - 13, y, x + 13, y, ST77XX_BLACK);
      tft.drawLine(x - 18, y + 8, x + 18, y + 8, ST77XX_BLACK);
    }


    // Regen / Nieselregen
    // Rain / drizzle
    else if ((weatherCode >= 51 && weatherCode <= 67) ||
             (weatherCode >= 80 && weatherCode <= 82)) {
      wolke(x, y - 5);

      tft.drawLine(x - 10, y + 5, x - 14, y + 13, ST77XX_BLACK);
      tft.drawLine(x, y + 5, x - 4, y + 13, ST77XX_BLACK);
      tft.drawLine(x + 10, y + 5, x + 6, y + 13, ST77XX_BLACK);
    }


    // Schnee
    // Snow
    else if ((weatherCode >= 71 && weatherCode <= 77) ||
             weatherCode == 85 || weatherCode == 86) {
      wolke(x, y - 6);

      tft.drawLine(x - 10, y + 5, x - 10, y + 14, ST77XX_BLACK);
      tft.drawLine(x - 14, y + 9, x - 6, y + 9, ST77XX_BLACK);

      tft.drawLine(x + 5, y + 5, x + 5, y + 14, ST77XX_BLACK);
      tft.drawLine(x + 1, y + 9, x + 9, y + 9, ST77XX_BLACK);
    }


    // Gewitter
    // Thunderstorm
    else if (weatherCode >= 95 && weatherCode <= 99) {
      wolke(x, y - 6);

      tft.drawLine(x + 2, y + 4, x - 5, y + 13, ST77XX_BLACK);
      tft.drawLine(x - 5, y + 13, x + 2, y + 13, ST77XX_BLACK);
      tft.drawLine(x + 2, y + 13, x - 3, y + 21, ST77XX_BLACK);
    }


    // Unbekanntes Wetter
    // Unknown weather
    else {
      wolke(x, y);
    }
  }
}


// ============================================================
//  Indoor air quality
//  Raumluft
// ============================================================
// Sensoren alle 5 s auslesen und Werte anzeigen.
// Read the sensors every 5 s and show the values.
void zeigeluft() {
  if (millis() - lastAirUpdateTime >= 5000 || forceRedrawAir == true) {
    lastAirUpdateTime = millis();
    forceRedrawAir = false;

    sensors_event_t humidity, temperature;
    aht.getEvent(&humidity, &temperature);

    airTemperature = temperature.temperature;
    airHumidity = humidity.relative_humidity;
    // ANPASSEN: Korrektur der Eigenerwärmung in °C. Mit einem Referenz-
    // ADJUST: self-heating correction in °C. Compare with a reference
    // thermometer vergleichen und den Wert passend zum Gehäuse wählen.
    // thermometer and choose the value that fits your enclosure.
    airTemperatureDisplay = airTemperature - 6.7;   // Offset

    if (ens160.available()) {
      if (ens160.measure(false)) {
        airCo2 = ens160.geteCO2();
        airTvoc = ens160.getTVOC();
      }
    }

    tft.fillRect(5, 115, 60, 25, ST77XX_WHITE);
    tft.fillRect(85, 115, 75, 25, ST77XX_WHITE);
    tft.fillRect(5, 170, 70, 25, ST77XX_WHITE);
    tft.fillRect(85, 170, 70, 25, ST77XX_WHITE);

    tft.setFont(&FreeSans9pt7b);
    tft.setTextSize(1);
    tft.setTextColor(ST77XX_BLACK);

    tft.setCursor(8, 130);
    tft.print(airTemperatureDisplay);
    tft.drawCircle(57, 117, 2, ST77XX_BLACK);

    tft.setCursor(90, 130);
    tft.print(airHumidity);
    tft.print("%");

    tft.setCursor(8, 184);
    tft.print(airCo2);
    tft.setFont(&TomThumb);
    tft.setTextSize(2);

    if(airCo2 < 1000){
      tft.setCursor(42, 184);
      tft.print("ppm");
    }else{
      tft.setCursor(52, 184);
      tft.print("ppm");
    }

    tft.setFont(&FreeSans9pt7b);
    tft.setTextSize(1);
    tft.setCursor(90, 184);
    tft.print(airTvoc);

    tft.setFont(&TomThumb);
    tft.setTextSize(2);

    if(airTvoc < 100){
      tft.setCursor(114, 184);
      tft.print("ppb");
    }else if(airTvoc > 1000){
      tft.setCursor(133, 184);
      tft.print("ppb");
    }else{
      tft.setCursor(124, 184);
      tft.print("ppb");
    }
  }
}


// Bewertet CO2 und TVOC und zeigt die Luftgüte als Pfeil auf einer Skala.
// Rates CO2 and TVOC and shows air quality as an arrow on a scale.
// Grenzwerte in den map()-Aufrufen: CO2 400-1500 ppm, TVOC 0-1000 ppb.
// Limits in the map() calls: CO2 400-1500 ppm, TVOC 0-1000 ppb.
void zeichneLuftSkala() {
  if (millis() - lastScaleUpdateTime >= 5000 || forceRedrawScale == true) {
    lastScaleUpdateTime = millis();
    forceRedrawScale = false;

    // Step 1: grade each value from 0 (good) to 100 (bad) / Jeden Wert von 0 (gut) bis 100 (schlecht) bewerten
    int co2Score = map(airCo2, 400, 1500, 0, 100);
    int tvocScore = map(airTvoc, 0, 1000, 0, 100);

    co2Score = constrain(co2Score, 0, 100);
    tvocScore = constrain(tvocScore, 0, 100);

    // Step 2: the worse grade counts / Die schlechtere Note zählt
    int score = max(co2Score, tvocScore);

    // Bar / Balken
    tft.fillRect(5, 210, 75, 10, 0xF81F);
    tft.fillRect(80, 210, 75, 10, 0x001F);
    tft.fillRect(155, 210, 75, 10, 0x03FF);
    tft.fillRect(230, 210, 75, 10, 0x07FF);

    // Clear the old arrow / Alten Pfeil löschen
    tft.fillRect(0, 221, 320, 17, ST77XX_WHITE);

    // Draw the new arrow / Neuen Pfeil zeichnen
    int arrowX = map(score, 0, 100, 5, 304);
    tft.fillTriangle(arrowX, 223, arrowX - 5, 233, arrowX + 5, 233, ST77XX_BLACK);
  }
}
