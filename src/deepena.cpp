#include "ft.h"
#include "eibi.h"
#include "guide_languages.h"
#include "am_directory.h"
#include "deepena.h"
#include "console.h"
#include "radio_clock.h"
#include "dial.h"
#include "control_page.h"
#include "control_en.h"
#include "comms.h"
#include "logbook.h"
#include "constants.h"
#include <Preferences.h>
#include <esp_wifi.h>
#include <esp_timer.h>

namespace Deepena {
NetworkList networks = {};
static int first;
static bool loaded;
static char events[24][64];
static int cursor, used;

void event(const char *message, int number) {
  char *out = events[cursor];
  int len = snprintf(out, 64, "%8llu s  %s", esp_timer_get_time() / 1000000ULL, message);
  if (number >= 0 && len >= 0 && len < 64) snprintf(out + len, 64 - len, " %d", number);
  cursor = (cursor + 1) % 24;
  if (used < 24) ++used;
}

bool store(const NetworkList &next) {
  Preferences prefs;
  if (!next.valid() || !prefs.begin("deepena", false)) return false;
  bool ok = prefs.putBytes("wifi-v1", &next, sizeof(next)) == sizeof(next);
  prefs.end();
  if (ok) {
    networks = next;
    first = 0;
  }
  event(ok ? "Profiles saved" : "NVS write failed");
  return ok;
}

// Called after the Wi-Fi driver starts, including on entry to the setup AP.
// Only explicit edits write NVS. Retry attempts use RAM.
void initNetworks() {
  WiFi.setAutoReconnect(false);
  if (esp_wifi_set_storage(WIFI_STORAGE_RAM) != ESP_OK) event("WiFi RAM storage failed");
  if (loaded) return;
  loaded = true;
  Preferences prefs;
  if (prefs.begin("deepena", true)) {
    if (prefs.isKey("wifi-v1")) {
      if (prefs.getBytes("wifi-v1", &networks, sizeof(networks)) != sizeof(networks) || !networks.valid()) {
        networks = {};
        event("Invalid profile list");
      }
      prefs.end();
      return;
    }
    prefs.end();
  }
  wifi_config_t old = {};
  if (esp_wifi_get_config(WIFI_IF_STA, &old) == ESP_OK && old.sta.ssid[0]) {
    NetworkProfile p = {};
    memcpy(p.ssid, old.sta.ssid, sizeof(old.sta.ssid));
    memcpy(p.password, old.sta.password, sizeof(old.sta.password));
    p.fixed = wifiStaticIP;
    p.ip = wifiIP;
    p.gateway = wifiGateway;
    p.mask = wifiSubnet;
    networks.save(p);
    store(networks);
  }
}

void connect(int attempt) {
  int current = networks.candidate(first, attempt);
  if (current < 0) return;
  const NetworkProfile &p = networks.items[current];
  WiFi.disconnect(false, false);
  IPAddress zero((uint32_t)0);
  bool ok = p.fixed ? WiFi.config(IPAddress(p.ip), IPAddress(p.gateway), IPAddress(p.mask), IPAddress(p.gateway))
                    : WiFi.config(zero, zero, zero);
  if (!ok) {
    event("IP configuration failed", current + 1);
    return;
  }
  event("Connecting to profile", current + 1);
  WiFi.begin(p.ssid, p.password);
}

void connected() {
  int index = networks.find(WiFi.SSID().c_str());
  if (index >= 0) first = index;
  event("Connected to profile", index + 1);
}

String escape(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  s.replace("'", "&#39;");
  s.replace("\"", "&quot;");
  return s;
}

static String token,webPassword;
static char pin[9];
#include "web_session.h"
static void rotateToken() {
  invalidateSessions();
  token="";
  for (int i=0;i<4;i++) token += String(esp_random(),HEX);
}
const char *debugPin() {
  if (!pin[0]) snprintf(pin, sizeof(pin), "%08lu", (unsigned long)(esp_random() % 100000000));
  return pin;
}
bool passwordSaved() {
  static bool checked;
  if (!checked) {
    Preferences prefs;
    if (prefs.begin("deepena",true)) {
      webPassword=prefs.getString("http-pass","");
      prefs.end();
      checked=true;
    }
  }
  return webPassword.length()>0;
}
static bool setPassword(const String &value) {
  if (value.length()<8 || value.length()>63) return false;
  for (unsigned i=0;i<value.length();i++) if (value[i]<32 || value[i]>126) return false;
  Preferences prefs;
  if (!prefs.begin("deepena",false)) return false;
  bool saved=prefs.putString("http-pass",value)==value.length();
  prefs.end();
  if (saved) {
    webPassword=value;
    rotateToken();
  }
  return saved;
}
bool resetPassword() {
  Preferences prefs;
  if (!prefs.begin("deepena",false)) return false;
  bool ok=prefs.remove("http-pass");
  prefs.end();
  if (ok) {
    webPassword="";
    pin[0]=0;
    rotateToken();
  }
  return ok;
}

static bool allowed() {
  webserver.sendHeader("Cache-Control", "no-store");
  if(currentSession()) return true;
  if (webserver.authenticate("deepena", passwordSaved() ? webPassword.c_str() : debugPin())) return true;
  if(cookie("dpSession=").length()) {
    webserver.send(403,"text/plain; charset=utf-8",webEnglish()?"Session expired":"Sesja wygasła");
    return false;
  }
  challengeOpen=false;
  webserver.requestAuthentication(DIGEST_AUTH, "Deepena");
  return false;
}

static bool panelAccess() {
  if(!webserver.header("Authorization").length() && !currentSession()) {
    webserver.sendHeader("Location","/");
    webserver.send(303,"text/plain","");
    return false;
  }
  return allowed();
}
static void report() {
  if (!allowed()) return;
  String s;
  if (!s.reserve(2304)) return webserver.send(503, "text/plain; charset=utf-8", webEnglish()?"Low memory":"Brak pamięci");
  s = "Deepena " DEEPENA_VERSION " / PE5PVB " VERSION "\n";
  s += String("Reset: ") + resetReasonText + "\nUptime (s): " + String((uint32_t)(esp_timer_get_time()/1000000ULL));
  s += "\nHeap (free/min/largest): " + String(ESP.getFreeHeap()) + "/" + String(ESP.getMinFreeHeap()) + "/" + String(ESP.getMaxAllocHeap());
  s += "\nWi-Fi (dBm): " + String(WiFi.RSSI()) + "   Drops: " + String(wifiDisconnects);
  s += "\nActive profile: " + String(first + 1);
  s += "\nProfiles: " + String(networks.count) + "   NTP: " + String(NTPupdated ? "OK" : "-");
  time_t now=time(nullptr);
  s+="\nClock: "+RadioClock::stamp(now,false)+" UTC / "+RadioClock::stamp(now,true)+" LOC  "+RadioClock::source;
  char digits[16];
  formatDial(digits,Console::dial());
  s += "\nBand ID: " + String(band) + "   Dial (MHz): " + digits;
  if (band<BAND_GAP) s += "\nPI: " + Console::piCode() + "   RDS groups: " + radio.processed_rdsblocks;
  s += "\nMode: ";
  if (band < BAND_GAP) s += "FM";
  else {
    byte mode = band == BAND_AIR ? radio.demodAIR : band == BAND_SW ? radio.demod : radio.demodLM;
    s += mode <= DEMOD_FT2 ? DemodNames[mode] : "?";
  }
  s += "\nSignal (raw): " + String(SStatus) + "   XDR TCP/USB: " + String(XDRGTKTCP) + "/" + String(XDRGTKUSB);
  s += "\n\nEvents (uptime)\n";
  for (int i = used; i; --i) {
    s += events[(cursor + 24 - i) % 24];
    s += '\n';
  }
  if(!webEnglish()) {
    s.replace("Reset: ","Restart: ");
    s.replace("Uptime (s)","Czas pracy (s)");
    s.replace("Heap (free/min/largest)","RAM (wolna/min/największy blok)");
    s.replace("Drops:","Rozłączenia:");
    s.replace("Active profile:","Aktywny profil:");
    s.replace("Profiles:","Profile:");
    s.replace("Clock:","Zegar:");
    s.replace("Band ID:","Nr pasma:");
    s.replace("Dial (MHz)","Częstotliwość (MHz)");
    s.replace("RDS groups:","Grupy RDS:");
    s.replace("Mode:","Emisja:");
    s.replace("Signal (raw)","Sygnał (surowy)");
    s.replace("Events (uptime)","Zdarzenia (czas pracy)");
    s.replace("No Wi-Fi profiles","Brak profili Wi-Fi");
    s.replace("Services stopped","Zatrzymano usługi");
    s.replace("Timeout, status","Limit czasu, stan");
    s.replace("Invalid profile list","Błędna lista profili");
    s.replace("IP configuration failed","Błąd konfiguracji IP");
    s.replace("Connecting to profile","Łączenie z profilem");
    s.replace("Connected to profile","Połączono z profilem");
    s.replace("Profiles saved","Zapisano profile");
    s.replace("NVS write failed","Błąd zapisu NVS");
    s.replace("WiFi RAM storage failed","Błąd Wi-Fi w RAM");
    s.replace("NTP synchronized","Synchronizacja NTP");
    s.replace("NTP failed","Błąd NTP");
    s.replace("TEF I2C offline","Brak TEF I2C");
    s.replace("TEF I2C online","Połączono z TEF I2C");
    s.replace("Band ","Pasmo ");
  }
  webserver.send(200, "text/plain; charset=utf-8", s);
}

static const char dashboard[] PROGMEM = R"HTML(<!doctype html><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>Deepena · Diagnostics</title>
<style>body{background:#101820;color:#eef6ff;font:16px system-ui;margin:5% auto;padding:0 16px;max-width:680px}h1,a{color:#66e5c4}pre{overflow-wrap:anywhere;padding:16px;background:#1a2934;white-space:pre-wrap;line-height:1.55}button{padding:8px 16px;margin-right:12px}</style>
<h1>Deepena · DP-666</h1><a href="/">Radio</a> <button id=p>Pause</button><a id="download" href="/debug/report" download="deepena.txt">Download report</a>
<p id=statusline></p><pre id=output></pre><script>
const p=document.getElementById('p'),output=document.getElementById('output'),statusline=document.getElementById('statusline');
const pl=typeof document.cookie==='string'&&document.cookie.split(';').some(c=>c.trim()==='dpLang=pl');
if(document.documentElement)document.documentElement.lang=pl?'pl':'en';
if(pl){
  document.title='Deepena · Diagnostyka';
  p.textContent='Wstrzymaj';
  document.getElementById('download').textContent='Pobierz raport';
}
let paused=false;
p.onclick=()=>{paused=!paused;p.textContent=paused?(pl?'Wznów':'Resume'):(pl?'Wstrzymaj':'Pause')};
async function tick(){
 if(!paused)try{const r=await fetch('/debug/report',{cache:'no-store'});
 if(r.status===403){location.replace("/");return}
 if(!r.ok)throw Error();output.textContent=await r.text();statusline.textContent=(pl?'Aktualizacja ':'Updated ')+new Date().toLocaleTimeString()}
 catch(e){statusline.textContent=pl?'Brak połączenia · ponawiam':'Offline · retrying'}
 setTimeout(tick,2500)
}tick()</script>)HTML";

static void sendState(int status) {
  String json = Console::state(webserver.arg("rev"));
  json.remove(json.length()-1);
  if(webserver.arg("mpx")=="1") json+=",\"mpx\":"+Console::mpxData();
  json += ",\"token\":\"" + token + "\"}";
  if(webserver.arg("ftRev")==String(FT::revision)) {
    webserver.send(status,"application/json",json);
    return;
  }
  json.remove(json.length()-1);
  json+=",\"spots\":[";
  webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
  webserver.send(status,"application/json",json);
  for(int i=0;i<FT::count;i+=8)
    webserver.sendContent(Console::spotBatch(i,min(int(FT::count),i+8)));
  webserver.sendContent("]}");
  webserver.sendContent("");
}

static void control() {
  if (!allowed()) return;
  if (!token.length() || webserver.arg("token") != token) {
    webserver.send(403, "text/plain", "Reload");
    return;
  }
  String value = webserver.arg("value");
  char *end;
  long number = strtol(value.c_str(), &end, 10);
  if (!value.length() || value.length()>7 || end!=value.c_str()+value.length()) {
    webserver.send(400, "text/plain", "Invalid value");
    return;
  }
  String action=webserver.arg("action");
  if (action=="reporter") {
    bool ok=!Console::remoteBusy() && (number==0 || number==1) &&
      FT::configure(webserver.arg("call"),webserver.arg("grid"),number);
    sendState(ok?200:409);
    return;
  }
  if (action=="password") {
    bool saved=!Console::remoteBusy() && setPassword(webserver.arg("password"));
    sendState(saved ? 200 : 409);
    return;
  }
  bool ok=action.startsWith("mem") ?
    Console::remoteStation(action,number,webserver.arg("name"),webserver.arg("rev")) :
    !Console::remoteBusy() && Console::command(action,number);
  sendState(ok ? 200 : 409);
}

static void probeIQ(){
  if(!allowed())return;
  if(!token.length() || webserver.arg("token")!=token){webserver.send(403,"text/plain","Reload");return;}
  const bool dsp=webserver.arg("dsp")=="1";
  if(!Console::iqReady(dsp)){webserver.send(409,"text/plain","I/Q unavailable");return;}
  const bool fast=webserver.arg("fast")=="1";
  auto *block=new(std::nothrow) IqProbe::Capture;
  if(!block){webserver.send(503,"text/plain","RAM");return;}
  const uint32_t dial=Console::dial();
  unsigned nominal=0;
  const auto status=dsp?radio.burstIQ(block->data,true,nominal):radio.probeIQ(*block,fast);
  webserver.sendHeader("Cache-Control","no-store");
  if(status!=IqProbe::OK){
    delete block;
    event("IQ error",int(status));
    webserver.send(502,"text/plain",IqProbe::reason(status));
    return;
  }
  if(!dsp)event("IQ pairs/s",block->rate());
  String info;
  if(!dsp)info=String("V")+block->tef+" / "+(fast?1000:400)+" kHz I2C / "+block->rate()+" S/s / max dt "+block->maxGap+" us";
  else info=String("V102 DSP / ")+IqProbe::burstCount+" / nominal "+nominal+" S/s";
  webserver.sendHeader("X-IQ",info);
  webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
  webserver.send(200,"text/csv","dial_hz,t_us,amplitude_u16,phase_u16,i_est,q_est\n");
  String chunk;
  chunk.reserve(860);
  unsigned n=0;
  for(const auto &v:block->data){
    if(dsp && n==IqProbe::burstCount)break;
    chunk+=String(dial)+","+v.us+","+v.amplitude+","+v.phase+","+v.i()+","+v.q()+"\n";
    if(++n%16==0){webserver.sendContent(chunk);chunk="";}
  }
  delete block;
  if(chunk.length())webserver.sendContent(chunk);
  webserver.sendContent("");
}

static void updateSchedule() {
  if(!allowed()) return;
  if(!token.length() || webserver.arg("token")!=token) {webserver.send(403,"text/plain","Reload");return;}
  if(Console::remoteBusy() || FTActive()) {webserver.send(409,"text/plain","Busy");return;}
  webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
  webserver.send(200,"text/plain","");
  bool ok=UpdateSchedule([](byte percent) {
    webserver.sendContent(String(percent)+"\n");
  });
  webserver.sendContent(ok?String("OK\n"):"ERROR "+EibiErrorDetail()+"\n");
  webserver.sendContent("");
}

void routes() {
  sessionRoutes();
  rotateToken();
  webserver.on("/api/iq",HTTP_POST,probeIQ);
  webserver.on("/api/schedule",HTTP_POST,updateSchedule);
  webserver.on("/logbook", HTTP_GET, [](){ if (panelAccess()) handleRoot(); });
  webserver.on("/downloadCSV", HTTP_GET, [](){ if (allowed()) handleDownloadCSV(); });
  webserver.on("/", HTTP_GET, [](){
    webserver.sendHeader("Cache-Control","no-store");
    webserver.sendHeader("X-Frame-Options","DENY");
    if(webserver.hasArg("lang")) {
      webserver.sendHeader("Set-Cookie",String("dpLang=")+(webserver.arg("lang")=="pl"?"pl":"en")+"; Path=/; Max-Age=31536000; SameSite=Lax");
      webserver.sendHeader("Location","/");
      return webserver.send(303,"text/plain","");
    }
    if(!currentSession()) return webserver.send_P(200,"text/html; charset=utf-8",loginPage);
    webserver.send_P(200,"text/html; charset=utf-8",webEnglish()?controlPageEN:controlPage);
  });
  webserver.on("/api/eibi", HTTP_GET, [](){
    if(!allowed()) return;
    auto file=SPIFFS.open("/eibi.bin","r");
    if(!file || !EibiAvailable()) { webserver.send(404,"text/plain","No schedule"); return; }
    webserver.sendHeader("Cache-Control","no-store");
    webserver.streamFile(file,"application/octet-stream");
  });
  webserver.on("/api/am", HTTP_GET, [](){
    if(!allowed()) return;
    webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
    webserver.send(200,"text/plain; charset=utf-8","");
    String chunk;
    chunk.reserve(1280);
    for(unsigned i=0;i<AMDirectory::size;i++) {
      auto &tx=AMDirectory::stations[i];
      chunk+=String(tx.khz)+"\t"+tx.name+"\t"+tx.site+"\t"+tx.language+"\n";
      if(chunk.length()>1024) { webserver.sendContent(chunk); chunk=""; }
    }
    if(chunk.length()) webserver.sendContent(chunk);
    webserver.sendContent("");
  });
  webserver.on("/api/languages", HTTP_GET, [](){
    if(!allowed()) return;
    webserver.setContentLength(CONTENT_LENGTH_UNKNOWN);
    webserver.send(200,"text/plain; charset=utf-8","");
    String chunk;
    chunk.reserve(1152);
    for(auto &word:guideLanguages) {
      chunk+=word.code; chunk+='\t'; chunk+=word.name; chunk+='\n';
      if(chunk.length()>1024) { webserver.sendContent(chunk); chunk=""; }
    }
    if(chunk.length()) webserver.sendContent(chunk);
    webserver.sendContent("");
  });
  webserver.on("/api/state", HTTP_GET, [](){ if (allowed()) sendState(200); });
  webserver.on("/api/control", HTTP_POST, control);
  webserver.on("/debug", HTTP_GET, [](){
    if (panelAccess()) webserver.send_P(200, "text/html; charset=utf-8", dashboard);
  });
  webserver.on("/debug/report", HTTP_GET, report);
}
}
