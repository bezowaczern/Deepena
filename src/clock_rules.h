#pragma once
#include <stdint.h>
#include <time.h>

namespace ClockRules {
enum Rule { Fixed, Europe, USA, Broadcast };
// EU changes at 01:00 UTC. US changes at 02:00 local (01:00 standard in November).
inline int offset(time_t utc,int base,int rule,int rds) {
  if (rule==Broadcast && rds!=INT32_MIN) return rds;
  if (rule==Fixed || rule==Broadcast) return base;
  time_t t=utc+(rule==USA ? base : 0);
  struct tm d{};
  if (!gmtime_r(&t,&d)) return base;
  int m=d.tm_mon+1, day=d.tm_mday, h=d.tm_hour;
  int firstSunday=1+(day+6-d.tm_wday)%7;
  int lastSunday=31-(d.tm_wday+31-day)%7;
  int start=rule==USA ? firstSunday+7 : lastSunday;
  int end=rule==USA ? firstSunday : lastSunday;
  int autumn=rule==USA ? 11 : 10;
  bool after=m>3 || (m==3 && (day>start || (day==start && h>=(rule==USA ? 2 : 1))));
  bool before=m<autumn || (m==autumn && (day<end || (day==end && h<1)));
  return base+(after && before ? 3600 : 0);
}
inline int64_t ctSeconds(uint32_t mjd,int h,int m) {
  if (mjd<60310 || h<0 || h>23 || m<0 || m>59) return 0;
  int64_t seconds=(int64_t(mjd)-40587)*86400+h*3600+m*60;
  return seconds<=INT32_MAX ? seconds : 0;
}
inline time_t manualUtc(int ymd,int hms) {
  int year=ymd/10000+2000, month=ymd/100%100, day=ymd%100;
  int h=hms/10000, m=hms/100%100, sec=hms%100;
  if (year<2024 || year>2037 || month<1 || month>12 || day<1 ||
      h>23 || m>59 || sec>59 || hms<0) return 0;
  const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
  int mjd=60310; // 2024-01-01
  for (int i=2024;i<year;i++) mjd+=365+(i%4==0);
  for (int i=1;i<=month;i++) {
    int length=days[i-1]+(i==2 && year%4==0);
    if (i<month) mjd+=length;
    else if (day>length) return 0;
  }
  return ctSeconds(mjd+day-1,h,m)+sec;
}
inline time_t ctUtc(time_t transmitted,int broadcastOffset,bool localCT) {
  return localCT ? transmitted-broadcastOffset : transmitted;
}
inline bool validPair(int64_t previous,int64_t current,uint32_t elapsed) {
  return previous && current==previous+60 && elapsed>=58000 && elapsed<=62000;
}
}
