#pragma once
#include <algorithm>
#include <cmath>

// Soft-knee peak compressor. reduction is how many dB it is turning down right now
struct Comp {
  float sr = 44100, reduction = 0;
  void prepare(double rate) { sr = (float) rate; reduction = 0; }
  // returns the gain to multiply the sample by
  float gain(float peak, float thresh, float ratio, float attackMs, float releaseMs, float makeup) {
    const float knee = 6;
    float over = 20 * std::log10(std::max(peak, 1e-6f)) - thresh;
    float slope = 1 - 1 / ratio, want = 0;
    if (over >= knee / 2) want = slope * over;
    else if (over > -knee / 2) want = slope * (over + knee / 2) * (over + knee / 2) / (2 * knee);
    float ms = want > reduction ? attackMs : releaseMs;
    reduction += (1 - std::exp(-1000 / (ms * sr))) * (want - reduction);
    return std::pow(10.f, (makeup - reduction) / 20);
  }
};
