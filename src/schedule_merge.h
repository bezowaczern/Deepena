#pragma once
#include "schedule_rules.h"
#include <ctype.h>
#include <stdio.h>
#include <strings.h>
#include <math.h>
#ifdef ESP32
#include <esp_heap_caps.h>
#endif

struct __attribute__((packed)) EibiRecord {    // 11 bytes
  uint16_t freq;        // kHz
  uint16_t name;        // low 11: station, high 5: calendar rule
  uint32_t packed;      // start minute (11 bits) | end minute << 11 (11 bits) | days << 22 (7 bits, bit 0 = Monday) | lang high bits << 29
  uint8_t itu;
  uint8_t lang;         // language table index, low 8 bits
  uint8_t tgt;
};

struct __attribute__((packed)) EibiTrailer {
  char magic[4];        // "EIBI"
  uint8_t version;
  uint8_t reserved;
  uint16_t counts[4];   // stations, itu, lang, target
  uint32_t records;
  uint32_t tables[4];   // file offset of each string table
  char season[8];       // "B26"
  char updated[16];     // "Dec 05, 2026"
};

enum { TBL_NAME, TBL_ITU, TBL_LANG, TBL_TGT };

static void copyField(const char *line, size_t len, size_t from, size_t to, char *out, size_t size) {
  out[0] = 0;
  if (from >= len) return;
  if (to > len) to = len;
  while (to > from && line[to - 1] == ' ') to--;
  while (from < to && line[from] == ' ') from++;
  size_t n = to - from;
  if (n > size - 1) n = size - 1;
  memcpy(out, line + from, n);
  out[n] = 0;
}

