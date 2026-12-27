#pragma once
#include <Arduino.h>
#include <ESP32Time.h>
#include "TEF668X.h"
extern ESP32Time rtc;
extern TEF6686 radio;
extern bool NTPupdated, rtcset, RDSstatus, RDSSPYTCP, RDSSPYUSB, XDRGTKTCP, XDRGTKUSB;
extern byte band, showrdserrors;
extern String RDSSPYRDS, XDRGTKRDS, XDRGTKRDSold;
void DataPrint(String text);
void TcpPrint(const String &text);
void readRds();
