#include <cassert>
#include <cstring>
#include <string>
#include "../src/xdr_stream.h"
struct Stream {
  std::string in;
  int available(){return in.size();}
  int read(){int c=in[0];in.erase(0,1);return c;}
};
int main(){
  Xdr::Input tcp,usb;
  Stream a{"T88"},b{"\r\nx\r\nW236000\n"};
  assert(!tcp.read(a));
  assert(usb.read(b) && !strcmp(usb.line,"x"));
  a.in="000\r\n";
  assert(tcp.read(a) && !strcmp(tcp.line,"T88000"));
  assert(usb.read(b) && !strcmp(usb.line,"W236000"));
  a.in="12345678901234567T90000\nG11\n";
  assert(tcp.read(a) && !strcmp(tcp.line,"G11"));
  a.in="T1";
  assert(!tcp.read(a));
  tcp.reset();
  a.in="T64000\nT108000\n";
  assert(tcp.read(a)&&!strcmp(tcp.line,"T64000"));
  assert(tcp.read(a)&&!strcmp(tcp.line,"T108000"));
  char line[64];
  Xdr::status(line,'m',-112,22,10,56);
  assert(!strcmp(line,"Sm-0.4,2,1,56\n\n"));
  Xdr::status(line,'s',505,10,0,236);
  assert(!strcmp(line,"Ss61.3,1,0,236\n\n"));
  printf("o1,0\nG11\nOK\nT88000\nW236000\n%sP34DD\nR0428CCCD524100\n",line);
}
