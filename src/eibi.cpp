#include "ui_language.h"
#include "eibi.h"
#include "am_directory.h"
namespace AMDirectory {
const Station stations[]={
#include "am_stations.inc"
};
const unsigned size=sizeof(stations)/sizeof(stations[0]);
}
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <memory>
#include "ndxc_ca.h"
#include <FS.h>
using fs::FS;
#include <SPIFFS.h>
#include <lwip/dns.h>

#include "schedule_merge.h"
#define EIBI_FILE "/eibi.bin"
#define EIBI_TEMP "/eibi.tmp"
#define EIBI_HOST "eibispace.de"
#define EIBI_PATH "/dx/eibi.txt"
#define EIBI_MAX_SHOWN 8          // stations kept for one frequency
#define EIBI_CYCLE_MS 4000        // time each station is shown when several are on air
#define EIBI_SETTLE_MS 300        // wait after a frequency change before looking it up

// File layout: records sorted by frequency, then four string tables, then the trailer.
// A string table is uint16_t offsets[count] followed by the zero terminated strings;
// the offsets are relative to the start of the table.

struct EibiEntry {      // one broadcast as shown on the screen
  char name[24];
  char itu[4];
  char lang[32];
  char tgt[4];
  uint16_t start;
  uint16_t end;
};

static bool eibiChecked = false;
static bool eibiPresent = false;
static String eibiSeason = "--";
static String eibiUpdated = "";
static bool eibiDirty = true;

static String eibiDetail = "";
String EibiErrorDetail() { return eibiDetail; }

unsigned long EibiFreeBytes() { return SPIFFS.totalBytes() - SPIFFS.usedBytes(); }

static inline uint16_t recStart(const EibiRecord &r) { return r.packed & 0x7FF; }
static inline uint16_t recEnd(const EibiRecord &r) { return (r.packed >> 11) & 0x7FF; }
static inline uint8_t recDays(const EibiRecord &r) { return (r.packed >> 22) & 0x7F; }
static inline uint16_t recLang(const EibiRecord &r) { return r.lang | ((r.packed >> 29) & 0x7) << 8; }

static bool readTrailer(fs::File &f, EibiTrailer &t) {
  if (f.size() < sizeof(EibiTrailer) + sizeof(EibiRecord)) return false;
  if (!f.seek(f.size() - sizeof(EibiTrailer))) return false;
  if (f.read((uint8_t*)&t, sizeof(t)) != sizeof(t)) return false;
  if (memcmp(t.magic,"EIBI",4) || (t.version!=1 && t.version!=2)) return false;
  unsigned size=t.version==2?10:11;
  uint32_t end=f.size()-sizeof(t);
  if(!t.records || t.records>end/size || t.tables[0]!=t.records*size ||
     t.counts[0]>2048 || t.counts[1]>255 || t.counts[2]>(t.version==2?1024:2048)) return false;
  for(int j=0;j<4;j++) {
    uint32_t stop=j==3?end:t.tables[j+1];
    if(stop>end || t.tables[j]>stop || 2u*t.counts[j]>stop-t.tables[j]) return false;
  }
  return true;
}

static void refreshStatus() {
  eibiChecked = true;
  eibiPresent = false;
  eibiSeason = "--";
  eibiUpdated = "";
  fs::File f = SPIFFS.open(EIBI_FILE, "r");
  if (!f) return;
  EibiTrailer t;
  if (readTrailer(f, t)) {
    eibiPresent = true;
    char season[9], updated[17];
    memcpy(season, t.season, 8); season[8] = 0;
    memcpy(updated, t.updated, 16); updated[16] = 0;
    eibiSeason = season[0] ? String(season) : String("?");
    eibiUpdated = String(updated);
  }
  f.close();
}

bool EibiAvailable() {
  if (!eibiChecked) refreshStatus();
  return eibiPresent;
}

String EibiSeason() {
  if (!eibiChecked) refreshStatus();
  return eibiSeason;
}

String EibiUpdated() {
  if (!eibiChecked) refreshStatus();
  return eibiUpdated;
}

