#include "gesture_model.h"

#define CONV1_CHANNELS 16U
#define CONV1_LENGTH GESTURE_MODEL_INPUT_SIZE
#define POOL1_LENGTH (CONV1_LENGTH / 2U)
#define CONV2_CHANNELS 32U
#define CONV2_LENGTH POOL1_LENGTH
#define POOL2_LENGTH (CONV2_LENGTH / 2U)

static float gestureNormalized
    [GESTURE_MODEL_INPUT_SIZE][GESTURE_MODEL_FEATURE_COUNT];
static float gestureConv1[CONV1_CHANNELS][CONV1_LENGTH];
static float gestureConv2[CONV2_CHANNELS][CONV2_LENGTH];

static float GestureModel_Max(float left, float right)
{
  return (left > right) ? left : right;
}

static float GestureModel_Exp(float value)
{
  union
  {
    uint32_t bits;
    float value;
  } scale;
  float reduced;
  float term = 1.0f;
  float sum = 1.0f;
  int32_t exponent;
  uint8_t order;

  if (value < -20.0f)
  {
    return 0.0f;
  }

  exponent = (int32_t)(value * 1.4426950408889634f +
      ((value < 0.0f) ? -0.5f : 0.5f));
  reduced = value - ((float)exponent * 0.6931471805599453f);
  for (order = 1U; order <= 6U; order++)
  {
    term *= reduced / (float)order;
    sum += term;
  }
  scale.bits = (uint32_t)(exponent + 127) << 23U;
  return sum * scale.value;
}

