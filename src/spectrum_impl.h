#pragma once
// Console, called from the main loop, never from the I2C sampling task.
static Spectrum::Range span;
static int cursor,point,zoom;
static int16_t levels[Spectrum::points];
static bool waiting;
static uint32_t started;
static DialResume::Position homeDial;
static byte homeFine;
static bool wide;
static void finishSweep() {
  if(!sweepActive) return;
  sweepActive=false;
  unsigned k=homeDial.hz/1000;
  if(band<BAND_GAP) radio.SetFreq(k/10,k%10);
  else if(FineActive()) radio.SetFreqFine(frequency_AM,homeFine);
  else if(homeDial.direct) radio.SetFreqAIR(frequency_AM,homeFine);
  else RetuneAM();
  doBW();
  radio.clearRDS(fullsearchrds);
  tuningtimer=aftimer=millis();
  if(!SQ && !muted && !XDRMute) radio.setUnMute();
  repaint=true;
}
static void beginSweep() {
  if(sweepActive || tunerLost || !available()) return;
  homeDial=currentDial();
  homeFine=radio.fine;
  sweepHz=dial();
  wide=FMTuned();
  int lo=Stations::lowKHz,hi=Stations::highKHz;
  if(band==BAND_LW) {lo=LWLowEdgeSet;hi=LWHighEdgeSet;}
  if(band==BAND_MW) {lo=MWLowEdgeSet;hi=MWHighEdgeSet;}
  if(band==BAND_SW) {lo=SWLowEdgeSet;hi=SWHighEdgeSet;}
  if(band==BAND_AIR) {lo=AIRLowEdgeSet;hi=AIRHighEdgeSet;}
  const int widths[]={1,5,10},fmWidths[]={10,50,100};
  span.set(homeDial.hz/1000,lo,hi,wide?fmWidths[zoom]:widths[zoom]);
  cursor=span.index(homeDial.hz/1000);
  for(auto &v:levels) v=INT16_MIN;
  sweepActive=true;
  CWDecode(); // Suspend tone/FT acquisition before moving the tuner.
  radio.setMute();
  if(wide) radio.setFMBandw(zoom?84:36);
  else radio.setAMBandw(3);
  point=0;
  waiting=false;
  repaint=true;
}
bool sweeping(){return sweepActive;}
void sweepTick() {
  if(!sweepActive) return;
  int k=span.at(point);
  if(!waiting) {
    if(wide) radio.SetFreq(k/10,k%10);
    else if(band==BAND_AIR) radio.SetFreqAIR(k);
    else radio.SetFreqAM(k,true);
    started=millis();
    waiting=true;
    return;
  }
  if(millis()-started<(wide?3u:11u)) return;
  int16_t db=0,offset;
  uint16_t a,b,bw,m;
  int8_t cn;
  bool ok=wide?radio.getStatus(db,a,b,offset,bw,m,cn):radio.getStatusAM(db,a,b,offset,bw,m,cn);
  if(ok) levels[point]=db;
  waiting=false;
  if(++point==Spectrum::points) finishSweep();
}
static void scopeAction(int button) {
  if(button==1) {finishSweep();back();return;}
  if(sweepActive) return;
  if(button==2 || button==3) {
    if(button==3) zoom=(zoom+1)%3;
    beginSweep();
  } else if(button==4) {
    int k=span.at(cursor);
    if(tuneKHz(k,band<BAND_GAP?BAND_GAP:band)) back();
  }
}
