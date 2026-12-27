#pragma once
#include <Arduino.h>
#include "ft_receiver.h"
#include "ft_panel.h"
bool FTActive();
ft::Mode activeFTMode();
extern bool tunerLost;
namespace FT {
struct Spot {
  ft::Report report;
  uint32_t utc, dial;
  ft::Mode mode;
  byte hundredths;
  int kind() const;
  String info() const;
  String geo() const;
};
extern const byte &count;
const Spot &get(int back);
String samplingStats(bool pl=false);
bool start(uint32_t hz);
bool recent(uint32_t hz);
void stop();
void sample(uint32_t stamp, int16_t value);
String status(bool pl=false);
bool configure(String call,String grid,bool enable);
void poll(uint32_t hz);
extern String call,grid;
extern bool enabled;
extern unsigned revision;
}