uint8_t GestureModel_Predict(
    const float samples[GESTURE_MODEL_INPUT_SIZE]
                        [GESTURE_MODEL_FEATURE_COUNT],
    float probabilities[GESTURE_MODEL_CLASS_COUNT])
{
  float accelerationMean[3] = {0.0f, 0.0f, 0.0f};
  float pooled[CONV2_CHANNELS];
  float logits[GESTURE_MODEL_CLASS_COUNT];
  float maximumLogit;
  float exponentialSum = 0.0f;
  uint16_t sampleIndex;
  uint16_t outputIndex;
  uint8_t channelIndex;
  uint8_t inputChannel;
  uint8_t kernelIndex;
  uint8_t classIndex;

  if ((samples == 0) || (probabilities == 0))
  {
    return 0U;
  }

  for (sampleIndex = 0U;
       sampleIndex < GESTURE_MODEL_INPUT_SIZE;
       sampleIndex++)
  {
    for (channelIndex = 0U; channelIndex < 3U; channelIndex++)
    {
      accelerationMean[channelIndex] +=
          samples[sampleIndex][channelIndex];
    }
  }
  for (channelIndex = 0U; channelIndex < 3U; channelIndex++)
  {
    accelerationMean[channelIndex] /=
        (float)GESTURE_MODEL_INPUT_SIZE;
  }

  for (sampleIndex = 0U;
       sampleIndex < GESTURE_MODEL_INPUT_SIZE;
       sampleIndex++)
  {
    for (channelIndex = 0U;
         channelIndex < GESTURE_MODEL_FEATURE_COUNT;
         channelIndex++)
    {
      float value = samples[sampleIndex][channelIndex];
      if (channelIndex < 3U)
      {
        value -= accelerationMean[channelIndex];
      }
      value = (value - gesture_model_normalization_mean[channelIndex]) /
          gesture_model_normalization_std[channelIndex];
      gestureNormalized[sampleIndex][channelIndex] = value;
    }
  }

  for (channelIndex = 0U; channelIndex < CONV1_CHANNELS; channelIndex++)
  {
    for (sampleIndex = 0U; sampleIndex < CONV1_LENGTH; sampleIndex++)
    {
      float sum = gesture_model_conv1_bias[channelIndex];
      for (inputChannel = 0U;
           inputChannel < GESTURE_MODEL_FEATURE_COUNT;
           inputChannel++)
      {
        for (kernelIndex = 0U; kernelIndex < 5U; kernelIndex++)
        {
          int32_t inputIndex =
              (int32_t)sampleIndex + (int32_t)kernelIndex - 2;
          if ((inputIndex >= 0) &&
              (inputIndex < (int32_t)GESTURE_MODEL_INPUT_SIZE))
          {
            sum += gestureNormalized[inputIndex][inputChannel] *
                gesture_model_conv1_weight[channelIndex]
                                           [inputChannel]
                                           [kernelIndex];
          }
        }
      }
      gestureConv1[channelIndex][sampleIndex] =
          (sum > 0.0f) ? sum : 0.0f;
    }
  }

  for (channelIndex = 0U; channelIndex < CONV1_CHANNELS; channelIndex++)
  {
    for (outputIndex = 0U; outputIndex < POOL1_LENGTH; outputIndex++)
    {
      gestureConv1[channelIndex][outputIndex] = GestureModel_Max(
          gestureConv1[channelIndex][outputIndex * 2U],
          gestureConv1[channelIndex][outputIndex * 2U + 1U]);
    }
  }

  for (channelIndex = 0U; channelIndex < CONV2_CHANNELS; channelIndex++)
  {
    for (outputIndex = 0U; outputIndex < CONV2_LENGTH; outputIndex++)
    {
      float sum = gesture_model_conv2_bias[channelIndex];
      for (inputChannel = 0U;
           inputChannel < CONV1_CHANNELS;
           inputChannel++)
      {
        for (kernelIndex = 0U; kernelIndex < 3U; kernelIndex++)
        {
          int32_t inputIndex =
              (int32_t)outputIndex + (int32_t)kernelIndex - 1;
          if ((inputIndex >= 0) &&
              (inputIndex < (int32_t)POOL1_LENGTH))
          {
            sum += gestureConv1[inputChannel][inputIndex] *
                gesture_model_conv2_weight[channelIndex]
                                           [inputChannel]
                                           [kernelIndex];
          }
        }
      }
      gestureConv2[channelIndex][outputIndex] =
          (sum > 0.0f) ? sum : 0.0f;
    }
  }

  for (channelIndex = 0U; channelIndex < CONV2_CHANNELS; channelIndex++)
  {
    float channelSum = 0.0f;
    for (outputIndex = 0U; outputIndex < POOL2_LENGTH; outputIndex++)
    {
      channelSum += GestureModel_Max(
          gestureConv2[channelIndex][outputIndex * 2U],
          gestureConv2[channelIndex][outputIndex * 2U + 1U]);
    }
    pooled[channelIndex] = channelSum / (float)POOL2_LENGTH;
  }

  for (classIndex = 0U;
       classIndex < GESTURE_MODEL_CLASS_COUNT;
       classIndex++)
  {
    float sum = gesture_model_dense_bias[classIndex];
    for (channelIndex = 0U; channelIndex < CONV2_CHANNELS; channelIndex++)
    {
      sum += gesture_model_dense_weight[classIndex][channelIndex] *
          pooled[channelIndex];
    }
    logits[classIndex] = sum;
  }

  maximumLogit = logits[0];
  for (classIndex = 1U;
       classIndex < GESTURE_MODEL_CLASS_COUNT;
       classIndex++)
  {
    maximumLogit = GestureModel_Max(maximumLogit, logits[classIndex]);
  }

  for (classIndex = 0U;
       classIndex < GESTURE_MODEL_CLASS_COUNT;
       classIndex++)
  {
    probabilities[classIndex] = GestureModel_Exp(
        logits[classIndex] - maximumLogit);
    exponentialSum += probabilities[classIndex];
  }
  if (exponentialSum <= 0.0f)
  {
    return 0U;
  }
  for (classIndex = 0U;
       classIndex < GESTURE_MODEL_CLASS_COUNT;
       classIndex++)
  {
    probabilities[classIndex] /= exponentialSum;
  }
  return 1U;
}

uint8_t GestureModel_ArgMax(
    const float probabilities[GESTURE_MODEL_CLASS_COUNT])
{
  uint8_t bestIndex = 0U;
  uint8_t classIndex;

  if (probabilities == 0)
  {
    return 0U;
  }
  for (classIndex = 1U;
       classIndex < GESTURE_MODEL_CLASS_COUNT;
       classIndex++)
  {
    if (probabilities[classIndex] > probabilities[bestIndex])
    {
      bestIndex = classIndex;
    }
  }
  return bestIndex;
}
