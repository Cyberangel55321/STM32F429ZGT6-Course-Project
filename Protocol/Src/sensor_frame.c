#include "sensor_frame.h"

static void SensorFrame_WriteUint16(uint8_t *buffer, uint16_t value)
{
  buffer[0] = (uint8_t)(value & 0xFFU);
  buffer[1] = (uint8_t)((value >> 8) & 0xFFU);
}

static void SensorFrame_WriteUint32(uint8_t *buffer, uint32_t value)
{
  buffer[0] = (uint8_t)(value & 0xFFU);
  buffer[1] = (uint8_t)((value >> 8) & 0xFFU);
  buffer[2] = (uint8_t)((value >> 16) & 0xFFU);
  buffer[3] = (uint8_t)((value >> 24) & 0xFFU);
}

uint16_t SensorFrame_Crc16(const uint8_t *data, uint16_t length)
{
  uint16_t crc = 0xFFFFU;
  uint16_t index;

  if (data == 0)
  {
    return crc;
  }

  for (index = 0U; index < length; index++)
  {
    uint8_t bit;

    crc ^= (uint16_t)((uint16_t)data[index] << 8);
    for (bit = 0U; bit < 8U; bit++)
    {
      if ((crc & 0x8000U) != 0U)
      {
        crc = (uint16_t)((uint16_t)(crc << 1) ^ 0x1021U);
      }
      else
      {
        crc = (uint16_t)(crc << 1);
      }
    }
  }

  return crc;
}

uint16_t SensorFrame_Encode(
    uint8_t *buffer,
    uint16_t capacity,
    uint32_t sequence,
    uint32_t sampleTick,
    const SensorFrameData *data)
{
  uint16_t crc;

  if ((buffer == 0) || (data == 0) || (capacity < SENSOR_FRAME_LENGTH))
  {
    return 0U;
  }

  buffer[0] = SENSOR_FRAME_SYNC_0;
  buffer[1] = SENSOR_FRAME_SYNC_1;
  buffer[2] = SENSOR_FRAME_VERSION;
  buffer[3] = SENSOR_FRAME_TYPE_IMU;
  buffer[4] = SENSOR_FRAME_PAYLOAD_LENGTH;
  buffer[5] = 0U;

  SensorFrame_WriteUint32(&buffer[6], sequence);
  SensorFrame_WriteUint32(&buffer[10], sampleTick);
  SensorFrame_WriteUint16(&buffer[14], (uint16_t)data->accelX);
  SensorFrame_WriteUint16(&buffer[16], (uint16_t)data->accelY);
  SensorFrame_WriteUint16(&buffer[18], (uint16_t)data->accelZ);
  SensorFrame_WriteUint16(&buffer[20], (uint16_t)data->temperature);
  SensorFrame_WriteUint16(&buffer[22], (uint16_t)data->gyroX);
  SensorFrame_WriteUint16(&buffer[24], (uint16_t)data->gyroY);
  SensorFrame_WriteUint16(&buffer[26], (uint16_t)data->gyroZ);

  crc = SensorFrame_Crc16(&buffer[2], (uint16_t)(SENSOR_FRAME_CRC_OFFSET - 2U));
  SensorFrame_WriteUint16(&buffer[SENSOR_FRAME_CRC_OFFSET], crc);

  return SENSOR_FRAME_LENGTH;
}
