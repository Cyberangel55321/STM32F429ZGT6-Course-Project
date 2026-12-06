#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H

#include <stdint.h>

void SerialPort_Init(void);
int SerialPort_ReadByte(uint8_t *value);
int SerialPort_WriteBlocking(const uint8_t *data, uint16_t length, uint32_t timeout_ms);

#endif
