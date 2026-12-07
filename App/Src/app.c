#include "app.h"

#include "board_gesture.h"
#include "command_parser.h"
#include "mpu6050.h"
#include "sensor_frame.h"
#include "serial_port.h"

#include <stdio.h>

static CommandParser commandParser;
static uint8_t applicationStreaming;
static uint8_t applicationBinary;
static uint8_t applicationBoardInference;
static uint8_t mpuReady;
static uint32_t lastSampleTick;
static uint32_t streamSequence;
static uint32_t frameSequence;
static uint32_t boardResultSequence;
static BoardGesture boardGesture;

static uint8_t App_EnsureMpuReady(void)
{
  if ((mpuReady == 0U) && (MPU6050_Init() == HAL_OK))
  {
    mpuReady = 1U;
  }

  return mpuReady;
}

static uint8_t App_InitializeMpuForStream(void)
{
  mpuReady = 0U;
  return App_EnsureMpuReady();
}

static void App_SendRawData(const MPU6050_RawData *rawData)
{
  char response[96];
  int length = snprintf(
      response,
      sizeof(response),
      "IMU,RAW,%d,%d,%d,%d,%d,%d,%d\r\n",
      (int)rawData->accelX,
      (int)rawData->accelY,
      (int)rawData->accelZ,
      (int)rawData->temperature,
      (int)rawData->gyroX,
      (int)rawData->gyroY,
      (int)rawData->gyroZ);

  if ((length > 0) && ((uint32_t)length < sizeof(response)))
  {
    (void)SerialPort_WriteBlocking((const uint8_t *)response, (uint16_t)length, 20U);
  }
}

static void App_SendStreamFrame(
    const MPU6050_RawData *rawData,
    uint32_t sequence,
    uint32_t sampleTick)
{
  char response[112];
  int length = snprintf(
      response,
      sizeof(response),
      "IMU,STREAM,%lu,%lu,%d,%d,%d,%d,%d,%d,%d\r\n",
      (unsigned long)sequence,
      (unsigned long)sampleTick,
      (int)rawData->accelX,
      (int)rawData->accelY,
      (int)rawData->accelZ,
      (int)rawData->temperature,
      (int)rawData->gyroX,
      (int)rawData->gyroY,
      (int)rawData->gyroZ);

  if ((length > 0) && ((uint32_t)length < sizeof(response)))
  {
    (void)SerialPort_WriteBlocking((const uint8_t *)response, (uint16_t)length, 20U);
  }
}

static void App_SendFrameHex(const uint8_t *frame, uint16_t length)
{
  static const char prefix[] = "FRAME,HEX,";
  static const char hexDigits[] = "0123456789ABCDEF";
  char response[96];
  uint16_t index = 0U;
  uint16_t frameIndex;

  while ((index < (uint16_t)(sizeof(prefix) - 1U)) &&
         (index < (uint16_t)sizeof(response)))
  {
    response[index] = prefix[index];
    index++;
  }

  for (frameIndex = 0U; frameIndex < length; frameIndex++)
  {
    if ((uint32_t)index + 2U > sizeof(response))
    {
      return;
    }

    response[index++] = hexDigits[(frame[frameIndex] >> 4) & 0x0FU];
    response[index++] = hexDigits[frame[frameIndex] & 0x0FU];
  }

  if ((uint32_t)index + 2U > sizeof(response))
  {
    return;
  }

  response[index++] = '\r';
  response[index++] = '\n';
  (void)SerialPort_WriteBlocking((const uint8_t *)response, index, 20U);
}

static void App_CopyFrameData(
    const MPU6050_RawData *rawData,
    SensorFrameData *frameData)
{
  frameData->accelX = rawData->accelX;
  frameData->accelY = rawData->accelY;
  frameData->accelZ = rawData->accelZ;
  frameData->temperature = rawData->temperature;
  frameData->gyroX = rawData->gyroX;
  frameData->gyroY = rawData->gyroY;
  frameData->gyroZ = rawData->gyroZ;
}

static int App_ScaledInteger(float value, float scale)
{
  float scaled = value * scale;
  return (int)(scaled + ((scaled >= 0.0f) ? 0.5f : -0.5f));
}

