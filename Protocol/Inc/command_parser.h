#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <stdint.h>

#define COMMAND_PARSER_BUFFER_SIZE 64U

typedef enum
{
  COMMAND_NONE = 0,
  COMMAND_PING,
  COMMAND_START,
  COMMAND_STOP,
  COMMAND_STATUS,
  COMMAND_IMU_ID,
  COMMAND_IMU_RAW,
  COMMAND_FRAME_HEX,
  COMMAND_BIN_START,
  COMMAND_BIN_STOP,
  COMMAND_AI_START,
  COMMAND_AI_STOP,
  COMMAND_UNKNOWN
} CommandId;

typedef struct
{
  uint8_t buffer[COMMAND_PARSER_BUFFER_SIZE];
  uint16_t length;
  uint8_t overflow;
} CommandParser;

void CommandParser_Init(CommandParser *parser);
CommandId CommandParser_FeedByte(CommandParser *parser, uint8_t byte);

#endif
