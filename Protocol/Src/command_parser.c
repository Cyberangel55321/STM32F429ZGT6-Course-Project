#include "command_parser.h"

#include <string.h>

static void CommandParser_Reset(CommandParser *parser)
{
  parser->length = 0U;
  parser->overflow = 0U;
}

void CommandParser_Init(CommandParser *parser)
{
  if (parser == 0)
  {
    return;
  }

  CommandParser_Reset(parser);
}

CommandId CommandParser_FeedByte(CommandParser *parser, uint8_t byte)
{
  CommandId command = COMMAND_NONE;

  if (parser == 0)
  {
    return COMMAND_NONE;
  }

  if (byte == (uint8_t)'\r')
  {
    return COMMAND_NONE;
  }

  if (byte == (uint8_t)'\n')
  {
    if (parser->overflow == 0U)
    {
      if ((parser->length == 4U) &&
          (memcmp(parser->buffer, "PING", 4U) == 0))
      {
        command = COMMAND_PING;
      }
      else if ((parser->length == 5U) &&
               (memcmp(parser->buffer, "START", 5U) == 0))
      {
        command = COMMAND_START;
      }
      else if ((parser->length == 4U) &&
               (memcmp(parser->buffer, "STOP", 4U) == 0))
      {
        command = COMMAND_STOP;
      }
      else if ((parser->length == 6U) &&
               (memcmp(parser->buffer, "STATUS", 6U) == 0))
      {
        command = COMMAND_STATUS;
      }
      else if ((parser->length == 6U) &&
               (memcmp(parser->buffer, "IMU_ID", 6U) == 0))
      {
        command = COMMAND_IMU_ID;
      }
      else if ((parser->length == 7U) &&
               (memcmp(parser->buffer, "IMU_RAW", 7U) == 0))
      {
        command = COMMAND_IMU_RAW;
      }
      else if ((parser->length == 9U) &&
               (memcmp(parser->buffer, "FRAME_HEX", 9U) == 0))
      {
        command = COMMAND_FRAME_HEX;
      }
      else if ((parser->length == 9U) &&
               (memcmp(parser->buffer, "BIN_START", 9U) == 0))
      {
        command = COMMAND_BIN_START;
      }
      else if ((parser->length == 8U) &&
               (memcmp(parser->buffer, "BIN_STOP", 8U) == 0))
      {
        command = COMMAND_BIN_STOP;
      }
      else if ((parser->length == 8U) &&
               (memcmp(parser->buffer, "AI_START", 8U) == 0))
      {
        command = COMMAND_AI_START;
      }
      else if ((parser->length == 7U) &&
               (memcmp(parser->buffer, "AI_STOP", 7U) == 0))
      {
        command = COMMAND_AI_STOP;
      }
      else if (parser->length != 0U)
      {
        command = COMMAND_UNKNOWN;
      }
    }
    else
    {
      command = COMMAND_UNKNOWN;
    }

    CommandParser_Reset(parser);
    return command;
  }

  if (parser->length < COMMAND_PARSER_BUFFER_SIZE)
  {
    parser->buffer[parser->length] = byte;
    parser->length++;
  }
  else
  {
    parser->overflow = 1U;
  }

  return COMMAND_NONE;
}
