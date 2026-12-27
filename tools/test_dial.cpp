#include "../src/dial.h"
#include "../src/rds_view.h"
#include "../src/panel_logic.h"
#include "../src/smooth_fonts.h"
#include <cassert>
#include <cstring>

static void check(uint32_t hz, const char* expected) {
  char text[16];
  formatDial(text,hz);
  assert(!strcmp(text,expected));
}
static int width(const Smooth::Face &font,const char *s) {
  int result=0;
  while (*s) {
    int code=*s++;
    assert(code>=font.first && code<=font.last);
    result+=font.glyph[code-font.first].advance;
  }
  return result;
}
int main() {
  using namespace Panel;
  using Action=ButtonAction;
  ButtonPress press;
  for (int button=1;button<=3;button++) {
    assert(press.poll(button,100,true,true)==Action::None);
    assert(press.poll(0,899,true,true)==Action::Tap);
    assert(press.poll(button,1000,true,true)==Action::None);
    Action expected=button==1 ? Action::Stats : button==2 ? Action::Settings : Action::Step;
    assert(press.poll(button,1800,true,true)==expected);
    assert(press.poll(button,4000,button==3,true)==Action::None);
    assert(press.poll(0,4500,button==3,true)==Action::None);
  }
  press.poll(1,0,true,false);
  assert(press.poll(0,2500,true,false)==Action::Tap);
  press.poll(1,0,false,true);
  assert(press.poll(0,2500,false,true)==Action::Tap);
  press.poll(1,0,true,true);
  assert(press.poll(0,2800,true,true)==Action::Stats);
  press.poll(2,0,true,false);
  assert(press.poll(0,800,true,false)==Action::Settings);
  press.poll(3,UINT32_MAX-400,true,false);
  assert(press.poll(0,399,true,false)==Action::Step);
  press.poll(4,0,true,true);
  assert(press.poll(0,1000,true,true)==Action::Log);
  press.poll(2,0,true,true);
  assert(press.poll(0,19,true,true)==Action::None);
  assert(statsPages==7);
  assert(expand(9680,87500,108000,false)==96800);
  assert(expand(9680,1700,32766,false)==9680);
  assert(expand(703,65000,74000,false)==70300);
  assert(expand(11802,108000,327100,true)==118025);
  assert(expand(144174,108000,327100,true)==144174);
  assert(!expand(0,5,513,false) && !expand(999999,108000,327100,true));
  assert(visibleBand(BAND_OIRT)==BAND_FM);
  assert(scrollOffset(316,5000)==0 && scrollOffset(416,1799)==0);
  assert(scrollOffset(416,2150)==10 && scrollOffset(416,5300)==100);
  assert(scrollOffset(416,6900)==0);
  for (int i=1;i<nShort;i++) assert(shortcuts[i-1].khz<shortcuts[i].khz);
  for (int i=0;i<nShort+bandCount;i++) {
    Cell c=bandCell(i);
    assert(c.x+c.w<=320 && c.y+c.h<=202);
    int x=c.x+c.w/2,y=c.y+c.h/2;
    for (int j=0;j<nShort+bandCount;j++) assert(bandCell(j).contains(x,y)==(i==j));
  }
  for (int n=1;n<=50;n++) for (int i=0;i<n;i++) {
    Cell c=afCell(i,n);
    assert(c.x+c.w<=320 && c.y+c.h<=204 && width(Smooth::body,"107.90")<=c.w-4);
  }
  FilterOrder order;
  int fm[]={0,56,64,311,48,42,36,32,28};
  order.sort(0,9,[&](int i){return fm[i];});
  assert(order.id[0]==0 && order.id[1]==8);
  for (int i=1;i<9;i++) {
    assert(fm[order.id[i-1]]<fm[order.id[i]]);
    assert(order.index(order.id[i])==i);
  }
  int am[]={30,40,60,80,18,20,24,35,47,51,70,100,120,170};
  order.sort(1,14,[&](int i){return am[i-1];});
  assert(order.id[0]==5 && order.id[13]==14);
  for (int i=1;i<14;i++) assert(am[order.id[i-1]-1]<am[order.id[i]-1]);
  assert(width(Smooth::dial,"144.17400")<=264);
  assert(width(Smooth::body,"107.90 MHz")<=104);
  assert(width(Smooth::body,"Auto (311 kHz)")<=122);
  assert(width(Smooth::body,"Auto (311)")<=fmFilterCell(0,27).w-8);
  for (int i=0;i<22;i++) {
    Cell c=fmFilterCell(i,27);
    assert(c.x+c.w<=320 && c.y+c.h<=202);
    for (int j=0;j<22;j++) assert(fmFilterCell(j,27).contains(c.x+c.w/2,c.y+c.h/2)==(i==j));
  }
  assert(width(Smooth::body,"10000 kHz")<=96);
  assert(width(Smooth::body,"23:59:59 UTC")<=116);
  assert(width(Smooth::body,"23:59:59 LOC")<=116);
  assert(width(Smooth::body,"VFO B")<=61);
  for (int us=0;us<2;us++)
    for (int code=0;code<32;code++)
      assert(width(Smooth::body,shortPty(true,us,code))<=92);
  assert(!strcmp(shortPty(true,false,10),"Pop"));
  assert(!strcmp(shortPty(true,true,10),"Country"));
  assert(!strcmp(shortPty(true,true,27),"--"));
  assert(!strcmp(shortPty(true,false,32),"--"));
  assert(!strcmp(shortPty(false,false,1),"--"));
  AfList af{};
  af.add(0,9450);
  af.add(9450,9450);
  assert(!af.count);
  for (int i=8;i>0;i--) af.add(9500+i*10,9450);
  af.add(9520,9450);
  assert(af.count==8 && af.freq[0]==9510 && af.freq[7]==9580);
  for (int i=9;i<=51;i++) af.add(9500+i*10,9450);
  assert(af.count==50 && af.freq[49]==10000);
  char pi[5], group[4];
  formatPI(pi,true,true,0);
  assert(!strcmp(pi,"0000"));
  formatPI(pi,true,true,0xAF);
  assert(!strcmp(pi,"00AF"));
  formatPI(pi,false,true,0xAF);
  assert(!strcmp(pi,"----"));
  formatPI(pi,true,false,0xAF);
  assert(!strcmp(pi,"----"));
  formatGroup(group,0);
  assert(!strcmp(group,"0A"));
  formatGroup(group,31);
  assert(!strcmp(group,"15B"));
  check(carrierHz(5,0,false),"0.00500");
  check(carrierHz(225,1,false),"0.22501");
  check(carrierHz(1008,45,false),"1.00845");
  check(carrierHz(14074,0,false),"14.07400");
  check(carrierHz(14074,99,false),"14.07499");
  check(carrierHz(118008,0,true),"118.00830");
  check(carrierHz(118017,0,true),"118.01670");
  check(carrierHz(118017,0,false),"118.01700");
  check(carrierHz(144012,50,false),"144.01250");
  check(carrierHz(327100,0,false),"327.10000");
  for(int b=BAND_OIRT;b<=BAND_AIR;b++) {
    for(int m=0;m<=DEMOD_FT2;m++) {
      bool valid=(!isFTMode(m) || b==BAND_SW || b==BAND_AIR) && b>BAND_GAP && (m!=DEMOD_WFM || b==BAND_AIR);
      assert(supportsMode(b,m,true,true)==valid);
      bool needsTone=m==DEMOD_CW || m==DEMOD_RTTY || m==DEMOD_PSK || isFTMode(m);
      assert(supportsMode(b,m,false,false)==(valid && !needsTone && m!=DEMOD_SAM));
    }
    assert(!supportsMode(b,255,true,true));
  }
  assert(!supportsMode(255,DEMOD_USB,true,true));
}
