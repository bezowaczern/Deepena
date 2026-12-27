#include "ft_receiver.h"
#include <math.h>
#include <string.h>

namespace ft {
bool location(const char *s, double &lat, double &lon) {
  size_t n = strlen(s);
  if (n != 4 && n != 6) return false;
  for (int i = 0; i < n; ++i) {
    if (i < 2 ? s[i] < 'A' || s[i] > 'R' :
        i < 4 ? s[i] < '0' || s[i] > '9' : s[i] < 'A' || s[i] > 'X') return false;
  }
  lon = -180 + 20 * (s[0] - 'A') + 2 * (s[2] - '0') + (n == 4 ? 1 : (s[4] - 'A' + .5) / 12);
  lat = -90 + 10 * (s[1] - 'A') + s[3] - '0' + (n == 4 ? .5 : (s[5] - 'A' + .5) / 24);
  return true;
}

bool path(const char *home, const char *grid, int &km, int &bearing) {
  double a, b, x, y;
  if (!location(home, a, x) || !location(grid, b, y)) return false;
  const double rad = 3.141592653589793 / 180;
  double dl = (y - x) * rad;
  a *= rad;
  b *= rad;
  double east = sin(dl) * cos(b);
  double north = cos(a) * sin(b) - sin(a) * cos(b) * cos(dl);
  double cross = hypot(east, north);
  km = lround(6371 * atan2(cross, sin(a) * sin(b) + cos(a) * cos(b) * cos(dl)));
  bearing = cross < 1e-10 ? -1 : (lround(atan2(east, north) / rad) + 360) % 360;
  return true;
}

#include "dxcc.inc"

// High 9 bits select a DXCC entity. Low 23 bits address a key in flash.
static const char *match(const char *key) {
  size_t lo=0,hi=sizeof(lookup)/sizeof(*lookup);
  while(lo<hi) {
    size_t mid=(lo+hi)/2;
    uint32_t v=lookup[mid];
    int cmp=strcmp(key,keys+(v&0x7fffff));
    if(!cmp) return countries[v>>23];
    if(cmp<0) hi=mid; else lo=mid+1;
  }
  return nullptr;
}

const char *entity(const char *call) {
  if(!call || !*call || strlen(call)>30) return "?";
  char key[32]="=";
  for(int i=0;call[i];i++) {
    char c=call[i];
    if(c>='a' && c<='z') c-=32;
    if(!(c>='A'&&c<='Z') && !(c>='0'&&c<='9') && c!='/') return "?";
    key[i+1]=c;
  }
  if(const char *exact=match(key)) return exact;
  char *base=key+1;
  if(char *slash=strrchr(base,'/')) {
    if(!strcmp(slash,"/MM") || !strcmp(slash,"/AM")) return "?";
    if(!strcmp(slash,"/P") || !strcmp(slash,"/M") || !strcmp(slash,"/R") || !strcmp(slash,"/QRP")) {
      *slash=0;
      if(const char *exact=match(key)) return exact;
    }
  }
  if(char *slash=strchr(base,'/')) {
    if(const char *specific=match(base)) return specific;
    if(slash-base>3 && slash[1] && !(slash[1]>='0' && slash[1]<='9' && !slash[2])) {
      if(const char *foreign=match(slash+1)) return foreign;
      return "?";
    }
  }
  for(size_t n=strlen(base);n;n--) {
    base[n]=0;
    if(const char *prefix=match(base)) return prefix;
  }
  return "?";
}
}
