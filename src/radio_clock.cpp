#include "radio_clock.h"
#include "rtc_rx8010.h"
#include <Preferences.h>
#include <sys/time.h>
#include <WiFi.h>
extern bool rtcset,NTPupdated,wifi;

namespace RadioClock {
int quarters=4,rule=ClockRules::Europe;
bool localCT=false;
const char *source="--";
static int broadcastOffset=INT32_MIN;
static bool requested,manualHold;
static uint32_t requestedAt;
void load(int base,bool dst) {
  quarters=base>=-48 && base<=56 ? base : 4;
  rule=dst ? ClockRules::Europe : ClockRules::Fixed;
  Preferences p;
  if (p.begin("deepena",true)) {
    int value=p.getInt("clock-v1",-1);
    if (value>=0 && value<840) {
      quarters=value%105-48;
      rule=value/105%4;
      localCT=value>=420;
    }
    p.end();
  }
}
bool configure(int q,int dst,bool local) {
  if (q< -48 || q>56 || dst<0 || dst>3) return false;
  Preferences p;
  if (!p.begin("deepena",false)) return false;
  bool ok=p.putInt("clock-v1",q+48+105*dst+(local ? 420 : 0))==sizeof(int);
  p.end();
  if (ok) { quarters=q; rule=dst; localCT=local; }
  return ok;
}
long offset(time_t utc) {
  return ClockRules::offset(utc,quarters*900,rule,broadcastOffset);
}
String zone() {
  char text[16];
  snprintf(text,sizeof text,"UTC%c%02d:%02d",quarters<0?'-':'+',abs(quarters)/4,abs(quarters)%4*15);
  return text;
}
String stamp(time_t utc,bool local) {
  if (!rtcset) return "--:--:--";
  if (local) utc+=offset(utc);
  struct tm d{};
  char text[12];
  if (!gmtime_r(&utc,&d)) return "--:--:--";
  strftime(text,sizeof text,"%H:%M:%S",&d);
  return text;
}
static void apply(time_t utc,uint32_t us,const char *name) {
  struct timeval tv{};
  tv.tv_sec=utc+us/1000000;
  tv.tv_usec=us%1000000;
  if (settimeofday(&tv,nullptr)!=0) return;
  rtcset=true;
  source=name;
  struct tm d{};
  time_t whole=tv.tv_sec;
  if (gmtime_r(&whole,&d)) rx8010_setTime(&d);
}
void network(time_t utc,uint32_t us) {
  manualHold=false;
  apply(utc,us,"NTP");
}
void manual(time_t utc) {
  manualHold=true;
  requested=false;
  apply(utc,0,"MAN");
}
void adjust(int ms) {
  if (!rtcset) return;
  timeval tv{};
  gettimeofday(&tv,nullptr);
  long us=tv.tv_usec+ms*1000;
  if (us<0) { tv.tv_sec--; us+=1000000; }
  manualHold=true;
  requested=false;
  apply(tv.tv_sec,us,"MAN");
}
void requestCT() { requested=true; requestedAt=millis(); }
bool waiting() {
  if (requested && millis()-requestedAt>185000) requested=false;
  return requested;
}
void receive(time_t ct,int seconds,uint32_t received) {
  uint32_t elapsed=millis()-received;
  if (elapsed>2000) return;
  broadcastOffset=seconds;
  if (!waiting() && (manualHold || (wifi && WiFi.status()==WL_CONNECTED && NTPupdated))) return;
  manualHold=false;
  ct=ClockRules::ctUtc(ct,seconds,localCT);
  apply(ct,elapsed*1000,"RDS");
  requested=false;
}
}
