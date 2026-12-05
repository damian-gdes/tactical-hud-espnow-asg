#pragma once
#include <stdint.h>
#include <stdbool.h>

#define ESPNOW_WIFI_CHANNEL 1

constexpr float TOF_ZONE_ANGLES_DEG[8] = {
    -19.68f, -14.06f, -8.43f, -2.81f,
      2.81f,   8.43f, 14.06f, 19.68f
};

struct RadarTarget {
    int16_t x_mm;
    int16_t y_mm;
    int16_t speed_cms;
    bool active;
};

struct __attribute__((packed)) TacticalPacket {
    uint32_t packet_id;
    uint16_t tof_dist_mm[8];
    RadarTarget targets[3];
    uint8_t status_flags;
};
