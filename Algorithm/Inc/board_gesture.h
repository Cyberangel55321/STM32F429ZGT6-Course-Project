#ifndef BOARD_GESTURE_H
#define BOARD_GESTURE_H

#include <stdint.h>

#include "gesture_model.h"

#define BOARD_GESTURE_VOTE_COUNT 5U

typedef struct
{
  uint8_t currentClass;
  uint8_t votedClass;
  uint8_t voteCount;
  float confidence;
  float probabilities[GESTURE_MODEL_CLASS_COUNT];
} BoardGestureResult;

typedef struct
{
  float samples[GESTURE_MODEL_INPUT_SIZE]
                [GESTURE_MODEL_FEATURE_COUNT];
  uint16_t sampleCount;
  uint16_t samplesSinceInference;
  uint8_t voteClasses[BOARD_GESTURE_VOTE_COUNT];
  float voteConfidences[BOARD_GESTURE_VOTE_COUNT];
  uint8_t voteCount;
  uint8_t voteWriteIndex;
} BoardGesture;

void BoardGesture_Init(BoardGesture *gesture);

uint8_t BoardGesture_Push(
    BoardGesture *gesture,
    float accelX,
    float accelY,
    float accelZ,
    float gyroX,
    float gyroY,
    float gyroZ,
    BoardGestureResult *result);

uint16_t BoardGesture_SampleCount(const BoardGesture *gesture);

const char *BoardGesture_ClassName(uint8_t classIndex);

#endif
