# Tactical HUD 2D — Fuzja LiDAR ToF (VL53L8CX) + Radar 24 GHz (HLK-LD2450) przez ESP-NOW

Modułowy system rozpoznania bliskiego dystansu (CQB) dla ASG. Sensory zamontowane na szynie ARC hełmu FAST skanują otoczenie w 2D i przesyłają obraz bezprzewodowo (ESP-NOW, opóźnienie < 5 ms) na wyświetlacz noszony na przedramieniu.

## 1. Zarys działania i przeznaczenie
* **Moduł Hełmowy (Nadajnik TX):** Skanuje kąt 45° przed wzrokiem za pomocą matrycy laserowej ToF (rysuje kontur ścian, drzwi i osłon do 4 m) oraz kąt 120° za pomocą radaru mikrofalowego 24 GHz (wykrywa do 3 osób przez drewno, płyty OSB i plandeki do 5–6 m).
* **Moduł Nadgarstkowy (Odbiornik RX):** Odbiera gotowe współrzędne metryczne i nakłada obie warstwy na jeden ekran radarowy w skali 1:1. Czerwona kropka przeciwnika pojawia się dokładnie za zieloną linią przeszkody.

## 2. Lista Komponentów (BOM)

### A. Moduł Hełmowy (`firmware_helmet_tx`)
| Komponent | Model / Specyfikacja | Rola w systemie |
| :--- | :--- | :--- |
| **Mikrokontroler TX** | **ESP32-S3 SuperMini** lub **ESP32-C6 SuperMini** | Zbiór danych z I2C/UART i wysyłka po ESP-NOW |
| **Czujnik ToF LiDAR** | **Pololu VL53L8CX** (nr kat. Pololu 3419) | Matryca 8×8 stref, zasięg 4 m, brak ruchomych części, odporność na słońce |
| **Radar 24 GHz 2D** | **Hi-Link HLK-LD2450 KIT** (z przewodem 1.5 mm) | Śledzenie do 3 osób w 2D (X/Y w mm), UART 256000 bps |
| **Zasilanie hełmu** | Płaski powerbank 5V (w ładownicy przeciwwagi) + kabel USB-C | Zasilanie 5V dla radaru i płytki ESP32 (czas pracy 6–8 h) |
| **Ochrona balistyczna** | Poliwęglan lity (Lexan) 2 mm + obudowa 3D (PETG/ABS) | Szybka przed VL53L8CX; ścianka 2 mm PETG przed radarem |

### B. Konsola Nadgarstkowa (`firmware_wrist_rx`)
| Komponent | Model / Specyfikacja | Rola w systemie |
| :--- | :--- | :--- |
| **Mikrokontroler + Ekran** | **ESP32-S3** lub **ESP32-C6** z ekranem **LCD IPS / AMOLED** (np. Waveshare 1.28" / 1.75") | Odbiornik ESP-NOW i renderowanie mapy taktycznej |
| **Zasilanie ekranu** | Ogniwo **Li-Po 3.7V 600–1000 mAh** (złącze JST MX 1.25 mm) | Zasilanie konsoli na przedramieniu (uwaga na polaryzację wtyczki!) |

## 3. Mapowanie Pinów (Pinout — Moduł Hełmowy TX)

| Czujnik | Pin Czujnika | ESP32-S3 SuperMini | ESP32-C6 SuperMini | Uwagi |
| :--- | :--- | :--- | :--- | :--- |
| **VL53L8CX** | `VIN` | `3V3` | `3V3` | Wbudowany stabilizator na płytce Pololu |
| **VL53L8CX** | `GND` | `GND` | `GND` | Wspólna masa |
| **VL53L8CX** | `SDA` | `GPIO 8` | `GPIO 6` | Magistrala I2C (400 kHz) |
| **VL53L8CX** | `SCL` | `GPIO 9` | `GPIO 7` | Magistrala I2C (400 kHz) |
| **HLK-LD2450** | `5V` | `5V` (VBUS) | `5V` (VBUS) | **Wymagane pełne 5V** dla maksymalnego zasięgu |
| **HLK-LD2450** | `GND` | `GND` | `GND` | Wspólna masa |
| **HLK-LD2450** | `TX` | `GPIO 17` (RX) | `GPIO 17` (RX) | Wyjście danych radaru -> RX w ESP32 |
| **HLK-LD2450** | `RX` | `GPIO 16` (TX) | `GPIO 16` (TX) | Komendy konfiguracyjne -> TX w ESP32 |

## 4. Dokumentacja techniczna i biblioteki
* **Protokół ESP-NOW (Espressif IDF / Arduino):** https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/network/esp_now.html
* **Czujnik STMicroelectronics VL53L8CX:** https://www.st.com/en/imaging-and-photonics-solutions/vl53l8cx.html
* **Moduł Pololu 3419 (VL53L8CX Carrier):** https://www.pololu.com/product/3419
* **Biblioteka ToF (C++/Arduino):** https://github.com/stm32duino/VL53L8CX
* **Biblioteka graficzna (RX):** https://github.com/lovyan03/LovyanGFX