static void App_SendBoardInferenceResult(
    const BoardGestureResult *result,
    uint32_t sampleTick)
{
  char response[224];
  int length = snprintf(
      response,
      sizeof(response),
      "AI,%lu,%lu,%s,%s,%d,%u,%d,%d,%d,%d,%d,%d,%d\r\n",
      (unsigned long)boardResultSequence,
      (unsigned long)sampleTick,
      BoardGesture_ClassName(result->currentClass),
      BoardGesture_ClassName(result->votedClass),
      App_ScaledInteger(result->confidence, 1000.0f),
      (unsigned int)result->voteCount,
      App_ScaledInteger(result->probabilities[0], 1000.0f),
      App_ScaledInteger(result->probabilities[1], 1000.0f),
      App_ScaledInteger(result->probabilities[2], 1000.0f),
      App_ScaledInteger(result->probabilities[3], 1000.0f),
      App_ScaledInteger(result->probabilities[4], 1000.0f),
      App_ScaledInteger(result->probabilities[5], 1000.0f),
      App_ScaledInteger(result->probabilities[6], 1000.0f));

  if ((length > 0) && ((uint32_t)length < sizeof(response)))
  {
    (void)SerialPort_WriteBlocking(
        (const uint8_t *)response,
        (uint16_t)length,
        20U);
    boardResultSequence++;
  }
}

static void App_SendBoardCollect(uint16_t sampleCount)
{
  char response[40];
  int length = snprintf(
      response,
      sizeof(response),
      "AI,COLLECT,%u\r\n",
      (unsigned int)sampleCount);

  if ((length > 0) && ((uint32_t)length < sizeof(response)))
  {
    (void)SerialPort_WriteBlocking(
        (const uint8_t *)response,
        (uint16_t)length,
        20U);
  }
}

void App_Init(void)
{
  SerialPort_Init();
  CommandParser_Init(&commandParser);
  applicationStreaming = 0U;
  applicationBinary = 0U;
  applicationBoardInference = 0U;
  mpuReady = 0U;
  lastSampleTick = 0U;
  streamSequence = 0U;
  frameSequence = 0U;
  boardResultSequence = 0U;
  BoardGesture_Init(&boardGesture);
}

