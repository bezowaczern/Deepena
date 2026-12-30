#pragma once
static uint32_t manualHz=0;
static Steps::List stepOptions(){return Steps::forMode(band,band<BAND_GAP?DEMOD_WFM:Demod());}
static int stepIndex(){return stepOptions().index(manualHz);}
static String stepName(int i) {
  uint32_t hz=stepOptions().hz[i];
  if(!hz)return "Auto";
  if(hz<1000)return String(hz)+" Hz";
  if(hz%1000)return String(hz/1000.f,1)+" kHz";
  if(hz>=1000000)return String(hz/1000000)+" MHz";
  return String(hz/1000)+" kHz";
}
static void chooseStep(int i) {
  if(i<0 || i>=stepOptions().count)return;
  manualHz=stepOptions().hz[i];
  bool wasDirect=AirHundredHz();
  stepsize=0;
  finestep=manualHz && (AirFineMode() || (band<BAND_GAP && manualHz<10000) || (SSBActive() && manualHz<100));
  if(!wasDirect && AirHundredHz())AirEnterFine();
  if(wasDirect && !AirHundredHz() && band==BAND_AIR && Demod()==DEMOD_AM)AirLeaveFine();
  if(!manualHz){
    if(SSBActive())radio.SetFreqFine(frequency_AM,radio.fine/10*10);
    RoundStep();
  }
  EEPROM.write(EE_BYTE_STEPSIZE,0);
  store=true;tuningtimer=millis();
}
static void moveDial(int delta) {
  if(!stepIndex()) {
    for(int n=min(abs(delta),12);n>0;--n) {if(delta>0)TuneUp();else TuneDown();}
    return;
  }
  int lo=Stations::lowKHz,hi=Stations::highKHz;
  if(band==BAND_LW){lo=LWLowEdgeSet;hi=LWHighEdgeSet;}
  if(band==BAND_MW){lo=MWLowEdgeSet;hi=MWHighEdgeSet;}
  if(band==BAND_SW){lo=SWLowEdgeSet;hi=SWHighEdgeSet;}
  if(band==BAND_AIR){lo=AIRLowEdgeSet;hi=AIRHighEdgeSet;}
  if(AirFineMode()&&!AirHundredHz()) {stepsize=0;finestep=true;AirEnterFine();}
  uint32_t hz=Steps::move(dial(),delta,manualHz,lo*1000UL,hi*1000UL);
  unsigned k=hz/1000;
  if(band<BAND_GAP) {
    band=Stations::broadcastBand(k);
    (band==BAND_FM?frequency:frequency_OIRT)=k/10;
    radio.SetFreq(k/10,k%10);
    radio.clearRDS(fullsearchrds);RDSSpyReset();
    return;
  }
  frequency_AM=k;
  if(band==BAND_LW)frequency_LW=k;
  if(band==BAND_MW)frequency_MW=k;
  if(band==BAND_SW)frequency_SW=k;
  if(band==BAND_AIR)frequency_AIR=k;
  if(FineActive())radio.SetFreqFine(k,hz%1000/10);
  else if(AirHundredHz())radio.SetFreqAIR(k,hz%1000/10);
  else RetuneAM();
}
