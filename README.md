
# ESP32 Monitor

![ESP32 Monitor](docs/images/device-main.png)

[Deutsch](#deutsch) | [English](#english)

---

## Deutsch

Ein ESP32-Gerät mit Display, das Uhrzeit, Wetter und Raumluft anzeigt und zusätzlich Timer und Stoppuhr bietet.

### Funktionen

- Uhrzeit aus dem Internet (timeapi.io)
- Außentemperatur, Wettersymbol und Regenrisiko (Open-Meteo)
- Raumtemperatur, Luftfeuchte, eCO2 und TVOC mit Luftgüte-Skala
- Timer und Stoppuhr
- Akkuanzeige

### Bilder

**Das fertige Gerät**

![ESP32 Monitor](docs/images/device-on-stand.jpg)

**Hauptanzeige**

![Hauptanzeige](docs/images/main-monitor.jpg)

**Menü**

![Menü](docs/images/menu.jpg)

**Timer**

![Timer](docs/images/timer.jpg)

**Stoppuhr**

![Stoppuhr](docs/images/stopwatch.jpg)

**Innenleben**

![Innenleben](docs/images/internal-components.jpg)

Weitere Bilder befinden sich im Ordner [`docs/images`](docs/images/).

### Hardware

- ESP32-WROOM Dev Module
- Kombi-Modul: ST7789-Display (240 × 320) mit Drehgeber und Zurück-Taster
- Kombi-Sensormodul: ENS160 (Luftqualität) und AHT21 (Temperatur, Feuchte)

### Stromversorgung

- 18650-Lithium-Ionen-Zelle
- Lademodul
- Schutzmodul für die Zelle
- Step-Up-Modul auf stabile 5 V
- Ein/Aus-Schalter mit MOSFET (der Laststrom fließt nicht durch den kleinen Schalter)
- Spannungsteiler 1:1 zur Akkumessung

### Verdrahtung

- Display CS / DC / RST: GPIO 5 / 16 / 27
- Display SCK (SCL) / MOSI (SDA): GPIO 18 / 23
- ENS160 und AHT21 SDA / SCL: GPIO 21 / 22
- Drehgeber A / B / Taster: GPIO 4 / 19 / 33
- Zurück-Taster (gegen GND): GPIO 26
- Akku (über Spannungsteiler): GPIO 34

**Achtung:** Den Akku nie direkt an GPIO 34 anschließen, sondern nur über den Spannungsteiler (zwei gleich große Widerstände).

### Installation

1. [Visual Studio Code](https://code.visualstudio.com/) und die Erweiterung **PlatformIO IDE** installieren.
2. Dieses Repository herunterladen und den Ordner in VS Code öffnen.
3. `include/secrets.example.h` kopieren und die Kopie `include/secrets.h` nennen.
4. In `secrets.h` WLAN-Name, Passwort, Breitengrad und Längengrad eintragen.
5. ESP32 per USB anschließen, kompilieren (✓) und hochladen (→).

Die Bibliotheken lädt PlatformIO automatisch (siehe `platformio.ini`).

### Bedienung

- Menü: Drehen zum Auswählen, Drücken zum Öffnen
- Monitor: Zurück-Taster führt ins Menü
- Timer: Drehen stellt die Zeit ein, Doppelklick wechselt Sekunden/Minuten, Klick startet oder pausiert, Zurück setzt zurück bzw. führt ins Menü
- Stoppuhr: Drücken startet oder pausiert, Zurück setzt zurück bzw. führt ins Menü

### Anpassungen

- Zeitzone: URLs in `src/monitor.cpp` (voreingestellt: Europe/Berlin)
- Temperatur-Korrektur: Offset `6.7` in `src/monitor.cpp`
- Display bleibt weiß: `DISPLAY_START_ATTEMPTS` oder `DISPLAY_START_PAUSE` in `src/main.cpp` erhöhen

### 3D-Modelle

Die Gehäuseteile und der Stand wurden selbst konstruiert. Die STL-Dateien können heruntergeladen und für den 3D-Druck verwendet werden.

| Datei | Beschreibung |
|---|---|
| [main-housing.stl](docs/models/main-housing.stl) | Hauptgehäuse für die Elektronik |
| [top-cover.stl](docs/models/top-cover.stl) | Obere Abdeckung |
| [side-cover.stl](docs/models/side-cover.stl) | Seitliche Abdeckung |
| [stand-base.stl](docs/models/stand-base.stl) | Standfuß |
| [button-extender.stl](docs/models/button-extender.stl) | Verlängerung für den Taster |

---

## English

An ESP32 device with a display that shows time, weather and indoor air quality, plus a timer and a stopwatch.

### Features

- Internet time (timeapi.io)
- Outdoor temperature, weather icon and rain risk (Open-Meteo)
- Indoor temperature, humidity, eCO2 and TVOC with an air quality scale
- Timer and stopwatch
- Battery indicator

### Images

**The finished device**

![ESP32 Monitor](docs/images/device-on-stand.jpg)

**Main display**

![Main display](docs/images/main-monitor.jpg)

**Menu**

![Menu](docs/images/menu.jpg)

**Timer**

![Timer](docs/images/timer.jpg)

**Stopwatch**

![Stopwatch](docs/images/stopwatch.jpg)

**Internal components**

![Internal components](docs/images/internal-components.jpg)

More pictures can be found in the [`docs/images`](docs/images/) folder.

### Hardware

- ESP32-WROOM Dev Module
- Combined module: ST7789 display (240 × 320) with rotary encoder and back button
- Combined sensor module: ENS160 (air quality) and AHT21 (temperature, humidity)

### Power supply

- 18650 lithium-ion cell
- Charging module
- Cell protection module
- Step-up module providing a stable 5 V
- On/off switch with MOSFET (load current does not flow through the small switch)
- 1:1 voltage divider for battery measurement

### Wiring

- Display CS / DC / RST: GPIO 5 / 16 / 27
- Display SCK (SCL) / MOSI (SDA): GPIO 18 / 23
- ENS160 and AHT21 SDA / SCL: GPIO 21 / 22
- Encoder A / B / button: GPIO 4 / 19 / 33
- Back button (to GND): GPIO 26
- Battery (via voltage divider): GPIO 34

**Warning:** Never connect the battery directly to GPIO 34, only through the voltage divider (two equal resistors).

### Installation

1. Install [Visual Studio Code](https://code.visualstudio.com/) and the **PlatformIO IDE** extension.
2. Download this repository and open the folder in VS Code.
3. Copy `include/secrets.example.h` and name the copy `include/secrets.h`.
4. Enter WiFi name, password, latitude and longitude in `secrets.h`.
5. Connect the ESP32 via USB, build (✓) and upload (→).

PlatformIO downloads the libraries automatically (see `platformio.ini`).

### Controls

- Menu: Turn: select. Press: open.
- Monitor: Back button: menu
- Timer: Turn: set time. Double click: seconds/minutes. Click: start/pause. Back: reset or menu.
- Stopwatch: Press: start/pause. Back: reset or menu.

### Customization

- **Time zone:** URLs in `src/monitor.cpp` (default: Europe/Berlin)
- **Temperature correction:** offset `6.7` in `src/monitor.cpp`
- **Display stays white:** raise `DISPLAY_START_ATTEMPTS` or `DISPLAY_START_PAUSE` in `src/main.cpp`

### 3D Models

The enclosure parts and stand were designed for this project. The STL files can be downloaded and used for 3D printing.

| File | Description |
|---|---|
| [main-housing.stl](docs/models/main-housing.stl) | Main electronics enclosure |
| [top-cover.stl](docs/models/top-cover.stl) | Top cover |
| [side-cover.stl](docs/models/side-cover.stl) | Side cover |
| [stand-base.stl](docs/models/stand-base.stl) | Stand base |
| [button-extender.stl](docs/models/button-extender.stl) | Button extender |
