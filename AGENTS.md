# AGENTS.md — Wytyczne architektoniczne i plan implementacji dla Agentów AI

## 1. Cel projektu i kontekst domenowy
Projekt to taktyczny system fuzji sensorów 2D (ToF LiDAR + Radar mmWave 24 GHz) przeznaczony do rozgrywek ASG (CQB/teren).
System składa się z dwóch niezależnych węzłów ESP32 komunikujących się bezpośrednio bez routera za pomocą protokołu **ESP-NOW**:
1. **Węzeł Hełmowy (`firmware_helmet_tx`)**: Zamontowany na bocznej szynie ARC hełmu FAST. Pobiera dane o przeszkodach (ściany, drzewa, osłony) z matrycy ToF **Pololu VL53L8CX** oraz współrzędne X/Y do 3 osób (również za przeszkodami) z radaru **Hi-Link HLK-LD2450**.
2. **Węzeł Nadgarstkowy (`firmware_wrist_rx`)**: Lekka konsola na przedramię z wyświetlaczem LCD/OLED. Odbiera ramki ESP-NOW i renderuje radar taktyczny 2D w czasie rzeczywistym (nakładając pozycje graczy na obrys ścian w tej samej skali metrycznej).

## 2. Kluczowe ograniczenia sprzętowe i programowe (Strict Rules)
- **Wspólny protokół**: Każda modyfikacja struktury danych przesyłanych radiowo MUSI odbywać się wyłącznie w pliku `shared/protocol.h`. Rozmiar struktury nie może przekroczyć 250 bajtów (limit ESP-NOW v1).
- **Wspierane układy MCU**: Wyłącznie **ESP32-S3** oraz **ESP32-C6** (framework `arduino`, platforma `espressif32`). Nie używać bibliotek specyficznych dla starszego ESP32 (np. przestarzałych rejestrów `esp_now` z IDF 4.x).
- **Magistrala I2C (VL53L8CX)**: Czujnik pracuje z zegarem do 1 MHz (domyślnie 400 kHz). Z matrycy 8x8 (64 strefy) wyciągamy uśredniony przekrój poziomy ze środkowych wierszy (`row 3` i `row 4`), aby wyeliminować odbicia od podłoża i sufitu.
- **Magistrala UART (HLK-LD2450)**: Domyślna prędkość transmisji to **256000 bps** (8N1). Parser musi działać nieblokująco (maszyna stanów szukająca nagłówka `0xAA 0xFF 0x03 0x00` i stopki `0x55 0xCC`).
- **Nieblokująca pętla główna**: Zabronione jest używanie funkcji `delay()` w `loop()`. Węzeł TX wysyła pakiety z częstotliwością ~10–15 Hz. Węzeł RX używa podwójnego buforowania (Sprite w PSRAM/SRAM), aby uniknąć migotania ekranu.
- **Kanał radiowy**: Oba moduły muszą mieć wymuszony ten sam kanał Wi-Fi (domyślnie kanał `1` lub `11`) oraz ustawioną maksymalną moc TX (`WIFI_POWER_19_5dBm`).

## 3. Plan implementacji (Kroki dla Agenta)
- [ ] **Etap 1 (Szkielet i komunikacja)**: Konfiguracja `platformio.ini` dla obu środowisk (S3 i C6), inicjalizacja ESP-NOW (tryb `WIFI_STA`), weryfikacja przesyłania testowej ramki `TacticalPacket` z `shared/protocol.h`.
- [ ] **Etap 2 (Driver VL53L8CX - TX)**: Integracja biblioteki `STM32duino VL53L8CX`, konfiguracja rozdzielczości 8x8, częstotliwości 15 Hz, ekstrakcja 8 stref poziomych (`tof_dist_mm[8]`) oraz implementacja procedury kalibracji przesłony (Crosstalk) dla szybki z poliwęglanu 2 mm.
- [ ] **Etap 3 (Parser HLK-LD2450 - TX)**: Implementacja nieblokującego dekodera ramek binarnych UART (256000 baud), filtrowanie strefy martwej `< 800 mm` (ochrona przed zakłóceniami od własnego oporządzenia/plandeki tuż przed hełmem) i zapis do `targets[3]`.
- [ ] **Etap 4 (Silnik renderowania HUD - RX)**: Konfiguracja sterownika ekranu (`LovyanGFX`), przeliczanie milimetrów na piksele (`SCALE_MM_TO_PX`), rysowanie siatki dystansu (1m, 2m, 3m, 4m), rysowanie zielonej łamanej ściany z `tof_dist_mm[8]` oraz czerwonych znaczników celów `targets[3]`.
- [ ] **Etap 5 (Telemetria i Fail-safe)**: Dodanie wskaźnika utraty łączności (jeśli brak pakietu > 500 ms, ekran wyświetla ostrzeżenie `NO LINK`) oraz monitorowania napięcia baterii Li-Po przez dzielnik ADC.