void App_Run(void)
{
  uint8_t receivedByte;

  while (SerialPort_ReadByte(&receivedByte) != 0)
  {
    switch (CommandParser_FeedByte(&commandParser, receivedByte))
    {
      case COMMAND_PING:
      {
        static const uint8_t response[] = "PONG\r\n";
        (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        break;
      }

      case COMMAND_START:
      {
        static const uint8_t response[] = "ACK,START\r\n";

        if (App_InitializeMpuForStream() == 0U)
        {
          static const uint8_t errorResponse[] = "ERR,IMU_INIT\r\n";
          applicationStreaming = 0U;
          applicationBinary = 0U;
          applicationBoardInference = 0U;
          (void)SerialPort_WriteBlocking(errorResponse, (uint16_t)(sizeof(errorResponse) - 1U), 10U);
        }
        else
        {
          applicationStreaming = 1U;
          applicationBinary = 0U;
          applicationBoardInference = 0U;
          lastSampleTick = HAL_GetTick();
          streamSequence = 0U;
          (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        }
        break;
      }

      case COMMAND_STOP:
      {
        static const uint8_t response[] = "ACK,STOP\r\n";
        applicationStreaming = 0U;
        applicationBinary = 0U;
        applicationBoardInference = 0U;
        (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        break;
      }

      case COMMAND_STATUS:
      {
        static const uint8_t idleResponse[] = "STATE,IDLE\r\n";
        static const uint8_t streamingResponse[] = "STATE,STREAMING\r\n";
        static const uint8_t binaryStreamingResponse[] = "STATE,BINARY_STREAMING\r\n";

        if ((applicationStreaming != 0U) && (applicationBinary != 0U))
        {
          (void)SerialPort_WriteBlocking(
              binaryStreamingResponse,
              (uint16_t)(sizeof(binaryStreamingResponse) - 1U),
              10U);
        }
        else if ((applicationStreaming != 0U) &&
                 (applicationBoardInference != 0U))
        {
          static const uint8_t boardResponse[] =
              "STATE,BOARD_INFERENCE\r\n";
          (void)SerialPort_WriteBlocking(
              boardResponse,
              (uint16_t)(sizeof(boardResponse) - 1U),
              10U);
        }
        else if (applicationStreaming != 0U)
        {
          (void)SerialPort_WriteBlocking(
              streamingResponse,
              (uint16_t)(sizeof(streamingResponse) - 1U),
              10U);
        }
        else
        {
          (void)SerialPort_WriteBlocking(
              idleResponse,
              (uint16_t)(sizeof(idleResponse) - 1U),
              10U);
        }
        break;
      }

      case COMMAND_IMU_ID:
      {
        uint8_t identity = 0U;

        if (MPU6050_ReadWhoAmI(&identity) == HAL_OK)
        {
          static const uint8_t prefix[] = "IMU,WHO_AM_I,0x";
          uint8_t hexDigits[] = "0123456789ABCDEF";
          uint8_t response[sizeof(prefix) - 1U + 4U] = {0};
          uint16_t index = 0U;

          while (index < (sizeof(prefix) - 1U))
          {
            response[index] = prefix[index];
            index++;
          }

          response[index++] = hexDigits[(identity >> 4) & 0x0FU];
          response[index++] = hexDigits[identity & 0x0FU];
          response[index++] = (uint8_t)'\r';
          response[index++] = (uint8_t)'\n';

          (void)SerialPort_WriteBlocking(response, index, 10U);
        }
        else
        {
          static const uint8_t response[] = "ERR,IMU_READ\r\n";
          (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        }
        break;
      }

      case COMMAND_IMU_RAW:
      {
        MPU6050_RawData rawData;

        if (App_EnsureMpuReady() == 0U)
        {
          static const uint8_t response[] = "ERR,IMU_INIT\r\n";
          (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        }
        else if (MPU6050_ReadRaw(&rawData) != HAL_OK)
        {
          static const uint8_t response[] = "ERR,IMU_READ\r\n";
          (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        }
        else
        {
          App_SendRawData(&rawData);
        }
        break;
      }

      case COMMAND_FRAME_HEX:
      {
        MPU6050_RawData rawData;
        SensorFrameData frameData;
        uint8_t frame[SENSOR_FRAME_LENGTH];
        uint16_t frameLength;
        uint32_t sampleTick = HAL_GetTick();

        if (applicationStreaming != 0U)
        {
          static const uint8_t response[] = "ERR,BUSY\r\n";
          (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        }
        else if (App_EnsureMpuReady() == 0U)
        {
          static const uint8_t response[] = "ERR,IMU_INIT\r\n";
          (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        }
        else if (MPU6050_ReadRaw(&rawData) != HAL_OK)
        {
          static const uint8_t response[] = "ERR,IMU_READ\r\n";
          (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        }
        else
        {
          App_CopyFrameData(&rawData, &frameData);

          frameLength = SensorFrame_Encode(
              frame,
              (uint16_t)sizeof(frame),
              frameSequence,
              sampleTick,
              &frameData);

          if (frameLength == SENSOR_FRAME_LENGTH)
          {
            App_SendFrameHex(frame, frameLength);
            frameSequence++;
          }
          else
          {
            static const uint8_t response[] = "ERR,FRAME_ENCODE\r\n";
            (void)SerialPort_WriteBlocking(
                response,
                (uint16_t)(sizeof(response) - 1U),
                10U);
          }
        }
        break;
      }

      case COMMAND_BIN_START:
      {
        static const uint8_t response[] = "ACK,BIN_START\r\n";

        if (App_InitializeMpuForStream() == 0U)
        {
          static const uint8_t errorResponse[] = "ERR,IMU_INIT\r\n";
          applicationStreaming = 0U;
          applicationBinary = 0U;
          applicationBoardInference = 0U;
          (void)SerialPort_WriteBlocking(
              errorResponse,
              (uint16_t)(sizeof(errorResponse) - 1U),
              10U);
        }
        else
        {
          applicationStreaming = 1U;
          applicationBinary = 1U;
          applicationBoardInference = 0U;
          lastSampleTick = HAL_GetTick();
          frameSequence = 0U;
          (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        }
        break;
      }

      case COMMAND_BIN_STOP:
      {
        static const uint8_t response[] = "ACK,BIN_STOP\r\n";
        applicationStreaming = 0U;
        applicationBinary = 0U;
        applicationBoardInference = 0U;
        (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        break;
      }

      case COMMAND_AI_START:
      {
        static const uint8_t response[] = "ACK,AI_START\r\n";

        if (App_InitializeMpuForStream() == 0U)
        {
          static const uint8_t errorResponse[] = "ERR,IMU_INIT\r\n";
          applicationStreaming = 0U;
          applicationBinary = 0U;
          applicationBoardInference = 0U;
          (void)SerialPort_WriteBlocking(
              errorResponse,
              (uint16_t)(sizeof(errorResponse) - 1U),
              10U);
        }
        else
        {
          applicationStreaming = 1U;
          applicationBinary = 0U;
          applicationBoardInference = 1U;
          lastSampleTick = HAL_GetTick();
          boardResultSequence = 0U;
          BoardGesture_Init(&boardGesture);
          (void)SerialPort_WriteBlocking(
              response,
              (uint16_t)(sizeof(response) - 1U),
              10U);
        }
        break;
      }

      case COMMAND_AI_STOP:
      {
        static const uint8_t response[] = "ACK,AI_STOP\r\n";
        applicationStreaming = 0U;
        applicationBinary = 0U;
        applicationBoardInference = 0U;
        (void)SerialPort_WriteBlocking(
            response,
            (uint16_t)(sizeof(response) - 1U),
            10U);
        break;
      }

      case COMMAND_UNKNOWN:
      {
        static const uint8_t response[] = "ERR,UNKNOWN\r\n";
        (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
        break;
      }

      case COMMAND_NONE:
      default:
        break;
    }
  }

  if (applicationStreaming != 0U)
  {
    uint32_t now = HAL_GetTick();

    if ((uint32_t)(now - lastSampleTick) >= 10U)
    {
      MPU6050_RawData rawData;

      lastSampleTick += 10U;
      if ((uint32_t)(now - lastSampleTick) >= 10U)
      {
        lastSampleTick = now;
      }

      if (MPU6050_ReadRaw(&rawData) == HAL_OK)
      {
        if (applicationBoardInference != 0U)
        {
          BoardGestureResult result;
          float accelX = (float)rawData.accelX / 16384.0f;
          float accelY = (float)rawData.accelY / 16384.0f;
          float accelZ = (float)rawData.accelZ / 16384.0f;
          float gyroX = (float)rawData.gyroX / 131.0f;
          float gyroY = (float)rawData.gyroY / 131.0f;
          float gyroZ = (float)rawData.gyroZ / 131.0f;

          if (BoardGesture_Push(
                  &boardGesture,
                  accelX,
                  accelY,
                  accelZ,
                  gyroX,
                  gyroY,
                  gyroZ,
                  &result) != 0U)
          {
            App_SendBoardInferenceResult(&result, now);
          }
          else
          {
            uint16_t sampleCount =
                BoardGesture_SampleCount(&boardGesture);
            if ((sampleCount < 200U) &&
                ((sampleCount % 20U) == 0U))
            {
              App_SendBoardCollect(sampleCount);
            }
          }
        }
        else if (applicationBinary != 0U)
        {
          SensorFrameData frameData;
          uint8_t frame[SENSOR_FRAME_LENGTH];
          uint16_t frameLength;

          App_CopyFrameData(&rawData, &frameData);
          frameLength = SensorFrame_Encode(
              frame,
              (uint16_t)sizeof(frame),
              frameSequence,
              now,
              &frameData);

          if (frameLength == SENSOR_FRAME_LENGTH)
          {
            (void)SerialPort_WriteBlocking(frame, frameLength, 20U);
            frameSequence++;
          }
          else
          {
            static const uint8_t response[] = "ERR,FRAME_ENCODE\r\n";
            applicationStreaming = 0U;
            applicationBinary = 0U;
            applicationBoardInference = 0U;
            (void)SerialPort_WriteBlocking(
                response,
                (uint16_t)(sizeof(response) - 1U),
                10U);
          }
        }
        else
        {
          App_SendStreamFrame(&rawData, streamSequence, now);
          streamSequence++;
        }
      }
      else
      {
        static const uint8_t response[] = "ERR,IMU_READ\r\n";
        applicationStreaming = 0U;
        applicationBinary = 0U;
        applicationBoardInference = 0U;
        (void)SerialPort_WriteBlocking(response, (uint16_t)(sizeof(response) - 1U), 10U);
      }
    }
  }
}