static bool readString(fs::File &f, uint32_t table, uint16_t count, uint16_t index, char *out, size_t size) {
  out[0] = 0;
  if (index >= count) return false;
  uint16_t offset;
  if (!f.seek(table + index * 2) || f.read((uint8_t*)&offset, 2) != 2) return false;
  if (!f.seek(table + offset)) return false;
  size_t n = f.read((uint8_t*)out, size - 1);
  out[n] = 0;                                                       // the string itself ends at its own terminator
  return true;
}

// v2 omits the unused target index. The top frequency and language
// bits store source flags (EiBi 1, Aoki 2). Expand backwards in place.
static bool readRows(fs::File &f,const EibiTrailer &t,uint32_t index,EibiRecord *out,unsigned n=1) {
  unsigned size=t.version==2?10:11;
  auto bytes=reinterpret_cast<uint8_t*>(out);
  if((f.position()!=index*size && !f.seek(index*size)) || f.read(bytes,size*n)!=size*n) return false;
  if(t.version==2) while(n) {
    --n;
    auto &r=out[n];
    memmove(&r,bytes+size*n,size);
    r.tgt=(r.freq>>15)|((r.packed>>31)<<1);
    r.freq&=32767;
    r.packed&=0x7fffffff;
  }
  return true;
}

// Collect the stations on the given frequency that are on air now. Returns the count.
static byte lookup(uint16_t freq, int minute, int day, EibiEntry *out) {
  fs::File f = SPIFFS.open(EIBI_FILE, "r");
  if (!f) return 0;
  EibiTrailer t;
  if (!readTrailer(f, t) || t.records == 0) { f.close(); return 0; }

  uint32_t lo = 0, hi = t.records;                                  // first record with freq >= wanted
  EibiRecord r;
  while (lo < hi) {
    uint32_t mid = (lo + hi) / 2;
    if (!readRows(f,t,mid,&r)) { f.close(); return 0; }
    if (r.freq < freq) lo = mid + 1; else hi = mid;
  }

  byte count = 0;
  for (uint32_t i = lo; i < t.records && count < EIBI_MAX_SHOWN; i++) {
    if (!readRows(f,t,i,&r) || r.freq != freq) break;
    if(!ScheduleRules::matches(recStart(r),recEnd(r),recDays(r),r.name>>11,minute,day,-1,eibiSeason.c_str())) continue;
    EibiEntry &e = out[count];
    readString(f, t.tables[TBL_NAME], t.counts[TBL_NAME], r.name&2047, e.name, sizeof(e.name));
    readString(f, t.tables[TBL_ITU], t.counts[TBL_ITU], r.itu, e.itu, sizeof(e.itu));
    readString(f, t.tables[TBL_LANG], t.counts[TBL_LANG], recLang(r), e.lang, sizeof(e.lang));
    readString(f, t.tables[TBL_TGT], t.counts[TBL_TGT], r.tgt, e.tgt, sizeof(e.tgt));
    e.start = recStart(r);
    e.end = recEnd(r);
    count++;
  }
  f.close();
  return count;
}

static String twoDigits(int v) {
  String s = v < 10 ? "0" : "";
  s += v;
  return s;
}

static String timeWindow(uint16_t start, uint16_t end) {
  if (start == 0 && end >= 1440) return "24h";
  return twoDigits(start / 60) + twoDigits(start % 60) + "-" + twoDigits(end / 60) + twoDigits(end % 60);
}


static String stationName, stationInfo;
String EibiName() { return stationName; }
String EibiInfo() { return stationInfo; }

static String language(String code) {
  code.trim();
  if(code.length()>5) return code;
  int space=code.lastIndexOf(' ');
  if(space>=0) code=code.substring(space+1);
  int comma=code.indexOf(',');
  if(comma>0) return language(code.substring(0,comma))+" / "+language(code.substring(comma+1));
  for (auto &item:guideLanguages) if(code.equalsIgnoreCase(item.code)) return item.name;
  return code.length()>3?code:String();
}

