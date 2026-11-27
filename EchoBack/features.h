#pragma once
#include <cmath>
#include <cstdint>

namespace audio {
constexpr int sampleRate = 8000;
constexpr int frameSize = 256;
constexpr int frameCount = 32;
constexpr int sampleCount = frameSize * frameCount;
constexpr int bandCount = 10;
constexpr int featureCount = bandCount * 2 + 2;
constexpr int bandEdges[] = {2, 4, 7, 11, 17, 24, 34, 48, 67, 92, 124};
constexpr float pi = 3.14159265358979323846f;

class Features {
  float real[frameSize], imag[frameSize];
  float window[frameSize], cosine[frameSize / 2], sine[frameSize / 2];

  void fft() {
    for (int i = 1, j = 0; i < frameSize; ++i) {
      int bit = frameSize >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) {
        float saved = real[i];
        real[i] = real[j];
        real[j] = saved;
      }
    }
    for (int length = 2; length <= frameSize; length *= 2) {
      const int half = length / 2;
      const int stride = frameSize / length;
      for (int base = 0; base < frameSize; base += length) {
        for (int j = 0; j < half; ++j) {
          const int left = base + j;
          const int right = left + half;
          const int k = j * stride;
          const float r = real[right] * cosine[k] - imag[right] * sine[k];
          const float m = real[right] * sine[k] + imag[right] * cosine[k];
          real[right] = real[left] - r;
          imag[right] = imag[left] - m;
          real[left] += r;
          imag[left] += m;
        }
      }
    }
  }


 public:
  void begin() {
    for (int i = 0; i < frameSize; ++i)
      window[i] = 0.5f - 0.5f * cosf(2 * pi * i / (frameSize - 1));
    for (int i = 0; i < frameSize / 2; ++i) {
      cosine[i] = cosf(2 * pi * i / frameSize);
      sine[i] = -sinf(2 * pi * i / frameSize);
    }
  }

  float extract(const int16_t *samples, float *features) {
    float sum[bandCount + 1] = {}, squareSum[bandCount + 1] = {};
    float energy = 0.0f;
    for (int frame = 0; frame < frameCount; ++frame) {
      const int16_t *input = samples + frame * frameSize;
      float mean = 0.0f, frameEnergy = 0.0f;
      for (int i = 0; i < frameSize; ++i) mean += input[i];
      mean /= frameSize;
      for (int i = 0; i < frameSize; ++i) {
        const float value = (input[i] - mean) / 32768.0f;
        frameEnergy += value * value;
        real[i] = value * window[i];
        imag[i] = 0;
      }
      energy += frameEnergy;
      const float db = 10 * log10f(fmaxf(frameEnergy / frameSize, 1e-10f));
      sum[bandCount] += db;
      squareSum[bandCount] += db * db;

      fft();
      float bands[bandCount] = {}, total = 0.0f;
      for (int band = 0; band < bandCount; ++band) {
        for (int k = bandEdges[band]; k < bandEdges[band + 1]; ++k)
          bands[band] += real[k] * real[k] + imag[k] * imag[k];
        total += bands[band];
      }
      for (int band = 0; band < bandCount; ++band) {
        const float value = log10f(0.001f + bands[band] / fmaxf(total, 1e-12f));
        sum[band] += value;
        squareSum[band] += value * value;
      }
    }
    for (int i = 0; i <= bandCount; ++i) {
      const float mean = sum[i] / frameCount;
      features[2 * i] = mean;
      features[2 * i + 1] = sqrtf(fmaxf(0, squareSum[i] / frameCount - mean * mean));
    }
    return 10 * log10f(fmaxf(energy / sampleCount, 1e-10f));
  }
};
}  // namespace audio
