#include "../src/guide_index.h"
#include "../src/schedule_merge.h"
#include <cassert>
#include <fstream>
#include <vector>
#include <string>
#include <iterator>

int main(int argc,char **argv) {
  assert(argc==2);
  std::ifstream input(argv[1],std::ios::binary);
  std::vector<uint8_t> db((std::istreambuf_iterator<char>(input)),{});
  EibiTrailer t;
  assert(db.size()>sizeof(t));
  memcpy(&t,db.data()+db.size()-sizeof(t),sizeof(t));
  assert(t.version==2 && t.counts[0]<=2048);
  const uint8_t *base=db.data()+t.tables[0];
  for(auto key:{"shannon","ShAnNoN","radio","unlikely-to-match-zzzza",""}) {
    uint8_t bits[256]={};
    Guide::Dictionary dict;
    unsigned reads=0;
    for(unsigned pos=2*t.counts[0];pos<t.tables[1]-t.tables[0];pos+=1024) {
      unsigned n=std::min(1024u,t.tables[1]-t.tables[0]-pos);
      dict.consume(base+pos,n,t.counts[0],bits,[&](const char *s){return Guide::contains(s,key);});
      ++reads;
    }
    assert(dict.id==t.counts[0]);
    Guide::Index index;
    assert(index.init(t.records));
    std::vector<unsigned> reference;
    for(unsigned i=0;i<t.records;++i) {
      uint16_t name,offset;
      memcpy(&name,&db[10*i+2],2);
      name&=2047;
      assert(name<t.counts[0]);
      memcpy(&offset,base+2*name,2);
      if(strcasestr((const char*)base+offset,key)) reference.push_back(i);
      if(bits[name/8]&(1u<<(name%8))) index.add(i);
    }
    assert(reference.size()==index.total);
    for(unsigned i=index.total;i>0;--i) assert(index.locate(i-1)==reference[i-1]);
    assert(index.locate(index.total)==t.records);
    printf("%s: %u rows, %u pages, %u dictionary reads\n",key,index.total,(index.total+4)/5,reads);
  }
}
