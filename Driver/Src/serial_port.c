#include "serial_port.h"

#include "ringbuffer.h"
#include "usart.h"

#define SERIAL_RX_STORAGE_SIZE 512U
#define SERIAL_TX_STORAGE_SIZE 2048U

static uint8_t serialRxStorage[SERIAL_RX_STORAGE_SIZE];
static uint8_t serialTxStorage[SERIAL_TX_STORAGE_SIZE];
static RingBuffer serialRxRing;
static RingBuffer serialTxRing;
static uint8_t serialRxByte;

void SerialPort_Init(void)
{
  rbInit(&serialRxRing, serialRxStorage, (uint16_t)sizeof(serialRxStorage));
  rbInit(&serialTxRing, serialTxStorage, (uint16_t)sizeof(serialTxStorage));
  (void)HAL_UART_Receive_IT(&huart1, &serialRxByte, 1U);
}

int SerialPort_ReadByte(uint8_t *value)
{
  if ((value == 0) || (rbIsEmpty(&serialRxRing) != 0))
  {
    return 0;
  }

  *value = rbPop(&serialRxRing);
  return 1;
}

int SerialPort_WriteBlocking(const uint8_t *data, uint16_t length, uint32_t timeout_ms)
{
  if ((data == 0) || (length == 0U))
  {
    return -1;
  }

  return (HAL_UART_Transmit(&huart1, (uint8_t *)data, length, timeout_ms) == HAL_OK) ? 0 : -1;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    rbPush(&serialRxRing, serialRxByte);
    (void)HAL_UART_Receive_IT(&huart1, &serialRxByte, 1U);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    __HAL_UART_CLEAR_OREFLAG(&huart1);
    (void)HAL_UART_Receive_IT(&huart1, &serialRxByte, 1U);
  }
}
