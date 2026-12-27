#include "ft.h"
#include "deepena.h"
#include "psk_packet.h"
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <new>
extern bool rtcset;
namespace FT {
String call,grid;
static const char *names[]={"FT8","FT4","FT2"};
bool enabled;
unsigned revision;
static Spot logbook[capacity];
static History history;
const byte &count=history.count;
static ft::Receiver *rx;
static uint32_t dial, stamp, retry;
static int64_t utc;
static bool failed;
const Spot &get(int back) { return logbook[history.back(back)]; }
int Spot::kind() const {
  const char *s=strrchr(report.message,' ');
  if (!strncmp(report.message,"CQ ",3)) return 1;
  if (!s) return 0;
  if (!strcmp(s," RR73") || !strcmp(s," RRR")) return 2;
  return !strcmp(s," 73") ? 3 : 0;
}
String Spot::info() const {
  char buf[64];
  snprintf(buf,sizeof(buf),"%s %02u:%02u:%02u.%02u %+ddB %+.2fs %uHz",names[mode],
    utc/3600%24,utc/60%60,utc%60,hundredths,report.snr,report.dtMs/1000.,report.hz);
  return buf;
}
String Spot::geo() const {
  String label=ft::entity(report.sender);
  int km,az;
  if (ft::path(grid.c_str(),report.grid,km,az)) {
    String route=String(km)+" km";
    if (az>=0) route+=" "+String(az)+"°";
    label=route+"  "+label;
  }
  return label;
}
static bool callsign(const char *c) {
  bool digit=false,letter=false;
  int n=strlen(c);
  if (n<3 || n>13 || c[0]=='/' || c[n-1]=='/') return false;
  for (;*c;++c) {
    if (*c>='A' && *c<='Z') letter=true;
    else if (*c>='0' && *c<='9') digit=true;
    else if (*c!='/') return false;
  }
  return digit && letter;
}
struct Pending { char sender[14], locator[5]; uint32_t hz,when; ft::Mode mode; };
static Pending queue[32];
static byte queued;
static uint32_t lastSend;
bool configure(String c,String g,bool on) {
  double x,y;
  c.trim(); g.trim(); c.toUpperCase(); g.toUpperCase();
  if ((on || c.length()) && !callsign(c.c_str())) return false;
  if ((on || g.length()) && !ft::location(g.c_str(),x,y)) return false;
  Preferences p;
  if (!p.begin("ft8",false) || !p.putBool("on",false)) return false;
  enabled=false;
  queued=0;
  if (p.putString("call",c)!=c.length() || p.putString("grid",g)!=g.length() ||
      (on && !p.putBool("on",true))) return false;
  enabled=on; call=c; grid=g; ++revision;
  return true;
}
static void receive(const ft::Report &r) {
  uint32_t when=rx->slotTime()/1000000;
  Spot spot={r,when,dial,activeFTMode(),byte(rx->slotTime()/10000%100)};
  // Later reports often omit the grid. Reuse an explicit locator only
  // for the same unambiguous callsign on this band, for local display.
  if (!r.grid[0] && callsign(r.sender)) {
    for(int i=0;i<count;i++) {
      auto &prev=get(i).report;
      if(prev.grid[0] && !strcmp(prev.sender,r.sender)) {
        memcpy(spot.report.grid,prev.grid,sizeof(prev.grid));
        break;
      }
    }
  }
  logbook[history.push()]=spot;
  ++revision;
  double x,y;
  if (!enabled || queued>=32 || !callsign(r.sender) || call==r.sender ||
      !ft::location(r.grid,x,y)) return;
  for (int i=0;i<queued;i++) if (!strcmp(queue[i].sender,r.sender)) return;
  Pending &q=queue[queued++];
  strcpy(q.sender,r.sender); strcpy(q.locator,r.grid);
  q.hz=dial+r.hz; q.when=when; q.mode=spot.mode;
}
void poll(uint32_t hz) {
  if(history.tune(hz)) ++revision;
  static bool init;
  if (!init) {
    init=true;
    Preferences p;
    if (p.begin("ft8",true)) {
      call=p.getString("call",""); grid=p.getString("grid","");
      double x,y;
      enabled=p.getBool("on") && callsign(call.c_str()) && ft::location(grid.c_str(),x,y);
    }
  }
  if (!enabled || !queued || !rtcset || millis()-lastSend<300000 || WiFi.status()!=WL_CONNECTED) return;
  static WiFiUDP udp;
  static uint32_t session=esp_random(),seq;
  lastSend=millis();
  uint32_t now=time(nullptr);
  SpotPacket packet(now,seq,session,call.c_str(),grid.c_str(),"Deepena " DEEPENA_VERSION);
  int sent=0;
  for(int i=0;i<queued;i++) {
    auto &q=queue[i];
    if (now-q.when>600) continue;
    packet.add(q.sender,q.hz,q.locator,q.when,names[q.mode]);
    ++sent;
  }
  if (!sent) queued=0;
  else if (packet.finish() && udp.beginPacket("report.pskreporter.info",4739) &&
           udp.write(packet.data,packet.size)==packet.size && udp.endPacket()) {
    seq+=sent; queued=0;
  }
}
void stop() {
  delete rx; rx=nullptr; failed=false;
}
bool start(uint32_t hz) {
  if (!rtcset || tunerLost) { stop(); return false; }
  timeval tv;
  gettimeofday(&tv,nullptr);
  uint32_t t=micros();
  int64_t now=int64_t(tv.tv_sec)*1000000+tv.tv_usec;
  if (rx && (dial!=hz || llabs(now-utc-uint32_t(t-stamp))>100000)) stop();
  utc=now; stamp=t; dial=hz;
  if (!rx) {
    if (failed && millis()-retry<10000) return false;
    rx=new(std::nothrow) ft::Receiver(activeFTMode());
    if (!rx || !rx->ready()) {
      stop(); failed=true; retry=millis(); return false;
    }
  }
  return true;
}
void sample(uint32_t t,int16_t v) {
  if (rx) rx->sample(utc+int32_t(t-stamp),v,receive);
}
bool recent(uint32_t hz) {
  return rx && count && get(0).dial==hz && get(0).mode==activeFTMode() && uint32_t(time(nullptr))-get(0).utc<45;
}
String status(bool pl) {
  if (!rtcset) return "UTC? NTP / RDS";
  if (failed) return pl?"FT: brak RAM":"FT: low RAM";
  return String(names[activeFTMode()])+(rx && rx->lowMemory()?" L  ":"  ")+(rx?rx->rate():0)+(pl?" próbek/s":" samples/s");
}
}
