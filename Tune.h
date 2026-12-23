#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Pitch detector (YIN) plus a period-synchronous delay-line pitch shifter
struct Tune {
  static constexpr int SZ = 16384, MASK = SZ - 1;
  float buf[SZ] = {}, sr = 44100;
  int w = 0, count = 0, fade = 0, fadeLen = 1;
  float d = 200, old = 200, period = 200, target = 0, cur = 0;
  std::vector<float> df;

  void prepare(double rate) {
    sr = (float) rate; df.assign((size_t) (sr / 70) + 2, 0.f);
    std::fill(buf, buf + SZ, 0.f); w = count = fade = 0; d = old = period = 200; target = cur = 0;
  }
  float read(float delay) const {
    float p = (float) w - delay + SZ; int i = (int) p; float f = p - i;
    return buf[i & MASK] * (1 - f) + buf[(i + 1) & MASK] * f;
  }
  static bool inScale(int note, int key, int scale) {
    static const int major = 0xAB5, minor = 0x5AD;
    if (scale == 2) return true;
    return ((scale == 0 ? major : minor) >> (((note - key) % 12 + 12) % 12)) & 1;
  }
  void detect(int key, int scale) {
    int lo = (int) (sr / 800), hi = (int) (sr / 70), win = (int) (sr * 0.023f);
    float sum = 0; int best = 0;
    for (int lag = 1; lag <= hi; ++lag) {
      float e = 0;
      for (int i = 0; i < win; ++i) {
        float x = buf[(w - i + SZ) & MASK] - buf[(w - i - lag + SZ) & MASK]; e += x * x;
      }
      sum += e; df[lag] = sum > 0 ? e * lag / sum : 1;
      if (lag > lo && df[lag - 1] < 0.15f && df[lag] >= df[lag - 1]) { best = lag - 1; break; }
    }
    if (!best) { target = 0; return; }  // breath or consonant: leave it alone
    float a = df[best - 1], b = df[best], c = df[best + 1], den = a - 2 * b + c;
    period = best + (den != 0 ? 0.5f * (a - c) / den : 0);
    float midi = 69 + 12 * std::log2(sr / period / 440), dist = 99;
    int base = (int) std::floor(midi);
    for (int n = base - 2; n <= base + 3; ++n)
      if (inScale(n, key, scale) && std::fabs(n - midi) < std::fabs(dist)) dist = n - midi;
    target = dist;
  }
  float process(float x, int key, int scale, float speedMs, float amount) {
    w = (w + 1) & MASK; buf[w] = x;
    if (++count >= 256) { count = 0; detect(key, scale); }
    float k = speedMs < 1 ? 1.f : 1 - std::exp(-1000 / (speedMs * sr));
    cur += k * (target - cur);
    float step = 1 - std::pow(2.f, cur * amount / 12);
    d += step; old += step;
    if (!fade && (d < 32 || d > 32 + 2 * period)) {
      old = d; d += d < 32 ? period : -period;
      fadeLen = fade = std::max(16, (int) (period * 0.5f));
    }
    float y = read(std::max(d, 2.f));
    if (fade) { float m = (float) fade-- / fadeLen; y += m * (read(std::max(old, 2.f)) - y); }
    return y;
  }
};