// Fold Latin-1 accented letters to ASCII so the display font can show every name.
static void foldLatin1(char *s) {
  static const char fold[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  for (; *s; s++) {
    uint8_t c = (uint8_t)*s;
    if (c >= 0xC0) *s = fold[c - 0xC0];
    else if (c >= 0x80) *s = '?';
  }
}

static int parseMinutes(const char *p) {
  for (int i = 0; i < 4; i++) if (!isdigit((unsigned char)p[i])) return -1;
  int h = (p[0] - '0') * 10 + (p[1] - '0');
  int m = (p[2] - '0') * 10 + (p[3] - '0');
  if (h > 24 || m > 59 || (h==24 && m)) return -1;
  return h * 60 + m;
}

// Days column: "", "Mo-Fr", "Sa,Su", "SaSu", "1-5", "246", "irr", "1.Sa", ... Unknown forms mean every day.
static uint8_t parseDays(const char *s) {
  static const char *names[7] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
  static const char *months[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  for (int i = 0; i < 12; i++) if (strstr(s, months[i])) return 0x7F;   // a date, not a weekday pattern
  uint8_t mask = 0;
  int last = -1;
  bool range = false;
  while (*s) {
    int day = -1;
    if (s[0] >= '1' && s[0] <= '7' && s[1] != '.') { day = s[0] - '1'; s++; }
    else if (s[0] >= '0' && s[0] <= '9') { s++; continue; }       // ordinal like "1.Sa" or a date
    else {
      for (int i = 0; i < 7; i++) if (strncmp(s, names[i], 2) == 0) { day = i; break; }
      if (day >= 0) s += 2;
      else { if (*s == '-' && last >= 0) range = true; s++; continue; }
    }
    if (range && last >= 0) {
      for (int d = last; ; d = (d + 1) % 7) { mask |= 1 << d; if (d == day) break; }
      range = false;
    } else mask |= 1 << day;
    last = day;
  }
  return mask ? mask : 0x7F;
}

#include "guide_languages.h"

namespace ScheduleMerge {
// Only aligned word accesses: internal instruction RAM can hold the dictionary
// while the TLS client uses the byte-addressable heap.
struct Table {
  uint32_t *pages[40]={};
  unsigned count=0,used=0,limit=0,capacity=0;
  bool init(unsigned entries,unsigned kb) {
    limit=entries;
    capacity=kb*1024;
    unsigned n=(entries+255)/256+kb;
    if(n>40) return false;
    for(unsigned i=0;i<n;++i) {
#ifdef ESP32
      pages[i]=(uint32_t*)heap_caps_malloc(1024,MALLOC_CAP_32BIT|MALLOC_CAP_EXEC);
#endif
      if(!pages[i]) pages[i]=(uint32_t*)malloc(1024);
      if(!pages[i]) return false;
      volatile uint32_t *p=pages[i];
      for(unsigned j=0;j<256;j++) p[j]=0;
    }
    return true;
  }
  Table()=default;
  Table(const Table &)=delete;
  Table &operator=(const Table &)=delete;
  ~Table() { for(auto p:pages) free(p); }
  volatile uint32_t &entry(unsigned i) { return pages[i/256][i%256]; }
  volatile uint32_t &wordAt(unsigned i) { return pages[(limit+255)/256+i/1024][(i%1024)/4]; }
  char get(unsigned i) {return char(wordAt(i)>>(8*(i%4)));}
  int add(const char *text) {
    unsigned len=strlen(text)+1;
    uint32_t tag=0;
    for(unsigned j=0;j<len;j++) tag=tag*31+uint8_t(text[j]);
    tag<<=16;
    for(unsigned i=0;i<count;i++) {
      uint32_t id=entry(i);
      if((id&0xffff0000)!=tag) continue;
      unsigned off=id&65535,j=0;
      while(j<len && get(off+j)==text[j]) ++j;
      if(j==len) return i;
    }
    if(count==limit || used+len>capacity) return -1;
    entry(count)=tag|used;
    for(unsigned j=0;j<len;j++,used++) wordAt(used)=wordAt(used)|uint32_t(uint8_t(text[j]))<<(8*(used%4));
    return count++;
  }
  template<class Output> bool write(Output &file,uint8_t *buf) {
    unsigned n=0;
    for(unsigned j=0;j<2*count+used;j++) {
      buf[n++]=j<2*count ? uint8_t((entry(j/2)+2*count)>>(8*(j%2))) : uint8_t(get(j-2*count));
      if(n==640) {
        if(file.write(buf,n)!=n) return false;
        n=0;
      }
    }
    return !n || file.write(buf,n)==n;
  }
};
struct Item {
  uint16_t freq;
  uint8_t mask,rule;
  int start,end;
  char name[64],lang[32],itu[8];
};
inline bool parse(char *s,bool aoki,Item &r) {
  size_t len=strlen(s);
  if(!len || !isdigit((unsigned char)s[0])) return false;
  float k=atof(s);
  if(!(k>=1 && k<32767)) return false;
  r.freq=uint16_t(k+.5f);
  char *time;
  if(aoki) {
    char *fields[6];
    for(auto &f:fields) {
      f=strsep(&s,";");
      if(!f) return false;
      while(*f==' ') ++f;
      size_t n=strlen(f);
      while(n && f[n-1]==' ') f[--n]=0;
    }
    time=fields[1];
    if(strlen(time)!=9 || strlen(fields[3])>=sizeof(r.itu) ||
       strlen(fields[4])>=sizeof(r.name) || strlen(fields[5])>=sizeof(r.lang)) return false;
    strcpy(r.itu,fields[3]); strcpy(r.name,fields[4]); strcpy(r.lang,fields[5]);
    // Convert Sunday-first NDXC digits into the Monday-first EiBi mask.
    r.mask=0; r.rule=0;
    for(char *p=fields[2];*p;p++) {
      if(*p=='.') continue;
      if(*p<'1'||*p>'7') return false;
      r.mask|=1<<((*p-'1'+6)%7);
    }
    if(!r.mask) r.mask=127;
    for(auto &l:guideLanguages) if(!strcasecmp(l.name,r.lang)) { strcpy(r.lang,l.code);break; }
  } else {
    if(len<36) return false;
    char days[8];
    copyField(s,len,24,30,days,sizeof(days));
    copyField(s,len,30,34,r.itu,sizeof(r.itu));
    copyField(s,len,34,57,r.name,sizeof(r.name));
    copyField(s,len,57,63,r.lang,sizeof(r.lang));
    foldLatin1(r.name);
    r.rule=ScheduleRules::calendar(days);
    r.mask=r.rule && r.rule<=12 ? atoi(days) : parseDays(days);
    time=s+14;
  }
  r.start=parseMinutes(time);r.end=parseMinutes(time+5);
  if(time[4]!='-' || r.start<0 || r.start>=1440 || r.end<0 || !r.name[0] || !r.mask) return false;
  if(!r.end) r.end=1440;
  return true;
}

struct Builder {
  Table tables[4];
  EibiTrailer trailer={};
  EibiRecord group[256];
  uint8_t buf[640];
  unsigned buffered=0,held=0;
  uint16_t last=0;
  bool init() {
    memcpy(trailer.magic,"EIBI",4);
    trailer.version=2;trailer.reserved=1;
    return tables[0].init(2048,32) && tables[1].init(255,1) && tables[2].init(1024,6);
  }
  // Resolve equivalent spellings only inside the same frequency/time/language.
  bool sameName(unsigned a,unsigned b) {
    if(a==b) return true;
    Table &t=tables[0];
    unsigned i=t.entry(a)&65535,j=t.entry(b)&65535;
    for(;;) {
      unsigned char x=t.get(i++),y=t.get(j++);
      while(x && !isalnum(x) && x<128) x=t.get(i++);
      while(y && !isalnum(y) && y<128) y=t.get(j++);
      if(toupper(x)!=toupper(y)) return false;
      if(!x) return true;
    }
  }
  template<class Output> bool flush(Output &file) {
    for(unsigned j=0;j<held;j++) {
      EibiRecord r=group[j];
      r.freq|=(r.tgt&1)<<15;
      r.packed|=uint32_t(r.tgt>>1)<<31;
      memcpy(buf+buffered,&r,10);
      buffered+=10;
      ++trailer.records;
      if(buffered==sizeof(buf)) {
        if(file.write(buf,buffered)!=buffered) return false;
        buffered=0;
      }
    }
    held=0;
    return true;
  }
  template<class Output> bool add(Output &file,const Item &r,unsigned source) {
    if(r.freq<last || (r.freq!=last && !flush(file))) return false;
    last=r.freq;
    int a=tables[0].add(r.name),b=tables[1].add(r.itu),c=tables[2].add(r.lang);
    if(a<0 || b<0 || c<0) return false;
    uint32_t w=r.start|(r.end<<11)|(uint32_t(r.mask)<<22)|(uint32_t(c>>8)<<29);
    for(unsigned i=0;i<held;i++) {
      auto &x=group[i];
      if(x.packed==w && x.itu==b && x.lang==(c&255) &&
         (x.name>>11)==r.rule && sameName(x.name&2047,a)) {
        x.tgt|=source;
        return true;
      }
    }
    if(held==256) return false;
    unsigned i=held++;
    while(i && int(group[i-1].packed&2047)>r.start) { group[i]=group[i-1];--i; }
    group[i]={r.freq,uint16_t(a|(r.rule<<11)),w,uint8_t(b),uint8_t(c),uint8_t(source)};
    return true;
  }
  template<class Output> bool finish(Output &file) {
    if(!flush(file) || (buffered && file.write(buf,buffered)!=buffered)) return false;
    for(unsigned i=0;i<4;i++) {
      trailer.tables[i]=file.position();
      trailer.counts[i]=tables[i].count;
      if(!tables[i].write(file,buf)) return false;
    }
    return file.write((uint8_t*)&trailer,sizeof(trailer))==sizeof(trailer);
  }
};
}

namespace ScheduleMerge {
// One lookahead on each feed, plus a small reordering window for EiBi.
struct Feed {
  Item items[4];
  unsigned n=0,parsed=0;
  bool done=false;
  template<class Source> bool fill(Source &source,bool aoki,EibiTrailer &info) {
    char line[192];
    while(!done && n<(aoki?1:4)) {
      int status=source.line(line,sizeof(line));
      if(status<0) return false;
      if(!status) { done=true; break; }
      if(!aoki && !isdigit((unsigned char)line[0])) {
        if(!strncmp(line,"BC ",3)) sscanf(line+3,"%7s",info.season);
        if(!strncmp(line,"Last update: ",13)) snprintf(info.updated,sizeof(info.updated),"%.15s",line+13);
        continue;
      }
      Item r{};
      if(!parse(line,aoki,r)) continue;
      unsigned i=n++;
      while(i && items[i-1].freq>r.freq) { items[i]=items[i-1];--i; }
      items[i]=r;
      ++parsed;
    }
    return true;
  }
  void pop() {
    --n;
    for(unsigned i=0;i<n;i++) items[i]=items[i+1];
  }
};
struct Merge {
  Builder output;
  Feed eibi,aoki;
  template<class Source> bool prime(Source &e,Source &a) {
    return output.init() && eibi.fill(e,false,output.trailer) && aoki.fill(a,true,output.trailer)
        && eibi.n && aoki.n && output.trailer.season[0];
  }
  template<class Source,class Output,class Progress>
  bool run(Source &e,Source &a,Output &file,Progress progress) {
    while(eibi.n || aoki.n) {
      bool fromA=!eibi.n || (aoki.n && aoki.items[0].freq<eibi.items[0].freq);
      Feed &in=fromA?aoki:eibi;
      if(!output.add(file,in.items[0],fromA?2:1)) return false;
      in.pop();
      if(!in.fill(fromA?a:e,fromA,output.trailer)) return false;
      progress();
    }
    return eibi.parsed>=100 && aoki.parsed>=100 && output.finish(file);
  }
};
}
