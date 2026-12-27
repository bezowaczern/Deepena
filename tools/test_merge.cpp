#include "../src/schedule_merge.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
struct Source {
  FILE *f;
  bool fail=false;
  int line(char *s,size_t size) {
    if(fail)return -1;
    if(!fgets(s,size,f))return 0;
    s[strcspn(s,"\r\n")]=0;
    return 1;
  }
};
struct Sink {
  FILE *f;
  size_t write(uint8_t *buf,size_t n){return fwrite(buf,1,n,f);}
  size_t position(){return ftell(f);}
};
int main(int argc,char **argv){
  using namespace ScheduleMerge;
  char row[]="225;0400-0500;23456;POL;Test;English;;;";
  Item a;
  assert(parse(row,true,a) && a.mask==31 && !strcmp(a.lang,"E"));
  char sunday[]="531;2300-0000;1;ROU;Test;Romanian;;;";
  Item b;
  assert(parse(sunday,true,b) && b.mask==64 && b.end==1440);
  Sink tmp{tmpfile()};
  Builder check;
  assert(check.init());
  assert(check.add(tmp,a,1) && check.add(tmp,a,2) && check.held==1 && check.group[0].tgt==3);
  a.start++;
  assert(check.add(tmp,a,2) && check.held==2);
  assert(check.add(tmp,b,2) && !check.add(tmp,a,1));
  fclose(tmp.f);
  if(argc==1) return 0;
  assert(argc==4);
  Source e{fopen(argv[1],"r")},s{fopen(argv[2],"r")};
  Sink o{fopen(argv[3],"wb")};
  assert(e.f && s.f && o.f);
  Merge merge;
  assert(merge.prime(e,s));
  assert(merge.run(e,s,o,[](){}));
  auto &t=merge.output.trailer;
  printf("%s %s: %u + %u -> %u rows (%zu bytes)\n",t.season,t.updated,merge.eibi.parsed,merge.aoki.parsed,t.records,o.position());
  fclose(e.f);fclose(s.f);fclose(o.f);
}
