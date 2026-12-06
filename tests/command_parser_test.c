#include "command_parser.h"

#include <assert.h>
#include <stddef.h>

static CommandId FeedString(CommandParser *parser, const char *text)
{
  CommandId command = COMMAND_NONE;

  while (*text != '\0')
  {
    command = CommandParser_FeedByte(parser, (uint8_t)*text);
    text++;
  }

  return command;
}

int main(void)
{
  CommandParser parser;

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "PING\r\n") == COMMAND_PING);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "START\n") == COMMAND_START);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "STOP\n") == COMMAND_STOP);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "STATUS\n") == COMMAND_STATUS);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "IMU_ID\n") == COMMAND_IMU_ID);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "IMU_RAW\n") == COMMAND_IMU_RAW);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "FRAME_HEX\n") == COMMAND_FRAME_HEX);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "BIN_START\n") == COMMAND_BIN_START);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "BIN_STOP\n") == COMMAND_BIN_STOP);

  CommandParser_Init(&parser);
  assert(FeedString(&parser, "ABC\n") == COMMAND_UNKNOWN);

  return 0;
}
