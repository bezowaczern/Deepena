#pragma once
#include <stdint.h>
#include <stdio.h>

// PI 0000 is valid. Only the decoder's lock bit establishes confirmation.
inline void formatPI(char (&out)[5], bool synced, bool locked, uint16_t pi) {
  if (synced && locked) snprintf(out,sizeof(out),"%04X",unsigned(pi));
  else snprintf(out,sizeof(out),"----");
}

inline void formatGroup(char (&out)[4], unsigned index) {
  snprintf(out,sizeof(out),"%u%c",(index%32)/2,(index&1) ? 'B' : 'A');
}

inline bool validPty(bool sync, bool us, unsigned code) {
  return sync && code<32 && !(us && (code==27 || code==28));
}

inline const char *shortPty(bool sync, bool us, unsigned code) {
  static const char *const eu[] = {
    "None","News","Affairs","Info","Sport","Education","Drama","Culture",
    "Science","Varied","Pop","Rock","Easy","Light Cl.","Classical","Other",
    "Weather","Finance","Children","Social","Religion","Phone-In","Travel","Leisure",
    "Jazz","Country","National","Oldies","Folk","Doc","Test","Alarm"
  };
  static const char *const usa[] = {
    "None","News","Info","Sports","Talk","Rock","Classic R.","Adult Hits",
    "Soft Rock","Top 40","Country","Oldies","Soft","Nostalgia","Jazz","Classical",
    "R&B","Soft R&B","Language","Rel. Music","Rel. Talk","Personality","Public","College",
    "Sp. Talk","Sp. Music","Hip Hop","--","--","Weather","Test","Emergency"
  };
  return validPty(sync,us,code) ? (us ? usa : eu)[code] : "--";
}

// Frequencies are in 10 kHz units, matching the TEF668X decoder.
struct AfList {
  uint16_t freq[50];
  int count=0;
  void add(uint16_t f,uint16_t tuned) {
    if (!f || f==tuned || count>=50) return;
    int pos=0;
    while (pos<count && freq[pos]<f) ++pos;
    if (pos<count && freq[pos]==f) return;
    for (int j=count;j>pos;--j) freq[j]=freq[j-1];
    freq[pos]=f;
    ++count;
  }
};
