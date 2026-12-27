#pragma once
#include <Arduino.h>

namespace Console {
void loadRegion();
void loadDial();
bool sweeping();
void sweepTick();
String mpxData();
void restoreDial();
void saveDialIfStable();
bool remoteBusy();
void poll();
bool editing();
void render();
uint32_t dial();
String piCode();
void stationsChanged();
void tunerChanged();
bool remoteStation(const String &action,long number,const String &name,const String &version);
String state(const String &version);
String spotBatch(int start,int end);
bool command(const String &action, long value);
extern bool muted;
}
