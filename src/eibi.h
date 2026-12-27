#ifndef EIBI_H
#define EIBI_H

// EiBi + Aoki schedule (http://www.eibispace.de/): downloaded over WiFi,
// stored compactly in SPIFFS and shown on the LW/MW/SW screen for the tuned frequency.

#include <Arduino.h>

bool EibiAvailable();                              // a schedule file is present
String EibiSeason();                               // e.g. "B26", "--" without a schedule
String EibiUpdated();                              // e.g. "Dec 05, 2026"
bool UpdateSchedule(void (*progress)(byte percent)); // blocking, both feeds
String EibiErrorDetail();                          // extra information for some failures
unsigned long EibiFreeBytes();                     // free space in SPIFFS
void EibiTune(uint16_t khz,bool synced);
String EibiName();
String EibiInfo();
namespace Guide {
struct Filter {
  String name,lang;
  int freq=0,band=0,minute=-1,day=0,weekday=-1;
};
struct Result { int freq; String label; };
extern Filter filter;
extern Result hits[5];
extern int count,page,pages;
extern bool scanning,directory;
extern String message;
void begin();
void showPage(int number);
void step();
void close();
}
#endif
