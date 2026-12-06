#ifndef SENSOR_FRAME_H
#define SENSOR_FRAME_H

#include <stdint.h>

#define SENSOR_FRAME_SYNC_0 0xA5U
#define SENSOR_FRAME_SYNC_1 0x5AU
#define SENSOR_FRAME_VERSION 0x01U
#define SENSOR_FRAME_TYPE_IMU 0x01U
#define SENSOR_FRAME_PAYLOAD_LENGTH 23U
#define SENSOR_FRAME_LENGTH 30U
#define SENSOR_FRAME_CRC_OFFSET 28U

typedef struct
{
  int16_t accelX;
  int16_t accelY;
  int16_t accelZ;
  int16_t temperature;
  int16_t gyroX;
  int16_t gyroY;
  int16_t gyroZ;
} SensorFrameData;

uint16_t SensorFrame_Encode(
    uint8_t *buffer,
    uint16_t capacity,
    uint32_t sequence,
    uint32_t sampleTick,
    const SensorFrameData *data);

uint16_t SensorFrame_Crc16(const uint8_t *data, uint16_t length);

#endif
