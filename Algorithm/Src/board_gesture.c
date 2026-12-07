#include "board_gesture.h"
#include <string.h>

#define GESTURE_INFERENCE_INTERVAL 20U

static void BoardGesture_ShiftWindow(BoardGesture *gesture)
{
  uint16_t sampleIndex;
  uint8_t featureIndex;

  for (sampleIndex = 1U;
       sampleIndex < GESTURE_MODEL_INPUT_SIZE;
       sampleIndex++)
  {
    for (featureIndex = 0U;
         featureIndex < GESTURE_MODEL_FEATURE_COUNT;
         featureIndex++)
    {
      gesture->samples[sampleIndex - 1U][featureIndex] =
          gesture->samples[sampleIndex][featureIndex];
    }
  }
}

static void BoardGesture_AddVote(
    BoardGesture *gesture,
    uint8_t classIndex,
    float confidence)
{
  gesture->voteClasses[gesture->voteWriteIndex] = classIndex;
  gesture->voteConfidences[gesture->voteWriteIndex] = confidence;
  gesture->voteWriteIndex =
      (uint8_t)((gesture->voteWriteIndex + 1U) %
      BOARD_GESTURE_VOTE_COUNT);
  if (gesture->voteCount < BOARD_GESTURE_VOTE_COUNT)
  {
    gesture->voteCount++;
  }
}

static void BoardGesture_Vote(
    const BoardGesture *gesture,
    BoardGestureResult *result)
{
  uint8_t counts[GESTURE_MODEL_CLASS_COUNT] = {0U};
  float confidenceSums[GESTURE_MODEL_CLASS_COUNT] = {0.0f};
  uint8_t latestIndex[GESTURE_MODEL_CLASS_COUNT] = {0U};
  uint8_t index;
  uint8_t classIndex;
  uint8_t maximumCount = 0U;

  for (index = 0U; index < gesture->voteCount; index++)
  {
    classIndex = gesture->voteClasses[index];
    counts[classIndex]++;
    confidenceSums[classIndex] += gesture->voteConfidences[index];
    latestIndex[classIndex] = index;
  }

  result->votedClass = 0U;
  for (classIndex = 0U;
       classIndex < GESTURE_MODEL_CLASS_COUNT;
       classIndex++)
  {
    if (counts[classIndex] > maximumCount)
    {
      maximumCount = counts[classIndex];
      result->votedClass = classIndex;
    }
    else if ((counts[classIndex] == maximumCount) &&
             (maximumCount > 0U))
    {
      if ((confidenceSums[classIndex] >
           confidenceSums[result->votedClass]) ||
          ((confidenceSums[classIndex] ==
            confidenceSums[result->votedClass]) &&
           (latestIndex[classIndex] >
            latestIndex[result->votedClass])))
      {
        result->votedClass = classIndex;
      }
    }
  }
  result->voteCount = maximumCount;
}

static uint8_t BoardGesture_RunInference(
    BoardGesture *gesture,
    BoardGestureResult *result)
{
  if (!GestureModel_Predict(
          (const float (*)[GESTURE_MODEL_FEATURE_COUNT])gesture->samples,
          result->probabilities))
  {
    return 0U;
  }
  result->currentClass = GestureModel_ArgMax(result->probabilities);
  result->confidence = result->probabilities[result->currentClass];
  BoardGesture_AddVote(
      gesture,
      result->currentClass,
      result->confidence);
  BoardGesture_Vote(gesture, result);
  gesture->samplesSinceInference = 0U;
  return 1U;
}

void BoardGesture_Init(BoardGesture *gesture)
{
  if (gesture == 0)
  {
    return;
  }
  (void)memset(gesture, 0, sizeof(*gesture));
}

uint8_t BoardGesture_Push(
    BoardGesture *gesture,
    float accelX,
    float accelY,
    float accelZ,
    float gyroX,
    float gyroY,
    float gyroZ,
    BoardGestureResult *result)
{
  uint16_t targetIndex;
  uint8_t windowWasFull;

  if ((gesture == 0) || (result == 0))
  {
    return 0U;
  }

  if (gesture->sampleCount < GESTURE_MODEL_INPUT_SIZE)
  {
    windowWasFull = 0U;
    targetIndex = gesture->sampleCount;
    gesture->sampleCount++;
  }
  else
  {
    windowWasFull = 1U;
    BoardGesture_ShiftWindow(gesture);
    targetIndex = GESTURE_MODEL_INPUT_SIZE - 1U;
  }

  gesture->samples[targetIndex][0] = accelX;
  gesture->samples[targetIndex][1] = accelY;
  gesture->samples[targetIndex][2] = accelZ;
  gesture->samples[targetIndex][3] = gyroX;
  gesture->samples[targetIndex][4] = gyroY;
  gesture->samples[targetIndex][5] = gyroZ;

  if (windowWasFull == 0U)
  {
    if (gesture->sampleCount == GESTURE_MODEL_INPUT_SIZE)
    {
      return BoardGesture_RunInference(gesture, result);
    }
    return 0U;
  }

  gesture->samplesSinceInference++;
  if (gesture->samplesSinceInference >= GESTURE_INFERENCE_INTERVAL)
  {
    return BoardGesture_RunInference(gesture, result);
  }
  return 0U;
}

uint16_t BoardGesture_SampleCount(const BoardGesture *gesture)
{
  return (gesture == 0) ? 0U : gesture->sampleCount;
}

const char *BoardGesture_ClassName(uint8_t classIndex)
{
  if (classIndex >= GESTURE_MODEL_CLASS_COUNT)
  {
    return "unknown";
  }
  return gesture_model_class_names[classIndex];
}
