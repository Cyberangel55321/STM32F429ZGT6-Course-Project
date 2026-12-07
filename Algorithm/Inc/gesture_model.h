#ifndef GESTURE_MODEL_H
#define GESTURE_MODEL_H

#include <stdint.h>

#include "gesture_model_data.h"

uint8_t GestureModel_Predict(
    const float samples[GESTURE_MODEL_INPUT_SIZE]
                        [GESTURE_MODEL_FEATURE_COUNT],
    float probabilities[GESTURE_MODEL_CLASS_COUNT]);

uint8_t GestureModel_ArgMax(
    const float probabilities[GESTURE_MODEL_CLASS_COUNT]);

#endif
