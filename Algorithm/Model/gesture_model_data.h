#ifndef GESTURE_MODEL_DATA_H
#define GESTURE_MODEL_DATA_H

#include <stdint.h>

#define GESTURE_MODEL_INPUT_SIZE 200
#define GESTURE_MODEL_FEATURE_COUNT 6
#define GESTURE_MODEL_CLASS_COUNT 7

extern const float gesture_model_conv1_weight[16][6][5];
extern const float gesture_model_conv1_bias[16];
extern const float gesture_model_conv2_weight[32][16][3];
extern const float gesture_model_conv2_bias[32];
extern const float gesture_model_dense_weight[7][32];
extern const float gesture_model_dense_bias[7];
extern const float gesture_model_normalization_mean[6];
extern const float gesture_model_normalization_std[6];
extern const char *const gesture_model_class_names[7];

#endif