void EibiTune(uint16_t khz,bool synced) {
  static EibiEntry entries[EIBI_MAX_SHOWN];
  static uint16_t freq;
  static uint32_t changed,cycle;
  static int32_t minute=-2;
  static byte count,index;
  if(freq!=khz) {
    freq=khz;
    changed=millis();
    eibiDirty=true;
    stationName=stationInfo="";
  }
  if(!khz || millis()-changed<EIBI_SETTLE_MS) return;
  int32_t now=synced?time(nullptr)/60:-1;
  if(eibiDirty || now!=minute) {
    minute=now;
    count=EibiAvailable()?lookup(freq,now<0?-1:now%1440,now<0?0:now/1440,entries):0;
    index=0;
    eibiDirty=false;
  } else if(count>1 && millis()-cycle>=EIBI_CYCLE_MS) index=(index+1)%count;
  else return;
  cycle=millis();
  stationName=stationInfo="";
  if(!count) {
    // Don't identify one transmitter as the only station on a shared channel.
    for(unsigned i=0;i<AMDirectory::size;i++) {
      auto &tx=AMDirectory::stations[i];
      if(tx.khz>freq) break;
      if(tx.khz!=freq) continue;
      stationName=tx.name;
      stationInfo=tx.site;
      if(i+1<AMDirectory::size && AMDirectory::stations[i+1].khz==freq) stationInfo+=" + more";
      break;
    }
    return;
  }
  auto &e=entries[index];
  stationName=e.name;
  if(stationName=="BBC") stationName="BBC Radio";
  if(stationName.length()<4) stationName="Radio "+stationName;
  if(count>1) stationName+="  "+String(index+1)+"/"+count;
  stationInfo=language(e.lang);
  if(stationInfo.length()) stationInfo+="  ";
  stationInfo+=timeWindow(e.start,e.end)+" UTC";
}
// hostByName returns the lwIP error code on failure, which is not zero, so check the address itself.
static IPAddress lookupOnce(const char *name) {
  IPAddress ip(0, 0, 0, 0);
  for (byte attempt = 0; attempt < 3; attempt++) {
    ip = IPAddress(0, 0, 0, 0);
    WiFi.hostByName(name, ip);
    if (ip != IPAddress(0, 0, 0, 0)) break;
    delay(300);
  }
  return ip;
}

// A primary DNS server that answers with an error is never skipped by lwIP, so a failed lookup
// is repeated with the secondary server in first place.
static IPAddress resolveHost(const char *name) {
  IPAddress ip = lookupOnce(name);
  IPAddress secondary = WiFi.dnsIP(1);
  if (ip != IPAddress(0, 0, 0, 0) || secondary == IPAddress(0, 0, 0, 0) || secondary == WiFi.dnsIP(0)) return ip;

  const ip_addr_t *saved = dns_getserver(0);
  ip_addr_t savedCopy = *saved;
  ip_addr_t alt;
  IP_ADDR4(&alt, secondary[0], secondary[1], secondary[2], secondary[3]);
  dns_setserver(0, &alt);
  ip = lookupOnce(name);
  dns_setserver(0, &savedCopy);
  return ip;
}

static bool readHttpLine(WiFiClient &client, char *buf, size_t size, unsigned long timeout) {
  size_t n = 0;
  unsigned long last = millis();
  while (millis() - last < timeout) {
    if (!client.available()) {
      if (!client.connected()) return false;
      delay(1);
      continue;
    }
    char c = client.read();
    last = millis();
    if (c == '\n') { buf[n] = 0; return true; }
    if (c != '\r' && n < size - 1) buf[n++] = c;
  }
  return false;
}

