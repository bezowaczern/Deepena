#pragma once
#include <Arduino.h>
#include "clock_rules.h"
namespace RadioClock {
extern int quarters,rule;
extern bool localCT;
extern const char *source;
void load(int base,bool dst);
bool configure(int q,int dst,bool local);
long offset(time_t utc);
String stamp(time_t utc,bool local);
String zone();
void receive(time_t ct,int seconds,uint32_t received);
void network(time_t utc,uint32_t micros);
void requestCT();
void manual(time_t utc);
void adjust(int ms);
bool waiting();
}
