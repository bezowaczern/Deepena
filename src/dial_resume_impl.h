#pragma once
// Included inside Console alongside the existing tuning helpers.
static DialResume::Saver resume;
static const char *const dialKeys[]={"dial2o","dial2f",nullptr,"dial2l","dial2m","dial2s","dial2v"};
static const char *const legacyKeys[]={"dial1o","dial1f",nullptr,"dial1l","dial1m","dial1s","dial1v"};
static DialResume::Position currentDial() {
  const bool airAM=band==BAND_AIR && Demod()==DEMOD_AM;
  const bool direct=airAM && AirHundredHz();
  return {band,byte(band<BAND_GAP?DEMOD_WFM:Demod()),
          uint32_t(airAM && !direct ? frequency_AM*1000UL : dial()),direct,radio.nr};
}
static bool usable(const DialResume::Position &p) {
  return p.valid(radio.hasSAM(),radio.hasToneFilter()) && BandSelectable(p.band)
      && inRange(p.band,p.hz/1000);
}
void loadDial() {
  Preferences prefs;
  if(!prefs.begin("deepena",true)) return;
  for(byte b=0;b<=BAND_AIR;++b) {
    if(!dialKeys[b]) continue;
    const bool legacy=!prefs.isKey(dialKeys[b]);
    const char *key=legacy?legacyKeys[b]:dialKeys[b];
    if(legacy && !prefs.isKey(key)) continue;
    uint64_t record=prefs.getULong64(key,0);
    // 0.9.1 used two NR bits. Convert in RAM, without writing at boot.
    if(legacy && (record&0x80000000u)) {
      auto old=DialResume::Position::unpack(b,record);
      old.nr=VoiceNR::legacy(old.nr&3);
      record=old.pack(record>>34);
    }
    auto p=DialResume::Position::unpack(b,record);
    if(!(record&0x80000000u) || !usable(p)) continue;
    unsigned k=p.hz/1000;
    switch(b) {
      case BAND_FM: frequency=k/10;break;
      case BAND_OIRT: frequency_OIRT=k/10;break;
      case BAND_LW: frequency_LW=k;lmModes[0]=p.mode;break;
      case BAND_MW: frequency_MW=k;lmModes[1]=p.mode;break;
      case BAND_SW: frequency_SW=k;radio.demod=p.mode;break;
      case BAND_AIR: frequency_AIR=k;radio.demodAIR=p.mode;break;
    }
    if(resume.newer(record)) resume.accept(p,record>>36);
  }
  prefs.end();
  if(!resume.saved.hz) return;
  band=resume.saved.band;
  radio.nr=resume.saved.nr;
  if(band==BAND_LW || band==BAND_MW) stepsize=min(int(stepsize),3);
  if(resume.saved.direct) {finestep=true;stepsize=0;}
}
void restoreDial() {
  const auto &p=resume.saved;
  if(!p.hz) {
    // Migrate implicitly: no flash write merely because the radio booted.
    resume.accept(currentDial(),0);
    return;
  }
  unsigned k=p.hz/1000;
  byte fine=(p.hz%1000)/10;
  if(band<BAND_GAP) {
    if(k%10) radio.SetFreq(k/10,k%10);
  } else if(FineActive()) radio.SetFreqFine(k,fine);
  else if(p.direct) radio.SetFreqAIR(k,fine);
}
void saveDialIfStable() {
  const auto p=currentDial();
  const bool blocked=sweepActive || seek || scandxmode || XDRScan || tunerLost || !usable(p);
  if(!resume.due(p,millis(),blocked)) return;
  Preferences prefs;
  uint32_t next=(resume.sequence+1)&DialResume::serialMask;
  bool ok=prefs.begin("deepena",false) &&
          prefs.putULong64(dialKeys[p.band],p.pack(next))==sizeof(uint64_t);
  prefs.end();
  if(ok) resume.accept(p,next);
  else {
    resume.failed(millis());
    Deepena::event("Dial save failed");
  }
}
