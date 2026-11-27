#pragma once
#include "model.h"

namespace audio {
struct Prediction {
  const char *label;
  float score;
};

inline Prediction classify(const float *features) {
  float distances[model::count];
  int winner = 0;
  for (int label = 0; label < model::count; ++label) {
    float sum = 0.0f;
    for (int i = 0; i < featureCount; ++i) {
      const float difference = (features[i] - model::centers[label][i]) / model::scale[i];
      sum += difference * difference;
    }
    distances[label] = sum / featureCount;
    if (distances[label] < distances[winner]) winner = label;
  }
  float total = 0.0f;
  for (float distance : distances)
    total += expf((distances[winner] - distance) / 0.25f);
  return {model::labels[winner], 1.0f / total};
}
}  // namespace audio
