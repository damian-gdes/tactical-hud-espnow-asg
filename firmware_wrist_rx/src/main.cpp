#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "protocol.h"

volatile bool newPacketReceived = false;
TacticalPacket rxPacket;
uint32_t lastPacketMs = 0;

void onDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *incomingData, int len) {
    if (len == sizeof(TacticalPacket)) {
        memcpy(&rxPacket, incomingData, sizeof(TacticalPacket));
        newPacketReceived = true;
        lastPacketMs = millis();
    }
}

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(ESPNOW_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);

    if (esp_now_init() != ESP_OK) {
        Serial.println("[ERR] ESP-NOW RX init failed");
        return;
    }
    esp_now_register_recv_cb(onDataRecv);
    Serial.print("[OK] Wrist RX Ready. MAC: ");
    Serial.println(WiFi.macAddress());
}

void loop() {
    if (newPacketReceived) {
        newPacketReceived = false;
        Serial.printf("PKT #%lu | ToF[3-4]: %d/%d mm | Target0: (%d, %d) act=%d\n",
                      rxPacket.packet_id,
                      rxPacket.tof_dist_mm[3], rxPacket.tof_dist_mm[4],
                      rxPacket.targets[0].x_mm, rxPacket.targets[0].y_mm,
                      rxPacket.targets[0].active);
    }

    if (lastPacketMs > 0 && (millis() - lastPacketMs > 500)) {
        // Fail-safe: brak pakietu > 500 ms
    }
}
