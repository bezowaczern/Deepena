#pragma once
#include "physical.h"
namespace Physical {
static Config cfg;
static Gate gate;
static Quadrature wheel;
static volatile int ticks;
static int potLevel;
static bool dirty;
static uint32_t changed;
static void mark() {dirty=true;changed=millis();}
static void save() {
  if(!dirty || millis()-changed<3000) return;
  Preferences p;
  if(p.begin("deepena",false)) {
    dirty=p.putBytes("panel-v1",&cfg,sizeof(cfg))!=sizeof(cfg);
    p.end();
  }
  changed=millis();
}
static void load() {
  cfg.flip=!!displayflip; cfg.invert=invertdisplay;
  cfg.direction=!!rotarymode;cfg.optical=optenc;
  cfg.touch=hardwaremodel==PORTABLE_TOUCH_ILI9341;
  Preferences p;
  if(p.begin("deepena",true)) {
    Config saved;
    if(p.getBytesLength("panel-v1")==sizeof(saved) &&
       p.getBytes("panel-v1",&saved,sizeof(saved))==sizeof(saved) && saved.valid()) cfg=saved;
    p.end();
  }
  // Recovery without touch or a working encoder push switch.
  if(ReadButton(BANDBUTTON)==LOW && ReadButton(BWBUTTON)==LOW) {
    cfg.knob=0; cfg.source=Menu; cfg.level=0; cfg.swap=0; cfg.touch=0;
    cfg.direction=cfg.optical=cfg.flip=cfg.invert=cfg.theme=0;
    mark();
    while(ReadButton(BANDBUTTON)==LOW || ReadButton(BWBUTTON)==LOW) delay(10);
  }
  if(cfg.flip!=!!displayflip) TouchCalData[4]^=6;
  displayflip=cfg.flip;invertdisplay=cfg.invert;
  rotarymode=cfg.direction;optenc=cfg.optical;
}
static void IRAM_ATTR turn() {
  ticks+=wheel.step((digitalRead(PIN_POT)<<1)|digitalRead(TOUCHIRQ));
}
static void inputs(bool initial=false) {
#ifndef ATTAKY
  if(!initial) {
    detachInterrupt(TOUCHIRQ);
    detachInterrupt(PIN_POT);
  }
  ticks=0;
  touch_detect=firstTouchHandled=false;
  if(cfg.source==Encoder) {
    pinMode(PIN_POT,INPUT);pinMode(TOUCHIRQ,INPUT);
    wheel.partial=0;wheel.old=(digitalRead(PIN_POT)<<1)|digitalRead(TOUCHIRQ);
    attachInterrupt(PIN_POT,turn,CHANGE);
    attachInterrupt(TOUCHIRQ,turn,CHANGE);
  } else if(cfg.touch) attachInterrupt(TOUCHIRQ,Touch_IRQ_Handler,CHANGE);
#endif
}
static int level() {return cfg.source==Pot?potLevel:cfg.level;}
static int threshold() {return localAutoSQ?-1000:cfg.threshold(level());}
static int pollWheel() {
  save();
  if(cfg.source==Pot) {
    static uint32_t stamp;
    if(millis()-stamp>=80) {
      stamp=millis();
      int raw=analogRead(PIN_POT);
      int next=constrain((raw-40)*100/4000,0,100);
      if(cfg.reverse) next=100-next;
      if(abs(next-potLevel)>=2 || next==0 || next==100) potLevel=next;
    }
  }
  noInterrupts();
  int n=ticks;ticks=0;
  interrupts();
  return cfg.reverse?-n:n;
}
}