// Both publishers supply Content-Length for HTTP/1.0 identity transfers.
// Refuse incomplete or transformed bodies instead of publishing partial lists.
struct ScheduleStream {
  WiFiClient &client;
  uint8_t bytes[768];
  unsigned pos=0,used=0,total=0,received=0;
  bool failed=false;
  explicit ScheduleStream(WiFiClient &c):client(c){}
  bool open(const char *host,const char *path) {
    client.printf("GET %s HTTP/1.0\r\nHost: %s\r\nAccept-Encoding: identity\r\nUser-Agent: Deepena/ESP32\r\nConnection: close\r\n\r\n",path,host);
    char header[192];
    if(!readHttpLine(client,header,sizeof(header),12000) || strncmp(header,"HTTP/1.",7) || !strstr(header," 200 ")) return false;
    for(int i=0;i<80;i++) {
      if(!readHttpLine(client,header,sizeof(header),12000)) return false;
      if(!*header) return total>4096 && total<2500000;
      if(!strncasecmp(header,"Content-Length:",15)) total=strtoul(header+15,nullptr,10);
      if(!strncasecmp(header,"Transfer-Encoding:",18)) return false;
    }
    return false;
  }
  int line(char *s,size_t size) {
    size_t n=0;
    for(;;) {
      if(pos==used) {
        if(received==total) {s[n]=0;return n?1:0;}
        unsigned long at=millis();
        int avail;
        while((avail=client.available())<=0) {
          if(!client.connected() || millis()-at>15000) {failed=true;return -1;}
          delay(1);
        }
        int got=client.read(bytes,min(unsigned(sizeof(bytes)),min(unsigned(avail),total-received)));
        if(got<=0) {failed=true;return -1;}
        pos=0;used=got;received+=got;
      }
      char c=bytes[pos++];
      if(c=='\n') {s[n]=0;return 1;}
      if(c=='\r') continue;
      if(!c || n+1>=size) {failed=true;return -1;}
      s[n++]=c;
    }
  }
};

static bool validMerged() {
  auto f=SPIFFS.open(EIBI_TEMP,"r");
  EibiTrailer t;
  if(!f || !readTrailer(f,t) || t.version!=2 || t.records<100) return false;
  uint16_t last=0;
  unsigned sources=0;
  for(uint32_t i=0;i<t.records;i+=48) {
    EibiRecord rows[48];
    unsigned n=min(uint32_t(48),t.records-i);
    if(!readRows(f,t,i,rows,n)) return false;
    for(unsigned j=0;j<n;j++) {
      auto &r=rows[j];
      if(!r.freq || r.freq<last || !r.tgt || (r.name&2047)>=t.counts[0] ||
         (r.name>>11)>17 || recLang(r)>=t.counts[2] || r.itu>=t.counts[1] ||
         recStart(r)>=1440 || recEnd(r)>1440 || !recDays(r)) return false;
      last=r.freq;
      sources|=r.tgt;
    }
  }
  return sources==3;
}

static bool downloadBoth(void (*progress)(byte)) {
  if(WiFi.status()!=WL_CONNECTED) {eibiDetail="Wi-Fi offline";return false;}
  if(time(nullptr)<1704067200) {eibiDetail="Sync UTC (NTP/RDS)";return false;}
  progress(0);
  WiFiClientSecure secure;
  secure.setCACert(ndxcRoot);
  secure.setHandshakeTimeout(15);
  WiFiClient plain;
  eibiDetail="Aoki HTTPS / UTC";
  if(!secure.connect("ndxc.info",443,12000)) return false;
  eibiDetail="Low RAM";
  std::unique_ptr<ScheduleMerge::Merge> merge(new(std::nothrow) ScheduleMerge::Merge());
  std::unique_ptr<ScheduleStream> e(new(std::nothrow) ScheduleStream(plain));
  std::unique_ptr<ScheduleStream> a(new(std::nothrow) ScheduleStream(secure));
  if(!merge || !e || !a) return false;
  eibiDetail="EiBi HTTP";
  IPAddress host=resolveHost(EIBI_HOST);
  if(host==IPAddress(0,0,0,0) || !plain.connect(host,80,8000) || !e->open(EIBI_HOST,EIBI_PATH)) return false;
  eibiDetail="Aoki HTTP";
  if(!a->open("ndxc.info","/wordpress/wp-content/uploads/freqdb/sked.csv")) return false;
  progress(2);
  eibiDetail="Format / RAM";
  if(!merge->prime(*e,*a)) return false;
  eibiDetail="Low RAM";
  if(ESP.getFreeHeap()<16000) return false;
  // Keep the installed list until both feeds, the dictionary and storage
  // have been checked. Two full lists do not fit in the 256 KiB partition.
  eibiDetail="SPIFFS full";
  SPIFFS.remove(EIBI_TEMP);
  size_t need=200000,available=EibiFreeBytes();
  if(available<need) {
    auto old=SPIFFS.open(EIBI_FILE,"r");
    if(!old || available+old.size()<need) return false;
    old.close();
    if(!SPIFFS.remove(EIBI_FILE)) return false;
    eibiChecked=false;
    eibiDirty=true;
  }
  auto file=SPIFFS.open(EIBI_TEMP,"w");
  if(!file) return false;
  byte last=2;
  bool ok=merge->run(*e,*a,file,[&]() {
    byte pct=2+95*(e->received+a->received)/(e->total+a->total);
    if(pct!=last) {last=pct;progress(pct);delay(1);}
  });
  file.close();
  plain.stop(); secure.stop();
  if(!ok) {
    eibiDetail=e->failed?"EiBi incomplete":a->failed?"Aoki incomplete":"Merge / SPIFFS";
    return false;
  }
  merge.reset();
  progress(98);
  eibiDetail="Invalid schedule";
  if(!validMerged()) return false;
  eibiDetail="SPIFFS rename";
  if(SPIFFS.exists(EIBI_FILE) && !SPIFFS.remove(EIBI_FILE)) return false;
  if(!SPIFFS.rename(EIBI_TEMP,EIBI_FILE)) return false;
  progress(100);
  eibiDetail="";
  return true;
}

