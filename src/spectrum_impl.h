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
static int edgeLo,edgeHi;
static bool partial;
static unsigned failures;
static uint32_t passStart,passMs;
static int spacing(int index) {
  static const int fm[]={10,25,50,100,200,1,5};
  static const int narrow[]={1,2,3,5,10,20,50};
  static const int am[]={1,2,3,5,9,10,25,50,100};
  static const int nfm[]={1,5,10,15,20,25,50,100};
  const int *list=wide?fm:homeDial.mode==DEMOD_NFM?nfm:
    (homeDial.mode==DEMOD_AM || homeDial.mode==DEMOD_SAM)?am:narrow;
  int count=wide?7:list==nfm?8:list==am?9:7;
  return list[index%count];
}
static void startPass(){
  if(!sweepActive){
    sweepActive=true;
    CWDecode();
    radio.setMute();
  }
  if(wide)radio.setFMBandw(span.step>=25?84:36);
  else radio.setAMBandw(3);
  point=0;failures=0;
  waiting=false;
  passStart=millis();
}
static void windowAt(int centre,int selected,bool reuse){
  Spectrum::Range old=span;
  span.set(centre,edgeLo,edgeHi,spacing(zoom));
  cursor=span.index(selected);
  int shift=span.first-old.first;
  if(reuse && !shift && span.step==old.step)return;
  if(reuse && span.step==old.step && shift%span.step==0){
    int d=shift/span.step;
    for(int n=0;n<=span.last;n++){
      int i=d>0?n:span.last-n,j=i+d;
      levels[i]=j>=0 && j<=span.last?levels[j]:INT16_MIN;
    }
  }else for(auto &v:levels)v=INT16_MIN;
  resetWater();
  passMs=0;
  partial=reuse;
  startPass();
}
static void beginSweep() {
  if(sweepActive || tunerLost || !available()) return;
  homeDial=currentDial();
  homeFine=radio.fine;
  sweepHz=dial();
  wide=FMTuned();
  edgeLo=Stations::lowKHz;edgeHi=Stations::highKHz;
  if(band==BAND_LW) {edgeLo=LWLowEdgeSet;edgeHi=LWHighEdgeSet;}
  if(band==BAND_MW) {edgeLo=MWLowEdgeSet;edgeHi=MWHighEdgeSet;}
  if(band==BAND_SW) {edgeLo=SWLowEdgeSet;edgeHi=SWHighEdgeSet;}
  if(band==BAND_AIR) {edgeLo=AIRLowEdgeSet;edgeHi=AIRHighEdgeSet;}
  windowAt(sweepHz/1000,sweepHz/1000,false);
  repaint=true;
}
static void panScope(int delta){
  int selected=span.at(cursor+delta);
  if(selected<edgeLo)selected=edgeLo;
  if(selected>edgeHi)selected=edgeHi;
  if(cursor+delta<0 || cursor+delta>span.last)
    windowAt(span.at(span.last/2+(delta<0?-1:1)*(span.last/3)),selected,true);
  else cursor+=delta;
}
bool sweeping(){return sweepActive;}
void sweepTick() {
  if(!sweepActive)return;
  if(waiting){
    if(millis()-started<(wide?3u:11u))return;
    int16_t db=0,offset;
    uint16_t a,b,bw,m;
    int8_t cn;
    bool ok=wide?radio.getStatus(db,a,b,offset,bw,m,cn):radio.getStatusAM(db,a,b,offset,bw,m,cn);
    failures=ok?0:failures+1;
    if(failures>=10){finishSweep();return;}
    levels[point++]=ok?db:INT16_MIN;
    waiting=false;
  }
  // Panning retains the overlapping bins. A manual rescan refreshes all bins.
  while(partial && point<=span.last && levels[point]!=INT16_MIN)++point;
  if(point>span.last){
    passMs=millis()-passStart;
    finishSweep();
    return;
  }
  int k=span.at(point);
  if(wide)radio.SetFreq(k/10,k%10);
  else if(band==BAND_AIR){
    if(homeDial.mode==DEMOD_NFM)radio.SetFreqFine(k,0);
    else radio.SetFreqAIR(k,0);
  }
  else radio.SetFreqAM(k,true);
  started=millis();
  waiting=true;
}
static void scopeAction(int button) {
  if(button==1){finishSweep();back();return;}
  if(button==2){
    if(sweepActive){finishSweep();return;}
    for(auto &v:levels)v=INT16_MIN;
    partial=false;startPass();
  }else if(button==3){
    int k=span.at(cursor);
    for(int i=0;i<9;i++){++zoom;if(spacing(zoom)*150<=edgeHi-edgeLo)break;}
    windowAt(k,k,false);
  }else if(button==4){
    int k=span.at(cursor);
    finishSweep();
    if(tuneKHz(k,band<BAND_GAP?BAND_GAP:band))back();
  }else if(button==5){
    int best=-1;
    for(int i=0;i<=span.last;i++)if(levels[i]!=INT16_MIN && (best<0 || levels[i]>levels[best]))best=i;
    if(best>=0)cursor=best;
  }
}
