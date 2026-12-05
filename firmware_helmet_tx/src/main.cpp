#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <vl53l8cx_class.h>
#include "protocol.h"

uint8_t receiverMac[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

VL53L8CX sensor_vl53l8cx(&Wire, -1, -1);
HardwareSerial RadarSerial(1);
TacticalPacket txPacket;
uint32_t frameCounter = 0;

void initEspNow() {
    WiFi.mode(WIFI_STA);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(ESPNOW_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);
    WiFi.setTxPower(WIFI_POWER_19_5dBm);

    if (esp_now_init() != ESP_OK) {
        Serial.println("[ERR] ESP-NOW init failed");
        return;
    }

    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, receiverMac, 6);
    peerInfo.channel = ESPNOW_WIFI_CHANNEL;
    peerInfo.encrypt = false;
    esp_now_add_peer(&peerInfo);
}

void parseRadarStream() {
    static uint8_t buf[30];
    static uint8_t idx = 0;

    while (RadarSerial.available()) {
        uint8_t b = RadarSerial.read();
        if (idx == 0 && b != 0xAA) continue;
        if (idx == 1 && b != 0xFF) { idx = 0; continue; }
        if (idx == 2 && b != 0x03) { idx = 0; continue; }
        if (idx == 3 && b != 0x00) { idx = 0; continue; }

        buf[idx++] = b;
        if (idx == 30) {
            idx = 0;
            if (buf[28] == 0x55 && buf[29] == 0xCC) {
                txPacket.status_flags |= (1 << 1);
                for (int i = 0; i < 3; i++) {
                    int offset = 4 + (i * 8);
                    uint16_t raw_x = buf[offset] | (buf[offset + 1] << 8);
                    uint16_t raw_y = buf[offset + 2] | (buf[offset + 3] << 8);
                    uint16_t raw_s = buf[offset + 4] | (buf[offset + 5] << 8);

                    int16_t x = (raw_x & 0x8000) ? (raw_x & 0x7FFF) : -(int16_t)(raw_x & 0x7FFF);
                    int16_t y = (raw_y & 0x8000) ? (raw_y & 0x7FFF) : -(int16_t)(raw_y & 0x7FFF);
                    int16_t s = (raw_s & 0x8000) ? (raw_s & 0x7FFF) : -(int16_t)(raw_s & 0x7FFF);

                    if (y > 800 && y <= 6000) {
                        txPacket.targets[i] = {x, y, s, true};
                    } else {
                        txPacket.targets[i] = {0, 0, 0, false};
                    }
                }
            }
        }
    }
}

void readTofSensor() {
    uint8_t NewDataReady = 0;
    VL53L8CX_ResultsData Results;
    sensor_vl53l8cx.vl53l8cx_check_data_ready(&NewDataReady);

    if (NewDataReady) {
        sensor_vl53l8cx.vl53l8cx_get_ranging_data(&Results);
        txPacket.status_flags |= (1 << 0);

        for (int col = 0; col < 8; col++) {
            uint16_t d1 = Results.distance_mm[3 * 8 + col];
            uint16_t d2 = Results.distance_mm[4 * 8 + col];
            uint8_t st1 = Results.target_status[3 * 8 + col];
            uint8_t st2 = Results.target_status[4 * 8 + col];

            if ((st1 == 5 || st1 == 9) && (st2 == 5 || st2 == 9)) {
                txPacket.tof_dist_mm[col] = (d1 + d2) / 2;
            } else if (st1 == 5 || st1 == 9) {
                txPacket.tof_dist_mm[col] = d1;
            } else if (st2 == 5 || st2 == 9) {
                txPacket.tof_dist_mm[col] = d2;
            } else {
                txPacket.tof_dist_mm[col] = 4000;
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(400000);

    RadarSerial.begin(256000, SERIAL_8N1, PIN_RADAR_RX, PIN_RADAR_TX);

    sensor_vl53l8cx.begin();
    sensor_vl53l8cx.init_sensor();
    sensor_vl53l8cx.vl53l8cx_set_resolution(VL53L8CX_RESOLUTION_8X8);
    sensor_vl53l8cx.vl53l8cx_set_ranging_frequency_hz(15);
    sensor_vl53l8cx.vl53l8cx_start_ranging();

    initEspNow();
    Serial.println("[OK] Helmet TX Node Ready");
}

void loop() {
    static uint32_t lastTxMs = 0;
    parseRadarStream();
    readTofSensor();

    if (millis() - lastTxMs >= 80) {
        lastTxMs = millis();
        txPacket.packet_id = ++frameCounter;
        esp_now_send(receiverMac, (uint8_t *)&txPacket, sizeof(txPacket));
    }
}
