#pragma once
#include <Arduino.h>

#include "tone_sample.h"
#include "iq_probe.h"
namespace Console {
int waterTone();
int iqStreamMode();
unsigned panoramaHz();
void iqFrame(const IqProbe::Sample *data,IqProbe::Result result,bool control,unsigned fs);
void iqFailed();
void waterSample(ToneSample sample,bool mirror);
void resetWater(bool keepCompatible=false);
void loadRegion();
void loadDial();
bool sweeping();
void sweepTick();
String mpxData();
void restoreDial();
void saveDialIfStable();
bool remoteBusy();
bool iqReady(bool dsp=false);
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
