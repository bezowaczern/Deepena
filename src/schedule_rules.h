#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "clock_rules.h"
namespace ScheduleRules {
// 0: weekly mask, 1..12: month and day, 13..17: nth weekday.
inline int calendar(const char *s) {
  const char *months[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
  if(*s<'0' || *s>'9') return 0;
  if(s[1]=='.' && *s>='1' && *s<='5') return 12+*s-'0';
  for(int m=0;m<12;m++) if(strstr(s,months[m])) return m+1;
  return 0;
}
inline int lastDay(int year,int month) {
  int last=year*10000+month*100+31;
  return ClockRules::manualUtc(last,0)/86400;
}
inline bool inSeason(const char *season,int day) {
  if(!day || (season[0]!='A' && season[0]!='B')) return true;
  int year=atoi(season+1);
  if(year<24 || year>36) return true;
  int start=lastDay(year,season[0]=='A'?3:10);
  int end=season[0]=='A'?lastDay(year,10):lastDay(year+1,3);
  return day>=start-(start+4)%7 && day<end-(end+4)%7;
}
// UTC day is days since epoch, zero means any. Weekdays are Monday-first.
inline bool matches(int start,int end,int mask,int rule,int minute,int day,int weekday,const char *season) {
  if(day && weekday>=0 && (day+3)%7!=weekday) return false;
  bool overnight=start>end;
  if(minute>=0 && (overnight ? minute<start && minute>=end : minute<start || minute>=end)) return false;
  for(int prev=0;prev<=1;prev++) {
    if(prev && (!overnight || !end || (minute>=0 && minute>=end))) continue;
    if(!prev && overnight && minute>=0 && minute<start) continue;
    int d=day?day-prev:0;
    int wd=day?(d+3)%7:weekday<0?-1:(weekday+7-prev)%7;
    if(!inSeason(season,d)) continue;
    if(rule==0 || rule>12) {
      if(wd>=0 && !(mask&(1<<wd))) continue;
      if(!rule || !day) return true;
    }
    if(!day) return true;
    time_t time=d*86400LL;
    struct tm dt{};
    gmtime_r(&time,&dt);
    if(rule<=12 ? dt.tm_mon+1==rule && dt.tm_mday==mask : (dt.tm_mday-1)/7+13==rule) return true;
  }
  return false;
}
}
