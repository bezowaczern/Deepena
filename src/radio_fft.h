#pragma once
#include <math.h>

static inline void Fft(float *re, float *im, int n) {
  for (int i = 1, j = 0; i < n; i++) {
    int bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) {
      float x = re[i]; re[i] = re[j]; re[j] = x;
      x = im[i]; im[i] = im[j]; im[j] = x;
    }
  }
  for (int half = 1; half < n; half <<= 1) {
    const float stepRe = cosf(3.14159265f / half), stepIm = -sinf(3.14159265f / half);
    float wRe = 1, wIm = 0;
    for (int k = 0; k < half; k++) {
      for (int a = k; a < n; a += 2 * half) {
        const int b = a + half;
        const float x = re[b] * wRe - im[b] * wIm, y = re[b] * wIm + im[b] * wRe;
        re[b] = re[a] - x;
        im[b] = im[a] - y;
        re[a] += x;
        im[a] += y;
      }
      const float next = wRe * stepRe - wIm * stepIm;
      wIm = wRe * stepIm + wIm * stepRe;
      wRe = next;
    }
  }
}
