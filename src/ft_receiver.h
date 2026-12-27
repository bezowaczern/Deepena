#pragma once
#include <stdint.h>
#include "ftx/decode.h"

namespace ft {
enum Mode : uint8_t { FT8, FT4, FT2 };
struct Report {
  char message[48], sender[14], grid[5];
  uint16_t hz;
  int16_t dtMs;
  int8_t snr;
};
bool location(const char *grid, double &lat, double &lon);
bool path(const char *home, const char *grid, int &km, int &bearing);
const char *entity(const char *call);

class Receiver {
 public:
  explicit Receiver(Mode mode);
  ~Receiver();
  Receiver(const Receiver &) = delete;
  Receiver &operator=(const Receiver &) = delete;
  bool ready() const;
  void sample(int64_t utcUs, int16_t audio, void (*receive)(const Report &));
  bool lowMemory() const { return compact; }
  int rate() const { return lastRate; }
  int64_t slotTime() const { return slot; }
 private:
  Mode mode;
  int period, symbol, size, bins, blocks;
  int64_t slot = -1;
  int half = 0, count = 0, lastRate = 0;
  // Aligned words only: rows may live in the ESP32 instruction heap.
  int stride;
  bool compact=false;
  bool allocateRows();
  int16_t sync[946]; // best positive Costas score and half-symbol index per bin
  void spectrum8();
  float transform();
  float separate(float scale);
  void estimate(Report &r,int t,int f,const uint8_t *tones,int length);
  uint8_t *fraction=nullptr;
  struct Peak { uint16_t bin; int16_t db10; };
  Peak *peaks=nullptr;
  struct Hit { uint8_t payload[10]; uint16_t bin; };
  Hit seen[64];
  int used=0, nextTry=12000000;
  void score8(int t,int groups);
  void decode8(int phase, void (*receive)(const Report &));
  int level(int t,int f) {
    auto p=row(t);
    return compact ? (p[f/16]>>(2*(f%16)))&3 : (p[f/10]>>(3*(f%10)))&7;
  }
  uint32_t *rows[20] = {};
  int16_t *input = nullptr;
  float *real = nullptr, *imag = nullptr;
  void spectrum();
  void scoreFast(int t,int groups);
  void decodeFast(int phase,void (*receive)(const Report &));
  int fastLevel(int t,int f) { return (row(t)[f/8]>>(4*(f%8)))&15; }
  uint32_t *row(int i) { return rows[i / 16] + (i % 16) * stride; }
};
}