bool UpdateSchedule(void (*progress)(byte)) {
  bool ok=downloadBoth(progress);
  if(!ok && SPIFFS.exists(EIBI_TEMP)) SPIFFS.remove(EIBI_TEMP);
  refreshStatus();
  eibiDirty=true;
  return ok && eibiPresent;
}

// Scan a small chunk per UI iteration. Never load the station list into RAM.
#include "guide_index.h"
namespace Guide {
Filter filter;
Result hits[5];
int count,page,pages;
bool scanning,directory;
String message;
static fs::File file;
static EibiTrailer trailer;
static Index results;
static Dictionary dict;
static uint32_t cursor;
static byte matchName[256],matchLang[256];
static int table;
static bool loading;
static String nameKey,langKey;

void close() {
  file.close();
  results.bits.reset();
  count=page=pages=0;
  scanning=false;
}
static void fail(const char *reason) {
  close();
  message=reason;
}
void begin() {
  close();
  nameKey=filter.name; nameKey.trim();
  langKey=filter.lang; langKey.trim();
  if(!directory) {
    if(!EibiAvailable()) return fail(UI::tr("No EiBi - update","Pobierz EiBi + Aoki"));
    file=SPIFFS.open(EIBI_FILE,"r");
    if(!file || !readTrailer(file,trailer)) return fail(UI::tr("Read error","Błąd odczytu"));
  }
  if(!results.init(directory?AMDirectory::size:trailer.records)) return fail(UI::tr("Low memory","Brak pamięci"));
  cursor=0;
  memset(matchName,0,sizeof(matchName));
  memset(matchLang,0,sizeof(matchLang));
  table=0;
  dict=Dictionary{};
  loading=false;
  message=UI::tr("Searching...","Szukanie...");
  scanning=true;
}

void showPage(int number) {
  if(number<0 || number>=pages) return;
  page=number;
  count=0;
  scanning=loading=true;
  message=UI::tr("Loading...","Wczytywanie...");
}
static void finish() {
  if(!results.total) return fail(UI::tr("No matches   0/0","Brak wyników   0/0"));
  pages=(results.total+4)/5;
  showPage(0);
}
static void loadHit() {
  uint32_t row=results.locate(page*5+count);
  if(row>=results.size) return fail(UI::tr("Index error","Błąd indeksu"));
  Result &hit=hits[count];
  if(directory) {
    auto &tx=AMDirectory::stations[row];
    hit={tx.khz,String(tx.khz)+" "+tx.name+" / "+tx.site};
  } else {
    EibiRecord r;
    char text[64];
    if(!readRows(file,trailer,row,&r) ||
       !readString(file,trailer.tables[0],trailer.counts[0],r.name&2047,text,sizeof(text))) return fail(UI::tr("Read error","Błąd odczytu"));
    String source=trailer.version==1?"E":r.tgt==3?"E+A":r.tgt==2?"A":"E";
    hit.freq=r.freq;
    hit.label=String(r.freq)+" "+source+" "+String(text);
    if(!readString(file,trailer.tables[2],trailer.counts[2],recLang(r),text,sizeof(text))) return fail(UI::tr("Read error","Błąd odczytu"));
    hit.label+=" "+timeWindow(recStart(r),recEnd(r))+" "+language(text);
  }
  if(++count==5 || page*5+count==results.total) {
    scanning=false;
    message=String(directory?"LW/MW  ":"EiBi+Aoki  ")+(page+1)+"/"+pages+" ("+results.total+")";
  }
}
static void scanTable() {
  const String &key=table==0?nameKey:langKey;
  if(key.length()) {
    byte *bits=table==0?matchName:matchLang;
    unsigned limit=trailer.counts[table];
    auto match=[&](const char *s) {
      return contains(s,key.c_str()) || (table==2 && contains(language(s).c_str(),key.c_str()));
    };
    if(trailer.version==1) {
      // Older files may use arbitrary offsets.
      char text[64];
      for(int n=0;n<8 && dict.id<limit;++n) {
        if(!readString(file,trailer.tables[table],limit,dict.id,text,sizeof(text))) return fail(UI::tr("Read error","Błąd odczytu"));
        dict.consume((byte*)text,strlen(text)+1,limit,bits,match);
      }
    } else if(limit) {
      if(!dict.id && !dict.used && !file.seek(trailer.tables[table]+2*limit)) return fail(UI::tr("Read error","Błąd odczytu"));
      uint32_t pos=file.position(),end=trailer.tables[table+1];
      if(pos>=end) return fail(UI::tr("Read error","Błąd odczytu"));
      byte buf[1024];
      unsigned n=min(uint32_t(table==0?sizeof(buf):128),end-pos);
      if(file.read(buf,n)!=n) return fail(UI::tr("Read error","Błąd odczytu"));
      dict.consume(buf,n,limit,bits,match);
    }
    if(dict.id<limit) return;
    if(!dict.any) return finish();
  }
  table+=2;
  dict=Dictionary{};
}
void step() {
  if(!scanning) return;
  if(loading) return loadHit();
  if(directory) {
    for(int j=0;j<48 && cursor<results.size;++j,++cursor) {
      auto &tx=AMDirectory::stations[cursor];
      if((filter.freq && filter.freq!=tx.khz) || (filter.band && filter.band!=(tx.khz<520?1:2))) continue;
      if(!contains(tx.name,nameKey.c_str()) && !contains(tx.site,nameKey.c_str())) continue;
      if(contains(tx.language,langKey.c_str())) results.add(cursor);
    }
  } else {
    if(table<4) return scanTable();
    EibiRecord rows[128];
    unsigned n=min(uint32_t(128),results.size-cursor);
    if(!readRows(file,trailer,cursor,rows,n)) return fail(UI::tr("Read error","Błąd odczytu"));
    for(unsigned j=0;j<n;++j,++cursor) {
      auto &r=rows[j];
      if(filter.freq && r.freq>filter.freq) return finish();
      int name=r.name&2047,lang=recLang(r);
      if(name>=trailer.counts[0] || lang>=trailer.counts[2]) continue;
      if(nameKey.length() && !(matchName[name/8]&(1<<(name%8)))) continue;
      if(langKey.length() && !(matchLang[lang/8]&(1<<(lang%8)))) continue;
      if((filter.freq && filter.freq!=r.freq) || (filter.band && filter.band!=(r.freq<520?1:r.freq<1800?2:3))) continue;
      if(ScheduleRules::matches(recStart(r),recEnd(r),recDays(r),r.name>>11,filter.minute,filter.day,filter.weekday,eibiSeason.c_str())) results.add(cursor);
    }
  }
  if(cursor==results.size) finish();
}
}
