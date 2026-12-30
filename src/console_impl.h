#pragma once
// Included once after the sketch's tuning functions. Local controls and HTTP
// both run on the Arduino loop, never on a Wi-Fi event task.
namespace Console {
using UI::tr;
enum Page { Home, Bands, Modes, Filters, Settings, Audio, Network, Keypad, Decoders, RdsStats, Matches, Memories, Manage, Confirm, Rename, ClockMenu, ResetPass, Spots, Tuning, TypeCall, TypeGrid, Schedule, Broadcast, SystemMenu, FTMenu, GuideEdit, GuideList, Hardware, Help, SqEdit, StepMenu, WaterWidth, Calibrate, CalSave, Scope, WaterToggle, ThemeToggle };
static int trimDraft,trimBand;
static uint32_t trimOpened;
static int guideField;
static String guideValues[5];
static const char *guideName(int i) { const char *guideNames[]={tr("Name","Nazwa"),tr("Language","Język"),"kHz",tr("UTC HHMM","UTC GGMM"),tr("YYMMDD","RRMMDD")}; return guideNames[i]; }
static FT::MultiTap editor;
static Page page=Home;
static bool repaint=true,sweepActive=false;
static uint32_t sweepHz;
static int focus;
static void guideStart() {
  Guide::begin();
  focus=0;
  repaint=true;
}

bool muted;
using namespace Panel;
static bool usRegion;
static void setProfile(bool us) {
  usRegion=us;
  radio.rds.region=us ? 1 : 0;
  fmdeemphasis=us ? DEEMPHASIS_75 : DEEMPHASIS_50;
  lwmwstepsize=us;
  MWLowEdgeSet=us ? FREQ_MW_LOW_EDGE_MIN_10K : FREQ_MW_LOW_EDGE_MIN_9K;
  MWHighEdgeSet=us ? FREQ_MW_HIGH_EDGE_MAX_10K : FREQ_MW_HIGH_EDGE_MAX_9K;
  frequency_MW=constrain(frequency_MW,MWLowEdgeSet,MWHighEdgeSet);
}
void loadRegion() {
  Preferences prefs;
  bool us=radio.rds.region!=0;
  if (prefs.begin("deepena",true)) {
    for(int i=0;i<2;i++){
      int hz=prefs.getInt(i?"trim-vhf":"trim-hf",0);
      if(hz>=-1000 && hz<=1000)radio.frequencyTrim[i]=hz;
    }
    UI::polish=prefs.getBool("ui-pl",false);
    us=prefs.getBool("pty-us",us); // Migrate the 0.4.0 display preference.
    prefs.end();
  }
  setProfile(us);
}
static const char *ptyLabel(bool compact,bool pl=false) {
  const auto &r=radio.rds;
  if(pl && validPty(r.hasRDS,usRegion,r.stationTypeCode)) return UI::pty(usRegion,r.stationTypeCode);
  if (compact) return shortPty(r.hasRDS,usRegion,r.stationTypeCode);
  if (!validPty(r.hasRDS,usRegion,r.stationTypeCode)) return "--";
  return (usRegion ? PTY_USA : PTY_EU)[r.stationTypeCode];
}
static AfList alternatives() {
  AfList list{};
  if (radio.rds.hasRDS) {
    uint16_t tuned=band==BAND_FM ? frequency : frequency_OIRT;
    for (int i=0;i<radio.af_counter && i<50;i++) list.add(radio.af[i].frequency,tuned);
  }
  return list;
}
static void turnStats(int delta) {
  focus=((focus+delta)%statsPages+statsPages)%statsPages;
  repaint=true;
}
static const char *bandNames[] = {"OIRT","FM","-","LW","MW","SW","VHF"};
static const char *bandLabel(byte b) { return b==BAND_FM ? "FM/OIRT" : bandNames[b]; }

static bool available() { return !seek && !XDRScan && !scandxmode; }
uint32_t dial() {
  if(sweepActive) return sweepHz;
  if (band < BAND_GAP) {
    unsigned f = band == BAND_FM ? frequency : frequency_OIRT;
    return f*10000UL + radio.getKHz(f)*1000UL;
  }
  return carrierHz(frequency_AM, FineActive() || AirHundredHz() ? radio.fine : 0,
                   band==BAND_AIR && Demod()==DEMOD_AM && !AirHundredHz());
}
static String modeLabel() { return band < BAND_GAP ? "FM" : DemodNames[Demod()]; }
static String widthLabel(int n,bool units=false) {
  if (band < BAND_GAP) {
    if (n) return String(FMWidths[n]);
    if (!BWset && autoWidthKHz && autoWidthHz==dial())
      return String("Auto (")+autoWidthKHz+(units ? " kHz)" : ")");
    return "Auto";
  }
  if (WFMActive()) return "Auto";
  return String(BWLabelAM(n));
}
static int widths() {
  if (band < BAND_GAP) return FM_FILTERS + 1;
  if (FTActive()) return 1;
  if (SSBActive() && !PSKActive() && !RTTYActive()) return 5;
  if(NFMActive()) return radio.hasSAM()?IFSelect::nfmCount:4;
  return WFMActive()?0:(Demod()==DEMOD_AM || Demod()==DEMOD_SAM)?AM_FILTERS:4;
}
static const FilterOrder &filters() {
  static FilterOrder order;
  static int previous=-1;
  int key=band<BAND_GAP ? -2 : Demod();
  if (previous!=key) {
    previous=key;
    static_assert(FM_FILTERS+1<=24 && AM_FILTERS<=24,"Filter table too small");
    order.sort(band<BAND_GAP ? 0 : FTActive() ? 5 : 1,widths(),[](int id)->int {
      if (band<BAND_GAP) return FMWidths[id];
      if (SSBActive()) return id==5 ? (TextActive()?3:7) : id*2;
      return radio.amFilterWidth(IFSelect::filter(NFMActive(),id));
    });
  }
  return order;
}
#include "step_impl.h"
static Water::Analyzer *water=nullptr;
static bool iqFault=false,burstFault=false;
static unsigned widthIndex=0,displayCount=0;
static String widthName(unsigned i){
  return i?String(IqWater::widths[i])+" Hz":String("AUTO");
}
static unsigned badFrames=0,iqErrors=0;
static uint32_t firstFrame=0,sampleCount=0,rowsPerSec=0,effectiveRate=0;
static bool setWater(bool enable){
  if(enable==bool(water))return true;
  if(enable){
    water=new(std::nothrow) Water::Analyzer();
    if(!water)return false;
  }else{
    delete water;
    water=nullptr;
  }
  burstFault=iqFault=false;
  resetWater();
  repaint=true;
  return true;
}
static bool waterEnabled(){return water && band>BAND_GAP;}
static bool hasWaterIQ(){
  return band>BAND_GAP && radio.hasToneFilter() && !FTActive() &&
         (Demod()==DEMOD_SAM || SSBActive());
}
int waterTone(){
  if(page!=Home || !waterEnabled() || !hasWaterIQ())return -1;
  if(Demod()==DEMOD_SAM)return 0;
  return CWActive()?radio.cwPitch:RTTYActive()?RTTY_CENTER:PSKActive()?PSK_TONE:1000;
}
static int iqEligible(){
  if(tunerLost || band<BAND_GAP || !radio.hasToneFilter())return -1;
  int m=Demod();
  if(m!=DEMOD_USB && m!=DEMOD_LSB && m!=DEMOD_SAM)return -1;
  unsigned limit=IqWater::widths[widthIndex];
  if(!burstFault && radio.canBurstIQ() && (!limit || limit>3000 || (m==DEMOD_SAM && radio.amFilterWidth(BWset)>30)))
    return 256+m;
  if(m==DEMOD_USB || m==DEMOD_LSB)return m;
  return m==DEMOD_SAM && radio.amFilterWidth(BWset)<=30?m:-1;
}
// Keep the IF stable while navigating menus. Only the fast DSP path
// samples both sidebands fast enough to allow a wider IF.
unsigned panoramaHz(){
  if(!waterEnabled() || iqFault || XDRGTKUSB || XDRGTKTCP || iqEligible()<256)return 0;
  unsigned width=IqWater::widths[widthIndex];
  return !width?17000:width>3000?width:0;
}
int iqStreamMode(){
  if(iqFault || page!=Home || !waterEnabled() || XDRGTKUSB || XDRGTKTCP)return -1;
  return iqEligible();
}
void resetWater(bool keepCompatible){
  // A keypad entry suspends sampling. Match the displayed configuration
  // on return, regardless of how the frequency was changed.
  static int oldBand=-1,oldMode=-1,oldStream=-1,oldWidth=-1,oldTone=-1;
  if(water && keepCompatible){
    int stream=iqStreamMode(),tone=waterTone();
    bool same=oldBand==band && oldMode==Demod() && oldStream==stream && oldWidth==BWset && oldTone==tone;
    oldBand=band; oldMode=Demod(); oldStream=stream; oldWidth=BWset; oldTone=tone;
    if(same){water->retune();return;}
  }
  if(water)water->reset();
  displayCount=effectiveRate=firstFrame=sampleCount=rowsPerSec=badFrames=iqErrors=0;
}
void iqFailed(){iqFault=true;repaint=true;}
void iqFrame(const IqProbe::Sample *data,IqProbe::Result result,bool control,unsigned fs){
  if(!water)return;
  auto &v=water->iq;
  uint32_t now=millis();
  if(!firstFrame)firstFrame=now;
  if(result!=IqProbe::OK){
    v.reject();
    if(result==IqProbe::Timeout)++v.timeouts;
    else ++iqErrors;
    if(iqStreamMode()>=256 && result!=IqProbe::Restore && (result==IqProbe::Unsupported || ++badFrames>=3)){
      Deepena::event("DSP IQ fallback",int(result));
      burstFault=true;
      repaint=true;
      return;
    }
    if(result==IqProbe::Restore || result==IqProbe::Unsupported ||
       (iqStreamMode()<256 && result!=IqProbe::Timeout && ++badFrames>=3)){
      Deepena::event("IQ stop",int(result));
      iqFailed();
    }
  }else{
    badFrames=0;
    unsigned limit=IqWater::widths[widthIndex];
    // A frequency change can also switch the detector clock.
    static unsigned previousFs=0;
    if(fs && fs!=previousFs){
      previousFs=fs;
      if(radio.audioFirHz>0)doBW();
    }
    if(fs && !limit)limit=17000;
    if(fs && radio.audioFirHz<0){
      unsigned bw=Demod()==DEMOD_SAM?radio.amFilterWidth(BWset)*100u:BWset==1?1800u:BWset==2?2400u:3000u;
      if(limit>bw)limit=bw;
    }
    if(fs?water->burst(data,radio.iqInverted(),fs,limit):water->wide(data,radio.iqInverted(),control,limit)){
      sampleCount+=fs?IqProbe::burstCount:IqWater::n;
      if(v.ready)++displayCount;
    }
  }
  uint32_t elapsed=now-firstFrame;
  if(elapsed>=1000){
    effectiveRate=sampleCount*1000/elapsed;
    rowsPerSec=(displayCount*1000+elapsed/2)/elapsed;
    displayCount=sampleCount=0;firstFrame=now;
  }
}
void waterSample(ToneSample sample,bool mirror){
  water->push(sample,mirror);
}
static String stepLabel() {
  if(stepIndex())return stepName(stepIndex());
  if (stepsize) {
    int k = stepsize == 1 ? 1 : stepsize == 2 ? 10 : stepsize == 3 ? 100 : 1000;
    return String(band < BAND_GAP ? 10*k : k) + " kHz";
  }
  if (SSBActive()) return TenHzActive() ? "10 Hz" : "100 Hz";
  if (AirHundredHz()) return "100 Hz";
  if (band==BAND_AIR && NFMActive()) return "12.5 kHz";
  if (band == BAND_AIR) return Air833() ? "8.33 kHz" : "25 kHz";
  if (band == BAND_SW) return "5 kHz";
  if (band > BAND_GAP) return lwmwstepsize ? "10 kHz" : "9 kHz";
  if (KHzActive()) return "1 kHz";
  if (band == BAND_OIRT) return "30 kHz";
  return String(50 << min((int)fmdefaultstepsize,2)) + " kHz";
}
String piCode() {
  char code[5];
  formatPI(code,radio.rds.hasRDS,radio.rds.piLocked,radio.rds.correctPI);
  return String(code);
}

static String station(bool pl=UI::polish) {
  if (tunerLost) return pl?"Brak TEF / sprawdź baterię":"TEF offline / check battery";
  if (FTActive()) return FT::recent(dial()) ? String(FT::get(0).report.message) : FT::status(pl);
  if (TextShown()) return decoderLine(0);
  if (band < BAND_GAP) return radio.rds.stationName;
  if (band<=BAND_SW) return EibiName();
  return "";
}
static String detail(bool pl=UI::polish) {
  if (tunerLost) return pl?"Brak I2C":"I2C unavailable";
  if (FTActive()) return FT::recent(dial()) ? FT::get(0).info() : activeFTMode()==ft::FT8 ? "15 s UTC" : activeFTMode()==ft::FT4 ? "7.5 s UTC" : "3.75 s UTC";
  if (TextShown()) return decoderLine(1);
  if (band>=BAND_LW && band<=BAND_SW) {
    String info=EibiInfo();
    if(pl && info.endsWith(" + more")) info.replace(" + more"," + więcej");
    return info;
  }
  if (band < BAND_GAP) {
    if (radio.rds.stationText.length()) return radio.rds.stationText;
    if (radio.rds.stationText32.length()) return radio.rds.stationText32;
    if (radio.rds.hasEnhancedRT) return radio.rds.enhancedRTtext;
  }
  return "";
}
static void tunedNow() {
  aftest = true;
  aftimer = tuningtimer = millis();
  store = true;
  ShowFreq(0);
  AnnounceFreq();
}
static bool inRange(byte b, unsigned long k) {
  switch (b) {
    case BAND_FM: return k >= LowEdgeSet*100UL && k <= HighEdgeSet*100UL;
    case BAND_OIRT: return k >= LowEdgeOIRTSet*10UL && k <= HighEdgeOIRTSet*10UL;
    case BAND_LW: return k >= LWLowEdgeSet && k <= LWHighEdgeSet;
    case BAND_MW: return k >= MWLowEdgeSet && k <= MWHighEdgeSet;
    case BAND_SW: return k >= SWLowEdgeSet && k <= SWHighEdgeSet;
#ifdef HAS_AIR_BAND
    case BAND_AIR: return k >= AIRLowEdgeSet && k <= AIRHighEdgeSet;
#endif
  }
  return false;
}
#include "dial_resume_impl.h"
static bool tuneKHz(long k,byte preferred=BAND_GAP) {
  if (k < 1 || k > 400000) return false;
  if (preferred==BAND_GAP && k>=Stations::lowKHz && k<=Stations::highKHz &&
      !(k==Stations::highKHz && band==BAND_AIR)) preferred=Stations::broadcastBand(k);
  byte target = BAND_GAP;
  for (byte b : freqInputBands) {
    if (preferred!=BAND_GAP && b!=preferred) continue;
    if (!BandSelectable(b) || !inRange(b,k)) continue;
    target = b;
    if (b == band) break;
  }
  if (target == BAND_GAP) return false;
  ApplyBandMatch(target, target < BAND_GAP ? k/10 : k);
  if (target < BAND_GAP && k%10) radio.SetFreq(k/10,k%10);
  // Crossing the air-band boundary selects the mode on the normal
  // channel grid. A directly entered frequency takes precedence.
  if (target==BAND_AIR) {
    frequency_AIR = frequency_AM = k;
    if (!FineActive()) radio.SetFreqAIR(k);
  }
  if (FineActive()) radio.SetFreqFine(k,0);
  tunedNow();
  return true;
}
static bool changeMode(int id, bool selectPreset=false) {
  byte list[10];
  int n = SelectorList(list);
  for (int i=0;i<n;++i) if (list[i]==(isFTMode(id)?DEMOD_FT:id)) {
    uint32_t hz = selectPreset && id!=Demod() && isFTMode(id)
      ? FT::presetHz(dial(),id-DEMOD_FT) : 0;
    finestep = false;
    Demod() = id;
    BWset = BWsetOfBand();
    if (hz && inRange(band,hz/1000)) {
      frequency_AM = hz/1000;
      if (band==BAND_AIR) frequency_AIR = frequency_AM;
      radio.SetFreqFine(frequency_AM,(hz%1000)/10);
      if(band==BAND_SW) frequency_SW=frequency_AM;
    } else RetuneAM();
    doBW();
    if(band==BAND_LW || band==BAND_MW) lmModes[band-BAND_LW]=id;
    tunedNow();

    return true;
  }
  return false;
}
struct Vfo { byte b, mode, width, step; bool fine; uint32_t hz,manual; };
static Vfo other;
static bool second;
static bool swapVfo() {
  Vfo here = {band, byte(band < BAND_GAP ? 255 : Demod()), BWset, stepsize, finestep, dial(),manualHz};
  // Save the channel number separately from AM channel display rounding.
  if (band==BAND_AIR && Demod()==DEMOD_AM && !AirHundredHz()) here.hz=frequency_AM*1000UL;
  if (!other.hz) other = here;
  if (!BandSelectable(other.b) || !inRange(other.b,other.hz/1000)) return false;
  if (band != other.b) { band = other.b; SelectBand(); }
  if (!tuneKHz(other.hz/1000)) return false;
  if (other.mode != 255) changeMode(other.mode);
  manualHz=other.manual;
  stepsize = other.step;
  finestep = other.fine;
  EEPROM.write(EE_BYTE_STEPSIZE,stepsize);
  if (FineActive()) radio.SetFreqFine(frequency_AM,(other.hz%1000)/10);
  else if (AirHundredHz()) radio.SetFreqAIR(frequency_AM,(other.hz%1000)/10);
  BWset = other.width;
  doBW();
  other = here;
  second = !second;
  tunedNow();
  return true;
}
bool remoteBusy() {
  return !available() || XDRGTKUSB || XDRGTKTCP || page!=Home;
}
bool iqReady(bool dsp){
  return !remoteBusy() && !tunerLost && band>BAND_GAP && radio.hasToneFilter() &&
         (!dsp || radio.canBurstIQ()) && (Demod()==DEMOD_USB || Demod()==DEMOD_LSB || (dsp && Demod()==DEMOD_SAM));
}
bool command(const String &action, long value) {
  if (!available() || XDRGTKUSB || XDRGTKTCP) return false;
  if(action=="iqWidth" && value>=0 && value<long(IqWater::choices)){
    if(page!=Home && page!=WaterWidth)return false;
    if(widthIndex!=unsigned(value)){
      widthIndex=value;
      resetWater();
      repaint=true;
    }
    return true;
  }
  if(action=="iqWater" && (value==0 || value==1)){
    if(page!=Home || (value && !hasWaterIQ()))return false;
    return setWater(value);
  }
  if (action=="zone" && value>=-48 && value<=56)
    return RadioClock::configure(value,RadioClock::rule,RadioClock::localCT);
  if (action=="dst" && value>=0 && value<=3)
    return RadioClock::configure(RadioClock::quarters,value,RadioClock::localCT);
  if (action=="localCT" && (value==0 || value==1)) {
    if (!RadioClock::configure(RadioClock::quarters,RadioClock::rule,value)) return false;
    if (band<BAND_GAP) RadioClock::requestCT();
    return true;
  }
  if (action=="syncCT" && band<BAND_GAP) {
    RadioClock::requestCT();
    return true;
  }
  if (action=="ptyRegion" && (value==0 || value==1)) {
    if (usRegion==value) return true;
    Preferences prefs;
    if (!prefs.begin("deepena",false)) return false;
    bool saved=prefs.putBool("pty-us",value)>0;
    prefs.end();
    if (!saved) return false;
    setProfile(value);
    if (band<BAND_GAP) {
      radio.setDeemphasis(fmdeemphasis);
      radio.clearRDS(fullsearchrds);
    } else if (band==BAND_MW || band==BAND_LW) {
      if (band==BAND_MW) frequency_AM=frequency_MW;
      if (!stepsize && (Demod()==DEMOD_AM || Demod()==DEMOD_SAM)) RoundStep();
      RetuneAM();
      tunedNow();
    }
    return saved;
  }
  if (action=="broadcastTune") {
    if(value<1 || value>30000 || !tuneKHz(value)) return false;
    return Demod()==DEMOD_AM || changeMode(DEMOD_AM);
  }
  if (action=="tune") return tuneKHz(value);
  if (action=="vfo") return swapVfo();
  if (action=="mode" && value>=0 && value<=DEMOD_FT2) return changeMode(value,true);
  if (action=="band" && value>=0 && value<=BAND_AIR && value!=BAND_GAP && BandSelectable(value)) {
    if (value==BAND_FM && band==BAND_OIRT) return true;
    if (band != value) {
      finestep = false;
      band = value;
      SelectBand();
      tunedNow();
    }
    return true;
  }
  if (action=="move" && (value==1 || value==-1)) {
    rotarycounter = 0;
    moveDial(value);
    tunedNow();
    return true;
  }
  if (action=="step" || action=="stepSet") {
    if(action=="step") value=(stepIndex()+1)%stepOptions().count;
    if(value<0 || value>=stepOptions().count)return false;
    chooseStep(value);
    return true;
  }
  if (action=="width" && value>=0 && value<widths()) {
    BWset = filters().id[value];
    doBW();
    // Applying a filter at boot or when changing mode is not a settings edit.
    if(band<BAND_GAP) EEPROM.write(EE_BYTE_BWSET_FM,BWsetFM);
    else SaveBWsetOfBand();
    store = true;
    tuningtimer = millis();
    return true;
  }
  if(action=="nr" && value>=0 && value<=VoiceNR::maxLevel) {
    if(WFMActive()) return false;
    if(radio.nr==value) return true;
    radio.nr=value;
    repaint=true;
    return true;
  }
  if (action=="volume" && value>=VOL_MIN && value<=VOL_MAX) {
    VolSet = value;
    radio.setVolume(VolSet);
    EEPROM.write(EE_BYTE_VOLSET,VolSet);
    store = true;
    tuningtimer = millis();
    return true;
  }
  if (action=="mute" && (value==0 || value==1)) {
    muted = value;
    if (muted) radio.setMute(); else { radio.setUnMute(); doSquelch(); }
    return true;
  }
  return false;
}

static String quote(String s) {
  s.replace("\\","\\\\");
  s.replace("\"","\\\"");
  for (unsigned i=0;i<s.length();++i) if ((uint8_t)s[i]<32) s.setCharAt(i,' ');
  return "\"" + s + "\"";
}
static String ctUtc() {
  const auto &r=radio.rds;
  struct tm utc;
  char ct[16];
  if (!r.hasCT) return "";
  time_t instant=ClockRules::ctUtc(r.time,r.offset,RadioClock::localCT);
  if (!gmtime_r(&instant,&utc)) return "";
  strftime(ct,sizeof ct,"%H:%M UTC",&utc);
  return ct;
}
static String programmePin() {
  const auto &r=radio.rds;
  if (!r.hasPIN) return "";
  char pin[20];
  snprintf(pin,sizeof pin,"%02u %02u:%02u",r.pinDay,r.pinHour,r.pinMin);
  return pin;
}
static String applicationIds() {
  const auto &r=radio.rds;
  String ids;
  if (r.hasAID) for (int i=0;i<r.aid_counter && i<10;i++) {
    char code[6];
    snprintf(code,sizeof code,"%04X",unsigned(r.aid[i]));
    if (i) ids+=" ";
    ids+=code;
  }
  return ids;
}
// Reading the peak starts a new measurement window. Share it across both displays.
static int peakTenths() {
  static int peak=-1;
  static uint32_t measured, frequencyHz;
  uint32_t now=millis(), hz=dial();
  if (frequencyHz!=hz || now-measured>=500) {
    uint16_t dev=0;
    peak=radio.getDeviation(dev) ? int(dev) : -1;
    frequencyHz=hz;
    measured=now;
  }
  return peak;
}
static int referenceKHz() { return band==BAND_OIRT && !usRegion ? 50 : 75; }
static void appendRds(String &s) {
  const auto &r=radio.rds;
  auto field=[&](const char *name,const String &value) {
    s+=",\""; s+=name; s+="\":"; s+=quote(value);
  };
  s+=",\"ptyCode\":";
  s+=r.hasRDS && r.stationTypeCode<32 ? String(r.stationTypeCode) : String("null");
  field("ptyn",r.hasPTYN ? r.PTYN : String(""));
  field("longPs",r.stationNameLong);
  field("ct",ctUtc());
  field("programmePin",programmePin());
  field("ecc",r.hasECC ? r.ECCtext : String(""));
  field("lic",r.hasLIC ? r.LICtext : String(""));
  field("aid",applicationIds());
  field("call",usRegion ? r.stationIDtext : String(""));
  field("state",usRegion ? r.stationStatetext : String(""));
  field("rtPlus",r.RTContent1+" "+r.RTContent2);
  field("ert",r.hasEnhancedRT ? r.enhancedRTtext : String(""));
  String flags;
  if (r.hasRDS) {
    flags=r.hasStereo ? "Stereo" : "Mono";
    if (r.hasTP) flags+=" TP";
    if (r.hasTA) flags+=" TA";
    if (r.hasRDSplus) flags+=" RT+";
    if (r.hasEON) flags+=" EON";
    if (r.hasTMC) flags+=" TMC";
    if (r.hasDynamicPTY) flags+=" D-PTY";
    if (r.hasArtificialhead) flags+=" AH";
    if (r.hasCompressed) flags+=" COMP";
    if (r.MS) flags+=Deepena::webEnglish()?(r.MS==1?" Music":" Speech"):(r.MS==1?" Muzyka":" Mowa");
  }
  field("flags",flags);
  int peak=peakTenths();
  s+=",\"peakKHz\":";
  s+=peak<0 ? String("null") : String(peak/10.0,1);
  s+=",\"referenceKHz\":"; s+=String(referenceKHz());
}
#include "station_impl.h"
String state(const String &version) {
  String s;
  s.reserve(band<BAND_GAP ? 3072 : 1200);
  s = "{\"hz\":" + String(dial()) + ",\"band\":" + visibleBand(band) + ",\"mode\":" + quote(modeLabel());
  s += ",\"step\":" + quote(stepLabel()) + ",\"volume\":" + int(VolSet) + ",\"mute\":" + int(muted);
  s += ",\"vfo\":" + String(second ? 1 : 0) + ",\"signal\":" + SStatus;
  time_t now=time(nullptr);
  s+=",\"utc\":"+quote(RadioClock::stamp(now,false))+",\"local\":"+quote(RadioClock::stamp(now,true));
  s+=",\"clockSource\":"+quote(RadioClock::waiting() ? "RDS..." : RadioClock::source);
  s+=",\"zone\":"+String(RadioClock::quarters)+",\"dst\":"+RadioClock::rule;
  s+=",\"localCT\":"+String(int(RadioClock::localCT))+",\"savedPassword\":"+int(Deepena::passwordSaved());
  s += ",\"stepIndex\":" + String(stepIndex()) + ",\"steps\":[";
  for(int i=0;i<stepOptions().count;i++){if(i)s+=",";s+=quote(stepName(i));}
  s+="]";
  s += ",\"busy\":" + String(remoteBusy() ? 1 : 0);
  const bool pl=!Deepena::webEnglish();
  s += ",\"station\":" + quote(station(pl)) + ",\"detail\":" + quote(detail(pl));
  s += ",\"nr\":" + String(WFMActive()?0:int(radio.nr));
  s += ",\"ptyRegion\":" + String(int(usRegion));
  if (band<BAND_GAP) {
    s += ",\"pi\":" + quote(piCode()) + ",\"sync\":" + int(radio.rds.hasRDS);
    appendRds(s);
    s += ",\"pty\":" + quote(ptyLabel(false,pl));
    s += ",\"ptyShort\":" + quote(ptyLabel(true,pl)) + ",\"af\":[";
    const auto af=alternatives();
    for (int i=0;i<af.count;i++) {
      if (i) s+=',';
      s+=String(af.freq[i]);
    }
    s+=']';
    s += ",\"total\":" + String(radio.processed_rdsblocks) + ",\"groups\":[";
    for (int i=0;i<32;i++) {
      if (i) s+=',';
      s+=String(radio.rds.blockcounter[i]);
    }
    s+=']';
  }
  s += ",\"bands\":[";
  bool comma = false;
  for (byte b : bands) if (BandSelectable(b)) {
    if (comma) s+=',';
    comma = true;
    s += "[" + String(b) + "," + quote(bandLabel(b)) + "]";
  }
  s += "],\"shortcuts\":[";
  comma = false;
  for (const auto &entry:shortcuts) {
    byte b=entry.khz>100000 ? BAND_AIR : BAND_SW;
    if (!BandSelectable(b) || !inRange(b,entry.khz)) continue;
    if (comma) s+=',';
    s += "[" + String(entry.khz) + "," + quote(entry.label) + "]";
    comma=true;
  }
  s += "],\"modes\":[";
  byte list[10];
  int n = SelectorList(list);
  for(int i=0;i<n;i++) {
    if(i) s+=',';
    if(list[i]==DEMOD_FT) {
      for(int m=DEMOD_FT;m<=DEMOD_FT2;m++) {
        if(m!=DEMOD_FT) s+=',';
        s+="["+String(m)+","+quote(DemodNames[m])+"]";
      }
      continue;
    }
    s += "[" + String(list[i]) + "," + quote(DemodNames[list[i]]) + "]";
  }
  s += "],\"width\":" + String(filters().index(BWset)) + ",\"widths\":[";
  for(int i=0;i<widths();i++) {
    if(i) s+=',';
    s+=quote(widthLabel(filters().id[i]));
  }
  s+=']';
  s+=",\"batteryMv\":"+String(battery.mv)+",\"batteryAge\":"+String((millis()-battery.stamp)/1000);
  s+=",\"batteryPct\":"+String(battery.level)+",\"batteryStale\":"+String(int(battery.stale(millis())));
  s+=",\"batteryRising\":"+String(int(battery.rising && !battery.stale(millis())));
  s+=",\"offline\":"+String(int(tunerLost))+",\"ftRev\":"+String(FT::revision);
  s+=",\"iqCan\":"+String(int(hasWaterIQ()))+",\"water\":"+String(int(water!=nullptr));
  s+=",\"iqDsp\":"+String(int(radio.canBurstIQ() && (Demod()==DEMOD_USB || Demod()==DEMOD_LSB || Demod()==DEMOD_SAM)));
  s+=",\"iqWidth\":"+String(widthIndex);
  if(iqStreamMode()>=0){
    const auto &v=water->iq;
    if(iqStreamMode()>=256){
      s+=",\"iqLive\":"+quote(String("DSP IQ ")+water->span*2+" Hz / nominal "+v.rate+
        " S/s / "+IqProbe::burstCount+" / "+rowsPerSec+" fps / avg "+effectiveRate+" S/s / errors "+iqErrors+
        " / drop "+v.rejected+" / timeout "+v.timeouts+
        (radio.audioFirHz<0?String(" / FIR FAIL - normal IF"):radio.audioFirHz?String(" / FIR ")+radio.audioFirHz+" Hz":String(" / normal IF")));
    }else s+=",\"iqLive\":"+quote(String(burstFault?"DSP fallback / IQ ":"IQ ")+water->span*2+" Hz / "+v.rate+"/"+v.otherRate+" S/s / "+rowsPerSec+
       " fps / avg "+effectiveRate+" S/s / dt "+v.gap+" us / I2C "+iqErrors+" / drop "+v.rejected+
       " / gap "+v.gaps+" / rate "+v.slow+" / flat "+v.flat+" / timeout "+v.timeouts+
       " / wait "+v.skipped+" / alias? "+v.suspect+"/"+v.comparisons);
  }else if(waterEnabled() && iqFault)s+=",\"iqLive\":\"IQ 1 MHz STOP\"";
  else if(waterEnabled() && burstFault)s+=",\"iqLive\":\"DSP fallback / narrow IQ\"";
  if(TextShown() && !FTActive() && !tunerLost) {
    s+=",\"iqStats\":"+quote(FT::samplingStats(pl));
    s+=",\"decoded\":["+quote(decoderLine(2))+","+quote(decoderLine(1))+","+quote(decoderLine(0))+"]";
  }
  s+=",\"ftStatus\":"+quote(FTActive()?FT::status(pl)+" · "+FT::samplingStats(pl):String());
  s+=",\"rxCall\":"+quote(FT::call)+",\"rxGrid\":"+quote(FT::grid)+",\"reporter\":"+int(FT::enabled);
  double lat,lon;
  if(ft::location(FT::grid.c_str(),lat,lon))
    s+=",\"rxPos\":["+String(lat,5)+","+String(lon,5)+"]";
  listStations(s,version);
  s+='}';
  return s;
}

// Stream small batches instead of building a second copy of the log in RAM.
String spotBatch(int start,int end) {
  String s;
  s.reserve(1400);
  for(int i=start;i<end;i++) {
      auto &a=FT::get(FT::count-1-i);
      if (i) s+=',';
      s+="["+quote(a.report.message)+","+quote(a.info())+","+quote(a.geo())+","+a.kind()+","+String(a.dial+a.report.hz);
      double lat,lon;
      if (ft::location(a.report.grid,lat,lon))
        s+=","+String(lat,4)+","+String(lon,4)+","+quote(a.report.sender);
      s+="]";
  }
  return s;
}
static int manualDate;
static const Page mainPages[]={Scope,WaterToggle,WaterWidth,StepMenu,Tuning,Audio,Decoders,Memories,ThemeToggle,Broadcast,SystemMenu,Help};
static bool fromMenu;
static Page stepParent;
static void open(Page next) {
  if(next==Home || next==Settings) fromMenu=(next==Settings);
  manualDate=0;
  if(page==GuideList) Guide::close();
  if(next==StepMenu)stepParent=page;
  if(page==Scope && water)resetWater();
  page = next;
  focus = 0;
  repaint = true;
}
// Hardware and touch shortcuts bypass the menu hierarchy.
static void back() {
  Page prev=page;
  int index=0;
  Page parent=Home;
  if(prev==CalSave){parent=Calibrate;index=7;}
  else if(prev==Calibrate){parent=Tuning;index=4;}
  else if(prev==StepMenu && stepParent==Tuning){parent=Tuning;index=1;}
  else if(prev==Hardware) {parent=SystemMenu;index=5;}
  else if(prev==SqEdit) {parent=Audio;index=4;}
  else if(prev==GuideEdit || prev==GuideList) {
    parent=Schedule;
    index=prev==GuideEdit?guideField:(Guide::directory?9:7);
  }
  else if(prev==FTMenu) { parent=Modes; while(SelectorMode(index)!=255 && SelectorMode(index)!=DEMOD_FT) ++index; }
  else if(prev==TypeCall || prev==TypeGrid) { parent=Decoders; index=prev==TypeCall?4:5; }
  else if(prev==ResetPass) { parent=Network; index=2; }
  else if(prev==Keypad && manualDate) { parent=ClockMenu; index=6; }
  else if(fromMenu) {
    if(prev==Keypad || prev==Matches) parent=Tuning;
    else if(prev==Schedule || prev==RdsStats) { parent=Broadcast; index=prev==Schedule?2:4; }
    else if(prev==ClockMenu || prev==Network) { parent=SystemMenu; index=prev==Network?1:0; }
    else for(int i=0;i<int(sizeof(mainPages)/sizeof(Page));i++) {
      if(prev==mainPages[i]) { parent=Settings; index=i; break; }
    }
  }
  open(parent);
  focus=index;
}
#include "spectrum_impl.h"
#include "mpx_impl.h"
bool editing() { return page==Keypad || page==Matches || page==TypeCall || page==TypeGrid || page==GuideEdit; }
static String input;
static bool invalid;
static uint32_t noticeAt;
static String notice;
void tunerChanged() {
  repaint=true;
  if (tunerLost) open(Home);
}
#include "panel_options.h"
static String mainName(int i){
  const char *names[]={tr("Spectrum","Widmo"),tr("Waterfall","Wodospad"),tr("I/Q span","Zakres I/Q"),tr("Step","Krok"),tr("Tuning","Strojenie"),tr("Audio","Dźwięk"),tr("Decoders","Dekodery"),tr("Memory","Pamięć"),"",tr("Broadcast","Radiofonia"),"System",tr("Help","Pomoc")};
  static_assert(sizeof(mainPages)/sizeof(Page)==sizeof(names)/sizeof(char*),"Menu labels");
  if(mainPages[i]==ThemeToggle)return hardwareLabel(0);
  if(mainPages[i]==WaterToggle)return String(names[i])+(!hasWaterIQ()?" --":waterEnabled()?tr(" on"," wł."):tr(" off"," wył."));
  if(mainPages[i]==WaterWidth)return String(names[i])+" "+widthName(widthIndex);
  if(mainPages[i]==StepMenu)return String(names[i])+" "+stepLabel();
  return names[i];
}

static void portal() {
  wifi=false;
  tryWiFi();
  wc.preparePortal();
  tft.fillScreen(bg);
  tftPrint(ACENTER,tr("Wi-Fi setup","Konfiguracja Wi-Fi"),160,16,teal,bg,16);
  tftPrint(ACENTER,wc.apName(),160,62,ink,bg,16);
  tftPrint(ACENTER,String("PIN  ")+wc.apPassword(),160,95,ink,bg,28);
  tftPrint(ACENTER,"http://192.168.4.1/wifi",160,148,teal,bg,16);
  tftPrint(ACENTER,tr("MODE   /   Exit","MODE   /   Wyjdź"),160,196,ink,bg,16);
  char key[9];
  XDRGTK_key.toCharArray(key,sizeof key);
  WiFiConnectParam password("XDRGTK_key",tr("XDRGTK key","Klucz XDRGTK"),key,sizeof key);
  wc.addParameter(&password);
  wc.setStaticIP(wifiStaticIP,wifiIP,wifiGateway,wifiSubnet);
  wc.startConfigurationPortal(MODEBUTTON);
  while (ReadButton(MODEBUTTON)==LOW) delay(5);
  XDRGTK_key=password.getValue();
  EEPROM.writeString(EE_STRING_XDRGTK_KEY,XDRGTK_key);
  wifi=true;
  EEPROM.writeByte(EE_BYTE_WIFI,wifi);
  EEPROM.commit();
  tryWiFi();
  open(Network);
}

struct Match { byte target; int khz; };
static Match matches[FREQ_INPUT_BANDS];
static int matchCount;

static void matchInput(int raw) {
  matchCount=0;
  auto add=[&](byte b,int lo,int hi) {
    int k=expand(raw,lo,hi,b==BAND_AIR);
    if (!k || !BandSelectable(b)) return;
    if (b==BAND_FM && inRange(BAND_OIRT,k)) return;
    int i=matchCount++;
    while (i && matches[i-1].khz>k) {
      matches[i]=matches[i-1];
      --i;
    }
    matches[i]={b,k};
  };
  add(BAND_LW,LWLowEdgeSet,LWHighEdgeSet);
  add(BAND_MW,MWLowEdgeSet,MWHighEdgeSet);
  add(BAND_SW,SWLowEdgeSet,SWHighEdgeSet);
  add(BAND_OIRT,LowEdgeOIRTSet*10,HighEdgeOIRTSet*10);
  add(BAND_FM,LowEdgeSet*100,HighEdgeSet*100);
  add(BAND_AIR,AIRLowEdgeSet,AIRHighEdgeSet);
}
static void confirmMatch(int i) {
  if (i==matchCount) { back(); return; }
  if (i<0 || i>=matchCount) return;
  if (tuneKHz(matches[i].khz,matches[i].target)) back();
}
static int memPage,selectedSlot;
static bool deleting;
static String editName,memError;
static const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";
static int memRows() { return min(4,max(0,directory.size-4*memPage)); }
static int memPages() { return max(1,(directory.size+3)/4); }
static void showMem(int n) {
  indexStations();
  memPage=(n+memPages())%memPages();
  open(Memories);
  memError="";
}
static void finishMemory(const String &action,const String &name="") {
  int slot=action=="memAdd" ? directory.freeSlot : selectedSlot;
  if (!stationAction(action,slot,name)) {
    memError=slot<0 ? tr("Memory full","Pamięć pełna") : tr("Cannot apply","Błąd operacji");
    return;
  }
  if (action=="memTune" && !fromMenu) { open(Home); return; }
  int n=min(memPage,memPages()-1);
  for (int i=0;i<directory.size;i++) if (directory.ids[i]==slot) n=i/4;
  showMem(n);
  for (int i=0;i<memRows();i++) if (directory.ids[4*n+i]==slot) focus=1+i;
}
static int count() {
  byte list[10];
  switch(page) {
    case Bands: return bandCount+nShort;
    case Modes: return SelectorList(list);
    case FTMenu: return 3;
    case Filters: return widths();
    case Settings: return sizeof(mainPages)/sizeof(Page);
    case Tuning: return 5;
    case Calibrate:return 8;
    case CalSave:return 2;
    case WaterWidth:return radio.canBurstIQ()?IqWater::choices:7;
    case StepMenu:return stepOptions().count;
    case SystemMenu: return 6;
    case Hardware: return 10;
    case SqEdit: return 2;
    case Broadcast: return band<BAND_GAP ? 6 : 4;
    case Schedule: return 11;
    case GuideEdit: return 12;
    case GuideList: return Guide::scanning?0:Guide::count+int(Guide::page>0)+int(Guide::page+1<Guide::pages);
    case TypeCall: case TypeGrid: return 12;
    case Memories: return memRows()+3;
    case Manage: return 4;
    case Confirm: return 2;
    case Rename: return 40;
    case Audio: return WFMActive()?5:6;
    case ClockMenu: return 9;
    case ResetPass: return 2;
    case Network: return Deepena::passwordSaved() ? 3 : 2;
    case Keypad: return 12;
    case Matches: return matchCount;
    case Decoders: return 6;
    default: return 0;
  }
}
static String label(int i) {
  static const char *keys[]={"1","2","3","4","5","6","7","8","9","<","0","OK"};
  switch(page) {
    case Bands: return i<bandCount ? bandLabel(bands[i]) : shortcuts[i-bandCount].label;
    case Modes: return SelectorMode(i)==DEMOD_FT?"FT":DemodNames[SelectorMode(i)];
    case FTMenu: return DemodNames[DEMOD_FT+i];
    case Filters: return widthLabel(filters().id[i]);
    case Memories:
      if (!i) return directory.freeSlot<0 ? tr("Memory full","Pamięć pełna") : tr("+ Save current","+ Zapisz stację");
      if (i<=memRows()) return stationLabel(directory.ids[4*memPage+i-1]);
      return i==memRows()+1 ? tr("< Prev","< Wstecz") : tr("Next >","Dalej >");
    case Manage: return i==0 ? tr("Tune","Dostrój") : i==1 ? tr("Rename","Zmień nazwę") : i==2 ? tr("Replace","Zastąp") : tr("Delete","Usuń");
    case Confirm: return !i ? tr("Cancel","Anuluj") : deleting ? tr("Delete","Usuń") : tr("Replace","Zastąp");
    case Rename: return i==38 ? String("<") : i==39 ? String("OK") : i==36 ? String("_") : String(alphabet[i]);
    case Settings: return mainName(i);
    case WaterWidth:return widthName(i);
    case StepMenu:return stepName(i);
    case Calibrate:{
      const char *buttons[]={"-1 Hz","+1 Hz","-10 Hz","+10 Hz","-100 Hz","+100 Hz","0 Hz",tr("Save...","Zapisz...")};
      return buttons[i];
    }
    case CalSave:return i?tr("Confirm","Potwierdź"):tr("Cancel","Anuluj");
    case Tuning:
      if(i==4)return tr("Freq. offset","Korekta Hz");
      if(!i) return tr("Frequency","Częstotliwość");
      if(i==1) return String(tr("Step ","Krok "))+stepLabel();
      if(i==2) return second ? "VFO B > A" : "VFO A > B";
      return agcFast ? tr("SSB AGC fast","Szybkie AGC SSB") : tr("SSB AGC slow","Wolne AGC SSB");
    case Broadcast:
      if(i==5) return tr("Log station","Zapisz w logu");
      if(!i) return usRegion ? "Region US" : "Region EU";
      if(i==1) return StereoToggle ? "FM stereo" : "FM mono";
      return i==2 ? tr("Search stations","Szukaj stacji") : i==3 ? tr("Update EiBi+Aoki","Pobierz EiBi+Aoki") : tr("RDS stats","Statystyki RDS");
    case Hardware:return hardwareLabel(i);
    case SqEdit:return i?"+":"-";
    case SystemMenu:
      if(i==5) return tr("Hardware","Sprzęt");
      if(i==4) return tr("Language: EN","Język: PL");
      if(i==2) return String(tr("Light ","Jasność "))+ContrastSet+"%";
      return i==0 ? tr("Clock","Zegar") : i==1 ? "Wi-Fi / WWW" : tr("BAT (Wi-Fi pause)","BAT (pauza Wi-Fi)");
    case Audio:
      if(i==4) return sqText();
      if(i==5) return radio.nr?String("NR ")+int(radio.nr):String(tr("NR off","NR wył."));
      if(i==3) return localAutoSQ ? tr("Auto SQ on","Auto SQ wł.") : tr("Auto SQ off","Auto SQ wył.");
      return i==0 ? tr("Vol -","Ciszej") : i==1 ? tr("Vol +","Głośniej") : muted ? tr("Unmute","Włącz dźwięk") : tr("Mute","Wycisz");
    case Network: return i==2 ? tr("Reset password","Usuń hasło") : i ? tr("Setup","Konfiguruj") : wifi ? tr("Wi-Fi: on","Wi-Fi: wł.") : tr("Wi-Fi: off","Wi-Fi: wył.");
    case ResetPass: return i ? tr("Reset","Przywróć") : tr("Cancel","Anuluj");
    case ClockMenu: {
      const char *names[]={tr("DST off","Letni wył."),tr("DST EU","Letni EU"),tr("DST US","Letni US"),tr("RDS offset","Korekta RDS")};
      if (!i) return RadioClock::zone();
      if (i==1) return names[RadioClock::rule];
      if (i==2) return "- 15 min";
      if (i==3) return "+ 15 min";
      if (i==6) return tr("Set UTC","Ustaw UTC");
      if (i==7) return "- 0.1 s";
      if (i==8) return "+ 0.1 s";
      if (i==4) return RadioClock::localCT ? tr("CT = local","CT = lokalny") : "CT = UTC";
      return band>=BAND_GAP ? tr("FM required","Wybierz FM") : RadioClock::waiting() ? tr("Waiting CT","Czekam na CT") : tr("Sync RDS","Synchr. RDS");
    }
    case Matches: return String(i+1)+"  "+bandNames[matches[i].target]+"  "+matches[i].khz;
    case Schedule: {
      const char *bands[]={tr("All","Wszystkie"),"LW","MW","SW"};
      const char *days[]={tr("All","Wszystkie"),tr("Mon","Pn"),tr("Tue","Wt"),tr("Wed","Śr"),tr("Thu","Cz"),tr("Fri","Pt"),tr("Sat","So"),tr("Sun","Nd")};
      if(i<5) return String(guideName(i))+" "+guideValues[i];
      if(i==5) return String(tr("Band ","Pasmo "))+bands[Guide::filter.band];
      if(i==6) return String(tr("Day ","Dzień "))+days[Guide::filter.weekday+1];
      if(i==10) return dial()>30000000UL ? tr("Use LW/MW/SW","Ustaw LW/MW/SW") : String(tr("Use ","Użyj "))+((dial()+500)/1000)+" kHz";
      return i==7?tr("Search","Szukaj"):i==8?tr("Clear","Wyczyść"):tr("LW/MW sites","Stacje LW/MW");
    }
    case GuideList: return i<Guide::count ? Guide::hits[i].label : String(i==Guide::count && Guide::page>0?tr("< Prev","< Wstecz"):tr("Next >","Dalej >"));
    case GuideEdit:
      if(guideField>=2) return keys[i];
      // fall through
    case TypeCall: case TypeGrid:
      if(i<9) {
        String letters=FT::MultiTap::letters(i+1);
        if(i) letters.remove(letters.length()-1);
        else letters="/";
        return String(i+1)+" "+letters;
      }
      return keys[i];
    case Keypad: return keys[i];
    case Decoders:
      switch(i) {
        case 0: return String("CW ")+radio.cwPitch+" Hz";
        case 1: return radio.cwReverse ? "CW LSB" : "CW USB";
        case 2: return rttyMode==0 ? "45.45 / 170" : rttyMode==1 ? "50 / 450" : "75 / 170";
        case 3: return rttyReverse ? tr("RTTY reverse","RTTY odwr.") : tr("RTTY normal","RTTY zwykły");
        case 4: return tr("Call ","Znak ")+FT::call;
        default: return tr("Grid ","Lokator ")+FT::grid;
      }
    default: return "";
  }
}
static void entry(int key) {
  if(page==GuideEdit) {
    invalid=false;
    if(key==13) {
      String v=editor.text;
      int n=v.toInt();
      auto &f=Guide::filter;
      if(guideField==0) f.name=v;
      if(guideField==1) f.lang=v;
      if(guideField==2) {
        if(v.length() && (n<1 || n>30000)) { invalid=true; return; }
        f.freq=n;
      }
      if(guideField==3) {
        if(v.length() && (v.length()!=4 || n>=2400 || n%100>=60)) { invalid=true; return; }
        f.minute=v.length()?n/100*60+n%100:-1;
      }
      if(guideField==4) {
        time_t t=ClockRules::manualUtc(n,0);
        if(v.length() && (v.length()!=6 || !t)) { invalid=true; return; }
        f.day=t/86400;
      }
      guideValues[guideField]=v;
      back();
    } else if(guideField<2 || key==127) editor.press(key,millis());
    else if(key>=0 && key<=9) {
      int n=strlen(editor.text);
      if(n<6) { editor.text[n]='0'+key; editor.text[n+1]=0; }
    }
    return;
  }
  if (page==TypeCall || page==TypeGrid) {
    invalid=false;
    if (key==13) {
      String call=page==TypeCall ? String(editor.text) : FT::call;
      String grid=page==TypeGrid ? String(editor.text) : FT::grid;
      if (FT::configure(call,grid,FT::enabled && call.length() && grid.length())) back();
      else invalid=true;
    } else editor.press(key,millis());
    return;
  }
  if (page==Home && (key==127 || key==13)) return;
  if (page==Matches) {
    if (key==13) { confirmMatch(focus); return; }
    if (key>=1 && key<=matchCount) { confirmMatch(key-1); return; }
    if (key!=127) return;
    open(Keypad);
    focus=11;
  }
  if (!editing()) { open(Keypad); input=""; focus=11; }
  invalid=false;
  if (key==127) { if(input.length()) input.remove(input.length()-1); }
  else if (key==13) {
    if (manualDate) {
      if (input.length()!=6) { invalid=true; return; }
      if (manualDate<0) {
        if (!ClockRules::manualUtc(input.toInt(),0)) { invalid=true; return; }
        manualDate=input.toInt();
        input="";
      } else {
        time_t instant=ClockRules::manualUtc(manualDate,input.toInt());
        if (!instant) { invalid=true; return; }
        RadioClock::manual(instant);
        back();
      }
      return;
    }
    matchInput(input.toInt());
    if (!matchCount) invalid=true;
    else if (matchCount==1) confirmMatch(0);
    else {
      open(Matches);
      for (int i=0;i<matchCount;i++) if (visibleBand(matches[i].target)==visibleBand(band)) focus=i;
    }
  } else if (key>=0 && key<=9 && input.length()<6) input+=String(key);
}
static void adjustReceiver(int i) {
  switch(i) {
    case 0:
      radio.cwPitch=radio.cwPitch>=1000 ? 400 : radio.cwPitch+50;
      EEPROM.writeByte(EE_BYTE_CWPITCH,radio.cwPitch/10);
      break;
    case 1:
      radio.cwReverse=!radio.cwReverse;
      EEPROM.writeByte(EE_BYTE_CWREVERSE,radio.cwReverse);
      break;
    case 2:
      rttyMode=(rttyMode+1)%3;
      radio.rttyShift=rttyShifts[rttyMode];
      EEPROM.writeByte(EE_BYTE_RTTY_MODE,rttyMode);
      break;
    case 3:
      rttyReverse=!rttyReverse;
      EEPROM.writeByte(EE_BYTE_RTTYREVERSE,rttyReverse);
      break;
    case 4:
      agcFast=!agcFast;
      radio.setSSBAGC(agcFast);
      EEPROM.writeByte(EE_BYTE_AGC_FAST,agcFast);
      break;
    case 5: doStereoToggle(); return;
  }
  if (TextActive()) RetuneAM();
  EEPROM.commit();
}
static String updateError() {
  String error=EibiErrorDetail();
  if(!UI::polish) return error;
  static const char *const errors[][2]={
    {"Wi-Fi offline","Brak Wi-Fi"},{"Sync UTC (NTP/RDS)","Ustaw UTC przez NTP lub RDS"},
    {"Low RAM","Brak pamięci RAM"},{"SPIFFS full","Brak miejsca w SPIFFS"},
    {"EiBi incomplete","Niepełne dane EiBi"},{"Aoki incomplete","Niepełne dane Aoki"},
    {"Merge / SPIFFS","Błąd łączenia danych"},{"Invalid schedule","Błędny rozkład"},
    {"SPIFFS rename","Błąd zmiany nazwy pliku"}};
  for(auto &entry:errors) if(error==entry[0]) return entry[1];
  return error;
}
static void choose(int i) {
  if (i==count()) {
    if (page==Manage || page==Confirm || page==Rename) showMem(memPage);
    else back();
    return;
  }
  if (i<0 || i>=count()) return;
  focus=i;
  bool ok=false;
  switch(page) {
    case Bands:
      ok=i<bandCount ? command("band",bands[i]) : command("tune",shortcuts[i-bandCount].khz);
      break;
    case Modes:
      if(SelectorMode(i)==DEMOD_FT) { open(FTMenu); focus=activeFTMode(); return; }
      ok=command("mode",SelectorMode(i)); break;
    case FTMenu: ok=command("mode",DEMOD_FT+i); break;
    case Filters: ok=command("width",i); break;
    case Memories:
      if (!i) finishMemory("memAdd");
      else if (i<=memRows()) {
        selectedSlot=directory.ids[4*memPage+i-1];
        memError="";
        open(Manage);
      } else showMem(memPage+(i==memRows()+1 ? -1 : 1));
      return;
    case Manage:
      memError="";
      if (!i) finishMemory("memTune");
      else if (i==1) { editName=stationName(presets[selectedSlot]); open(Rename); }
      else { deleting=i==3; open(Confirm); }
      return;
    case Confirm:
      if (!i) { memError=""; open(Manage); }
      else finishMemory(deleting ? "memDelete" : "memReplace");
      return;
    case Rename:
      memError="";
      if (i==39) finishMemory("memName",editName);
      else if (i==38) {
        unsigned n=editName.length();
        if (n) {
          do { --n; } while(n && (editName[n]&0xc0)==0x80);
          editName.remove(n);
        }
      } else if (editName.length()<8) editName+=alphabet[i];
      return;
    case Settings:
      if(mainPages[i]==WaterToggle){
        if(!water && !hasWaterIQ())return;
        if(water){setWater(false);return;}
        if(!setWater(true)){notice=tr("Low memory","Brak pamięci");noticeAt=millis();open(Home);return;}
        open(Home);return;
      }
      if(mainPages[i]==Scope){
        if(!tunerLost && available()){open(Scope);zoom=0;beginSweep();}
      }
      else if(mainPages[i]==ThemeToggle)hardwareChange(0);
      else if(mainPages[i]==WaterWidth){open(WaterWidth);focus=widthIndex<unsigned(count())?widthIndex:0;}
      else if(mainPages[i]==StepMenu){open(StepMenu);focus=stepIndex();}
      else if(mainPages[i]==Memories) showMem(0);
      else open(mainPages[i]);
      return;
    case Calibrate:{
      if(millis()-trimOpened<400)return;
      static const int delta[]={-1,1,-10,10,-100,100};
      if(i<6)trimDraft=constrain(trimDraft+delta[i],-1000,1000);
      else if(i==6)trimDraft=0;
      else if(trimDraft!=radio.frequencyTrim[trimBand]){open(CalSave);trimOpened=millis();}
      else back();
      return;
    }
    case CalSave:{
      if(!i){back();return;}
      if(millis()-trimOpened<500)return;
      Preferences prefs;
      bool saved=prefs.begin("deepena",false);
      if(saved){
        saved=prefs.putInt(trimBand?"trim-vhf":"trim-hf",trimDraft)==sizeof(int);
        prefs.end();
      }
      if(!saved){notice=tr("Save failed","Błąd zapisu");noticeAt=millis();open(Home);return;}
      radio.frequencyTrim[trimBand]=trimDraft;
      if(!tunerLost && band>BAND_GAP && trimBand==int(band==BAND_AIR) && (SSBActive() || Demod()==DEMOD_SAM))RetuneAM();
      open(Tuning);focus=4;
      return;
    }
    case Tuning:
      if(i==4){
        trimBand=band==BAND_AIR;
        trimDraft=radio.frequencyTrim[trimBand];
        trimOpened=millis();
        open(Calibrate);
        return;
      }
      if(i==1){open(StepMenu);focus=stepIndex();return;}
      if(i==0) { entry(-1); return; }
      if(i==3) { adjustReceiver(4); return; }
      command("vfo",0);
      return;
    case WaterWidth:
      if(command("iqWidth",i))back();
      return;
    case StepMenu:
      if(command("stepSet",i))back();
      return;
    case Decoders:
      if(i<4) adjustReceiver(i);
      else {
        editor.begin((i==5?FT::grid:FT::call).c_str(),i==5);
        open(i==5?TypeGrid:TypeCall); focus=11; invalid=false;
      }
      return;
    case Broadcast:
      if(i==5) {logStation();return;}
      if(i==0) command("ptyRegion",!usRegion);
      else if(i==1) adjustReceiver(5);
      else if(i==3) {
        if(FTActive()) notice=tr("Switch off FT first","Najpierw wyłącz FT");
        else {
          auto progress=[](byte percent) {
            tft.fillRect(0,0,320,36,bg);
            tftPrint(ACENTER,"EiBi + Aoki  "+String(percent)+"%",160,9,teal,bg,16);
          };
          notice=UpdateSchedule(progress) ? "EiBi + Aoki  "+EibiSeason() : updateError();
        }
        noticeAt=millis();
        repaint=true;
      }
      else open(i==2?Schedule:RdsStats);
      return;
    case Hardware:hardwareChange(i);return;
    case SqEdit:adjustSQ(i?1:-1);return;
    case SystemMenu:
      if(i==5) open(Hardware);
      else if(i==0) open(ClockMenu);
      else if(i==1) open(Network);
      else if(i==2) {
        ContrastSet=ContrastSet>=100 ? 10 : min(100,ContrastSet+10);
        analogWrite(CONTRASTPIN,map(ContrastSet,0,100,15,255));
        EEPROM.writeByte(EE_BYTE_CONTRASTSET,ContrastSet);
        EEPROM.commit();
      } else if(i==4) {
        notice="";
        Preferences prefs;
        if(prefs.begin("deepena",false)) {
          if(prefs.putBool("ui-pl",!UI::polish)) UI::polish=!UI::polish;
          else notice=tr("Save failed","Błąd zapisu");
          prefs.end();
        } else notice=tr("Save failed","Błąd zapisu");
        noticeAt=millis();
        repaint=true;
      } else {
        pollBattery();
        notice=battery.mv ? String("BAT ")+battery.level+"%  "+String(battery.mv/1000.,2)+" V" : String("BAT?");
        noticeAt=millis();
        repaint=true;
      }
      return;
    case ClockMenu: {
      int q=RadioClock::quarters;
      if (i==1) command("dst",(RadioClock::rule+1)%4);
      else if (i==4) command("localCT",!RadioClock::localCT);
      else if (i==5) command("syncCT",0);
      else if (i==6) { entry(-1); manualDate=-1; }
      else if (i==7 || i==8) RadioClock::adjust(i==7 ? -100 : 100);
      else {
        q+=i==0 ? 4 : i==2 ? -1 : 1;
        command("zone",q>56 ? -48 : q< -48 ? 56 : q);
      }
      return;
    }
    case ResetPass:
      if (i) { Deepena::resetPassword(); open(Network); }
      else back();
      return;
    case Network:
      if (i==2) open(ResetPass);
      else if (i) portal();
      else {
        wifi=!wifi;
        EEPROM.writeByte(EE_BYTE_WIFI,wifi);
        EEPROM.commit();
        tryWiFi();
      }
      return;
    case Audio:
      if(i==4) {open(SqEdit);return;}
      if(i==5) { command("nr",(radio.nr+1)%(VoiceNR::maxLevel+1)); return; }
      if (i==3) {
        localAutoSQ=!localAutoSQ;
        EEPROM.writeByte(EE_BYTE_AUTOSQUELCH,localAutoSQ);
        EEPROM.commit();
      } else if (i==2) command("mute",!muted);
      else command("volume",VolSet+(i ? 1 : -1));
      return;
    case Matches: confirmMatch(i); return;
    case Schedule:
      if(i<5) {
        guideField=i;
        editor.begin(guideValues[i].c_str(),false);
        invalid=false; open(GuideEdit); focus=11;
      } else if(i==5) Guide::filter.band=(Guide::filter.band+1)%4;
      else if(i==6) Guide::filter.weekday=(Guide::filter.weekday+2)%8-1;
      else if(i==7 || i==9) { Guide::directory=i==9; open(GuideList); guideStart(); }
      else if(i==10 && dial()<=30000000UL) {
        Guide::filter.freq=(dial()+500)/1000;
        guideValues[2]=String(Guide::filter.freq);
        focus=7;
      }
      else if(i==8) { Guide::filter=Guide::Filter{}; for(auto &v:guideValues) v=""; }
      repaint=true;
      return;
    case GuideList:
      if(i>=Guide::count) {
        Guide::showPage(Guide::page+(i==Guide::count && Guide::page>0?-1:1));
        focus=0; repaint=true;
        return;
      }
      if(command("broadcastTune",Guide::hits[i].freq)) back();
      else { Guide::message=tr("Out of range","Poza zakresem"); repaint=true; }
      return;
    case GuideEdit: entry(i==9 ? 127 : i==10 ? 0 : i==11 ? 13 : i+1); return;
    case TypeCall: case TypeGrid:
    case Keypad: entry(i==9 ? 127 : i==10 ? 0 : i==11 ? 13 : i+1); return;
    default: return;
  }
  if (ok) open(Home);
}
static int columns() { return page==GuideList ? 1 : page==Schedule ? 2 : page==Rename ? 8 : page==Settings ? 2 : page==Keypad || page==TypeCall || page==TypeGrid || page==GuideEdit || page==Modes || page==FTMenu ? 3 : count()>9 ? 4 : count()>1 ? 2 : 1; }
static int gridTop() { return page==Network ? 130 : 36; }
static int cellHeight() {
  int rows=(count()+columns()-1)/columns();
  return rows ? min(64,(202-gridTop())/rows) : 1;
}
static Cell menuCell(int i) {
  if (page==Bands) return bandCell(i);
  if (page==Hardware) return {160*(i%2),36+33*(i/2),160,33};
  if (page==Schedule) return {160*(i%2),36+27*(i/2),160,27};
  if (page==GuideList) {
    if(i<Guide::count) return {0,36+i*26,320,26};
    return {i==Guide::count && Guide::page>0?0:160,166,160,36};
  }
  if (page==Memories) {
    if (i<=memRows()) return {0,36+i*27,320,27};
    return {(i-memRows()-1)*160,171,160,31};
  }
  int h=cellHeight(), cols=columns(), w=320/cols;
  if (page==Filters && band<BAND_GAP) return fmFilterCell(i,h);
  return {i%cols*w,gridTop()+i/cols*h,w,h};
}
static void tab(int n) {
  const Page tabs[]={Bands,Modes,Filters,Settings};
  if (n==1 && band<BAND_GAP) return;
  if (n==2 && FTActive()) { open(Spots); return; }
  open(tabs[n]);
  if(page==Modes || page==Filters) {
    for(int i=0;i<count();++i)
      if(page==Modes ? SelectorMode(i)==(FTActive()?DEMOD_FT:Demod()) : i==filters().index(BWset)) focus=i;
  }
}
static void touch(int x,int y) {
  if(page==Help) {
    if(y>=202 && x>=100 && x<220) back();
    else focus=(focus+(x<160?3:1))%4;
    return;
  }
  if(page==Scope) {
    if(y>=201) scopeAction(x/80+1);
    else if(y>=166)windowAt(span.at(x<160?span.last/6:span.last-span.last/6),span.at(x<160?span.last/6:span.last-span.last/6),true);
    else if(y<28)scopeAction(5);
    else cursor=constrain(((x-9)*span.last+150)/300,0,span.last);
  } else if(page==Spots) {
    if(y>=202 && x>=100 && x<220) back();
    else focus=constrain(focus+(x<160?1:-1),0,max(0,int(FT::count)-3));
  } else if(page==RdsStats) {
    if(y>=202 && x>=100 && x<220) back();
    else turnStats(x<160 ? -1 : 1);
  } else if(page!=Home) {
    if(y>=202) choose(count());
    else if(y>=gridTop()) {
      for (int i=0;i<count();i++) if (menuCell(i).contains(x,y)) { choose(i); break; }
    }
  } else if(y>=200) tab(x/80);
  else if(y<40) {
    if(x<65) tab(0); else if(x<130) command("vfo",0); else if(x<250) open(ClockMenu); else open(Network);
  } else if(y<94) entry(-1);
  else if(y<130) {
    if(x<85) tab(1); else if(x<215) tab(2); else {open(StepMenu);focus=stepIndex();}
  } else if (band<BAND_GAP && x>=117 && y>=153 && y<176) open(RdsStats);
  else if(y>=153 && hasWaterIQ() && !tunerLost){
    static uint32_t previousTap;
    if(previousTap && millis()-previousTap<300)return;
    previousTap=millis();
    notice="";
    if(!setWater(!water)){notice=tr("Low memory","Brak pamięci");noticeAt=millis();}
    repaint=true;
  }
  else open(Audio);
}

void poll() {
  if(mpx && (band>=BAND_GAP || millis()-capturedAt>3000)) {
    delete mpx;mpx=nullptr;mpxHz=0;
  }
  if(page==GuideList && Guide::scanning) {
    Guide::step();
    if(!Guide::scanning) { focus=0; repaint=true; }
  }
  // The interrupt accumulates encoder motion even during a tuner patch change.
  noInterrupts();
  int clicks=rotary ? rotaryclicks : 0;
  rotary=rotaryclicks=0;
  if(millis()-rotarytimer>20) rotarycounter=0;
  interrupts();
  int sqClicks=Physical::pollWheel();
  static ButtonPress press;
  int key=ReadButton(BANDBUTTON)==LOW ? 1 : ReadButton(MODEBUTTON)==LOW ? 2 :
          ReadButton(BWBUTTON)==LOW ? 3 : Physical::cfg.knob && ReadButton(ROTARY_BUTTON)==LOW ? 4 : 0;
  if(Physical::cfg.swap && (key==1 || key==3)) key=4-key;
  if (XDRGTKUSB || XDRGTKTCP) {
    if(sweepActive)finishSweep();
    if (page!=Home) open(Home);
    press.held=0;
    render();
    return;
  }
  if(sqClicks) adjustSQ(sqClicks);
  if (dirty && page>=Memories && page<=Rename) showMem(0);
  if ((key || clicks) && scandxmode) cancelDXScan();
  if ((key || clicks) && seek) seek=false;
  const int released=press.held;
  switch (press.poll(key,millis(),page==Home,band<BAND_GAP)) {
    case ButtonAction::Step: open(StepMenu);focus=stepIndex(); break;
    case ButtonAction::Settings: open(Settings); break;
    case ButtonAction::Stats: open(RdsStats); break;
    case ButtonAction::Log:logStation();break;
    case ButtonAction::Tap:
      if(page==Scope) scopeAction(millis()-press.started>=800 && released>=2?(released==3?5:4):released);
      else if(page==Home) tab(released-1);
      else if(page==Help || page==RdsStats || page==Spots || page==SqEdit) back();
      else if(released==1) choose(count());
      else if(released==2 || released==4) choose(focus);
      else open(Home);
      break;
    case ButtonAction::None: break;
  }
  if(clicks) {
    if(page==Help) focus=((focus-clicks)%4+4)%4;
    else if(page==SqEdit) adjustSQ(-clicks);
    else if(page==Scope) {panScope(-clicks);}
    else if(page==Spots) focus=constrain(focus+clicks,0,max(0,int(FT::count)-3));
    else if(page==RdsStats) turnStats(-clicks);
    else if(page==Home) {
      moveDial(-clicks);
      tunedNow();
    } else {
      int n=count()+1;
      focus=((focus-clicks)%n+n)%n;
    }
  }
  if(keypadpresent && millis()-keypadpolltimer>=25) {
    keypadpolltimer=millis();
    // The keypad shares Wire with FA81. Keep both of its transactions
    // together, after the sampler has restored the normal clock.
    Tuner_Lock();
    int num=GetNum();
    Tuner_Unlock();
    if(num>=0 && page!=Scope) entry(num);
  }
  if(Physical::cfg.touch && touch_detect) {
    uint16_t x,y;
    if(tft.getTouchRawZ()<=100) { firstTouchHandled=false; touch_detect=false; }
    else if(!firstTouchHandled && tft.getTouch(&x,&y) && x<320 && y<240) {
      firstTouchHandled=true;
      touch(x,y);
    }
  }
  render();
}
static void textStrip(int leftEdge,int y,int w,int height,const String &last,int width,int offset,uint16_t fg,uint16_t fill) {
  uint16_t palette[16];
  for (int i=0;i<16;i++) palette[i]=Smooth::blend(fg,fill,i);
  static uint16_t pixels[320*3];
  const auto &font=Smooth::body;
  tft.startWrite();
  for (int row=0;row<height;row+=3) {
    for (auto &pixel:pixels) pixel=fill;
    int x=width<=w-4 ? (w-width)/2 : 2-offset;
    for (uint16_t i=0;i<last.length() && x<w-2;) {
      const auto &g=Smooth::nextGlyph(font,last,i);
      int left=x+g.left, top=(height-16)/2+13+g.top;
      if (left+g.width>2) {
        for (int dy=max(row,top);dy<min(row+3,top+g.height);dy++) {
          for (int dx=max(2,left);dx<min(w-2,left+g.width);dx++) {
            int n=(dy-top)*g.width+dx-left;
            byte pair=font.alpha[g.offset+n/2];
            pixels[(dy-row)*w+dx]=palette[(n&1) ? pair&15 : pair>>4];
          }
        }
      }
      x+=g.advance;
    }
    tft.pushImage(leftEdge,y+row,w,min(3,height-row),pixels);
  }
  tft.endWrite();
}
static void field(int id,int x,int y,int w,int h,String s,uint16_t fg=ink,uint16_t fill=bg,int size=16) {
  static String last[54];
  static uint16_t colors[54], foreground[54];
  static int widths[54],offsets[54];
  static uint32_t started[54];
  bool changed=repaint || last[id]!=s || colors[id]!=fill || foreground[id]!=fg;
  if(changed) {
    last[id]=s;
    colors[id]=fill;
    foreground[id]=fg;
    widths[id]=tftTextWidth(s,size);
    started[id]=millis();
    offsets[id]=-1;
    tft.fillRoundRect(x,y,w,h,4,fill);
  }
  if(widths[id]>w-4) {
    // Use the full Latin font and scroll the entire value within its cell.
    int width=size==16?widths[id]:tftTextWidth(s,16);
    int offset=scrollOffset(width+320-w,millis()-started[id]);
    if(offset==offsets[id]) return;
    offsets[id]=offset;
    int height=min(21,h);
    textStrip(x,y+(h-height)/2,w,height,s,width,offset,fg,fill);
    return;
  }
  if(!changed) return;
  tftPrint(ACENTER,s,x+w/2,y+(h-size)/2,fg,fill,size);
}
// Draw in strips, with the background already composited, to avoid flashing
// a blank line between frames. The UTF-8 byte stream is never sliced.
static void radioText(int y,const String &message,int slot=0) {
  struct Scroll { String last; uint32_t started; int previous,width; bool ab; };
  static Scroll rows[4];
  auto &state=rows[slot];
  String &last=state.last;
  int &width=state.width;
  bool flag=!slot && (radio.rds.stationText.length() ? radio.rds.rtAB : radio.rds.rtAB32);
  if (repaint || last!=message || state.ab!=flag) {
    if (repaint || state.ab!=flag || !last.length() || !message.startsWith(last) || width<=316)
      state.started=millis();
    last=message;
    state.ab=flag;
    width=tftTextWidth(last,16);
    state.previous=-1;
  }
  int offset=scrollOffset(width,millis()-state.started);
  if (offset==state.previous) return;
  state.previous=offset;
  textStrip(0,y,320,21,last,width,offset,ink,bg);
}
static void renderRds() {
  const auto &r=radio.rds;
  String heading;
  if (!focus) {
    heading=String(usRegion ? "RBDS US" : "RDS EU")+(r.hasRDS ? "   SYNC" : tr("   No sync","   Brak synchr."));
    field(1,0,23,108,22,"PI "+piCode(),teal);
    field(2,108,23,110,22,r.stationName,teal);
    field(3,218,23,102,22,String("Rx ")+radio.processed_rdsblocks);
    String pty="PTY ";
    if (r.hasRDS && r.stationTypeCode<32) pty+=String(r.stationTypeCode)+" ";
    field(4,0,45,320,22,pty+ptyLabel(false,UI::polish)+(r.hasPTYN ? " / "+r.PTYN : String("")));
    radioText(67,detail());
    field(5,0,89,320,22,String("TP ")+int(r.hasTP)+"   TA "+int(r.hasTA)+"   "+(r.hasStereo?"Stereo":"Mono")+
          (r.hasRDSplus?"  RT+":"")+(r.hasEON?"  EON":"")+(r.hasTMC?"  TMC":""),teal);
    String info=String("ECC ")+(r.hasECC?r.ECCtext:String("--"))+"   LIC "+(r.hasLIC?r.LICtext:String("--"));
    if (r.hasAID) info+="   AID "+applicationIds();
    radioText(111,info,1);
    String identity=String("CT ")+(r.hasCT ? ctUtc() : String("--"))+"   "+r.stationNameLong;
    if (usRegion) identity+=" "+r.stationIDtext+" "+r.stationStatetext;
    if (r.hasPIN) identity+="   PIN "+programmePin();
    radioText(133,identity,2);
    String extra=r.RTContent1+" "+r.RTContent2;
    if (r.hasEnhancedRT) extra+="   "+r.enhancedRTtext;
    if (r.hasDynamicPTY) extra+=tr("   Dynamic PTY","   Dynamiczny PTY");
    if (r.hasArtificialhead) extra+="   AH";
    if (r.hasCompressed) extra+="   COMP";
    if (r.MS) extra+=r.MS==1 ? tr("   Music","   Muzyka") : tr("   Speech","   Mowa");
    radioText(155,extra,3);
    int dev=peakTenths();
    String peak=dev<0 ? String("--") : String(dev/10.0,1);
    field(9,0,177,320,23,String(tr("Dev ","Dew. "))+peak+" / "+referenceKHz()+" kHz    "+(usRegion?"75":"50")+" µs");
  } else if (focus==1) {
    const auto af=alternatives();
    heading=String("AF   MHz   (")+af.count+")";
    if (!af.count) field(1,0,78,320,34,tr("No AF","Brak AF"));
    else {
      for (int i=0;i<af.count;i++) {
        Cell c=afCell(i,af.count);
        field(1+i,c.x,c.y,c.w,c.h,String(af.freq[i]/100.0,2),((c.y-23)/c.h)%2 ? teal : ink);
      }
    }
  } else if(focus==2) {
    heading="MPX    0-75 kHz";
    if(captureMPX()) {
      for(int i=0;i<=150;i++) {
        int x=9+2*i,h=mpx->level[i]*2;
        uint16_t c=i==38 || i==76 || i==114 ? 0xFF40 : teal;
        if(h<140) tft.fillRect(x,27,2,140-h,panel);
        if(h) tft.fillRect(x,167-h,2,h,c);
        if(c!=teal) tft.fillRect(x,165,2,3,c);
      }
      field(1,0,169,320,29,"19 pilot    38 L-R    57 RDS    dBFS");
    } else {
      tft.fillRect(0,27,320,140,bg);
      field(1,0,169,320,29,tr("MPX unavailable","Brak MPX"));
    }
  } else {
    heading=String("RDS   ")+piCode()+"   Rx "+radio.processed_rdsblocks;
    for (int j=0;j<8;j++) {
      int index=(focus-3)*8+j;
      int x=(j%2)*160, y=29+(j/2)*43;
      char name[4];
      formatGroup(name,index);
      field(1+j*2,x+2,y,47,39,name,teal,panel);
      field(2+j*2,x+50,y,108,39,String(r.blockcounter[index]),ink,panel);
    }
  }
  field(0,0,0,320,23,heading+"     "+(focus+1)+"/"+statsPages,teal);
  field(51,2,204,96,34,"<",teal,panel);
  field(52,102,204,116,34,tr("Back","Powrót"),bg,teal);
  field(53,222,204,96,34,">",teal,panel);
}
static uint16_t spotColor(int kind) {
  const uint16_t colors[]={ink,0x67ed,0xfe05,0x7dff};
  const uint16_t dark[]={ink,0x0320,0x9900,0x0210};
  if(Physical::cfg.theme==1 || Physical::cfg.theme==3) return dark[kind];
  return colors[kind];
}
static void drawWater(int top,int height){
  uint16_t pixels[320];
  const uint16_t ramp[]={0x0000,0x000e,0x01bf,0x04bf,0x07ff,0x47f0,0xffe0,0xfc40,0xffff};
  tft.startWrite();
  for(int y=0;y<height;y++){
    auto row=water->history.line(y*Water::H/height);
    for(int x=0;x<320;x++){
      int v=row[x*Water::N/320];
      pixels[x]=Smooth::blend(ramp[(v>>5)+1],ramp[v>>5],(v&31)/2);
    }
    tft.pushImage(0,top+y,320,1,pixels);
  }
  tft.endWrite();
}
void render() {
  static byte previousBand=255;
  if (previousBand!=band) {
    previousBand=band;
    repaint=true;
    if(!fromMenu) open(Home);
  }
  static unsigned long last;
  if (!repaint && millis()-last<((page==Home && band<BAND_GAP) || (page==RdsStats && !focus) ? 70 : 140)) return;
  last=millis();
  static int prevAf=-1;
  if (page==RdsStats && focus==1) {
    int n=alternatives().count;
    if (prevAf!=n) repaint=true;
    prevAf=n;
  }
  if (repaint) {palette();tft.fillScreen(bg);}
  if(page==Help) {
    field(50,0,0,320,34,String(tr("HELP  ","POMOC  "))+(focus+1)+"/4",teal);
    for(int i=0;i<5;i++) field(i,2,36+32*i,316,30,helpLine(i),ink,panel);
    field(51,2,204,96,34,"<",teal,panel);
    field(52,102,204,116,34,tr("Back","Powrót"),bg,teal);
    field(53,222,204,96,34,">",teal,panel);
  } else if(page==Scope) {
    int16_t low=0,high=400;
    for(auto v:levels) if(v!=INT16_MIN) {low=min(low,v);high=max(high,v);}
    String value=levels[cursor]==INT16_MIN?String("--"):String(levels[cursor]/10.,1);
    field(0,0,0,320,27,String("RF ")+span.at(cursor)+" kHz  "+value+" dBuV"+(passMs?String("  ")+passMs+" ms":String("")),teal);
    constexpr int height=133;
    static uint8_t heights[Spectrum::points];
    static int oldCursor=-1,oldPoint=-1;
    tft.startWrite();
    for(int i=0;i<=150;i++) {
      int bin=(i*span.last+75)/150;
      int x=9+i*2,h=levels[bin]==INT16_MIN?0:(levels[bin]-low)*height/(high-low);
      if(!repaint && heights[i]==h && bin!=cursor && bin!=oldCursor && i!=oldPoint)continue;
      heights[i]=h;
      if(h<height)tft.fillRect(x,30,2,height-h,bin==cursor?0xFF40:panel);
      if(h)tft.fillRect(x,30+height-h,2,h,bin==cursor?0xFF40:teal);
    }
    oldCursor=cursor;
    oldPoint=sweepActive?point*150/span.last:-1;
    if(sweepActive)tft.fillRect(9+oldPoint*2,30,2,5,ink);
    tft.endWrite();
    field(1,0,166,320,30,String("< ")+span.first+"    "+span.step+tr(" kHz/step    "," kHz/krok    ")+span.at(span.last)+" >");
    const char *buttons[]={tr("Back","Powrót"),sweepActive?tr("Stop","Stop"):tr("Scan","Skanuj"),tr("Span","Zakres"),tr("Tune","Dostrój")};
    for(int i=0;i<4;i++) field(2+i,2+i*80,201,76,37,buttons[i],teal,panel);
  } else if (page==Spots) {
    focus=min(focus,max(0,int(FT::count)-3));
    field(0,0,0,320,21,FT::status(UI::polish)+"   "+FT::count,teal);
    for (int i=0;i<3;i++) {
      int id=1+3*i,y=22+i*60;
      int back=focus+2-i;
      bool ok=back<FT::count;
      auto &a=FT::get(back);
      field(id,0,y,320,20,ok?String(a.report.message):String(),ok?spotColor(a.kind()):ink,panel);
      field(id+1,0,y+20,320,20,ok?a.info():String());
      field(id+2,0,y+40,320,20,ok?a.geo()+"  "+String(a.dial/1000000.,5):String(),teal);
    }
    field(51,2,204,96,34,"<",teal,panel);
    field(52,102,204,116,34,tr("Back","Powrót"),bg,teal);
    field(53,222,204,96,34,">",teal,panel);
  } else if (page==RdsStats) renderRds();
  else if (page!=Home) {
    const char *titles[]={"",tr("BAND","PASMO"),tr("MODE","EMISJA"),tr("BW / kHz","FILTR / kHz"),"DEEPENA",tr("AUDIO","DŹWIĘK"),tr("NETWORK","SIEĆ"),tr("FREQUENCY","CZĘSTOTLIWOŚĆ"),tr("DECODERS","DEKODERY"),"",tr("SELECT   /   kHz","WYBIERZ   /   kHz"),tr("MEMORY","PAMIĘĆ"),"","","",tr("CLOCK","ZEGAR"),tr("Reset WWW password?","Usunąć hasło WWW?"),"",tr("TUNING","STROJENIE"),tr("Call","Znak"),tr("Grid","Lokator"),"EiBi",tr("BROADCAST","RADIOFONIA"),"SYSTEM","FT","","",tr("HARDWARE","SPRZĘT"),"","SQ",tr("Tuning step","Krok strojenia"),tr("I/Q span","Zakres I/Q"),tr("Offset","Korekta"),tr("Save?","Zapisać?")};
    static_assert(sizeof(titles)/sizeof(char*)==CalSave+1,"Menu titles");
    String title=titles[page];
    if(page==Calibrate || page==CalSave)
      title+=String(trimBand?" VHF  ":" LF/MF/HF  ")+(trimDraft>0?"+":"")+trimDraft+" Hz";
    if(page==SqEdit) title=Physical::cfg.source==Physical::Pot?String("POT  ")+sqText():sqText();
    if(page==GuideEdit) title=guideName(guideField);
    if(page==GuideList) title=Guide::message;
    if(page==Schedule) title=String("EiBi + Aoki  ")+EibiSeason()+"  "+EibiUpdated();
    if (page==Memories) title+="  "+String(directory.size)+"/99     "+String(memPage+1)+"/"+String(memPages());
    if (page==Manage || page==Confirm) title=stationLabel(selectedSlot);
    if (page==Rename) title=tr("Name   ","Nazwa   ")+editName+"|";
    if (page>=Memories && page<=Rename && memError.length()) title=memError;
    if(page==ClockMenu) title+="  "+RadioClock::stamp(time(nullptr),false)+" UTC  "+(RadioClock::waiting() ? "RDS..." : RadioClock::source);
    if(page==Audio) title+="   "+String(int(VolSet))+" dB";
    if((page==SystemMenu || page==Broadcast) && notice.length() && millis()-noticeAt<3500) title=notice;
    if(page==Settings) title+="   " DEEPENA_VERSION;
    if(page==TypeCall || page==TypeGrid || page==GuideEdit) {
      title+=String(invalid?" ?  ":"  ")+editor.text+(editor.cycling(millis())?"_":"|");
    }
    if(page==Keypad) {
      title=invalid ? String(tr("Out of range","Poza zakresem")) : input+tr("  /  Enter","  /  Wpisz");
      if (manualDate && !invalid) title=String(manualDate<0 ? tr("UTC YYMMDD   ","UTC RRMMDD   ") : tr("UTC HHMMSS   ","UTC GGMMSS   "))+input;
    }
    if(!count() && page!=GuideList) title+="   /   AUTO";
    field(50,0,0,320,34,title,teal);
    if(page==Network) {
      field(48,0,40,320,38,wifi && WiFi.status()==WL_CONNECTED ? WiFi.localIP().toString() : String(tr("Offline","Brak sieci")),ink,bg,28);
      field(49,0,86,320,32,Deepena::passwordSaved() ? String(tr("deepena  /  Password saved","deepena  /  Hasło zapisane")) : String("deepena   /   PIN  ")+Deepena::debugPin());
    }
    for(int i=0;i<count();i++) {
      bool selected = (page==Bands && i<bandCount && bands[i]==visibleBand(band))
                   || (page==Modes && SelectorMode(i)==(FTActive()?DEMOD_FT:Demod()))
                   || (page==FTMenu && FTActive() && i==activeFTMode())
                   || (page==WaterWidth && i==widthIndex)
                   || (page==StepMenu && i==stepIndex())
                   || (page==Filters && BWset==filters().id[i]);
      Cell cell=menuCell(i);
      field(i,cell.x+2,cell.y,cell.w-4,cell.h-3,label(i),
            focus==i?(Physical::cfg.theme==3?ink:bg):selected?teal:ink,focus==i?(Physical::cfg.theme==3?0xf557:teal):panel);
    }
    field(51,2,204,316,34,tr("Back","Powrót"),focus==count()?bg:ink,focus==count()?teal:panel);
  } else {
    char digits[16];
    time_t now=time(nullptr);
    String bat="BAT?";
#ifdef DEEPELEC_DP_66X
    if(battery.mv) bat=String(battery.stale(millis())?"~":battery.rising?"+":"")+String(battery.level)+"%";
#endif
    static const struct { unsigned lo,hi; const char *name; } ranges[]={
      {1810,2000,"160 m"},{3500,3800,"80 m"},{5351,5367,"60 m"},{7000,7200,"40 m"},
      {10100,10150,"30 m"},{14000,14350,"20 m"},{18068,18168,"17 m"},{21000,21450,"15 m"},
      {24890,24990,"12 m"},{28000,29700,"10 m"},{108100,137000,"AIR"},{144000,146000,"2 m"}
    };
    const char *name=bandNames[band];
    unsigned khz=dial()/1000;
    for(const auto &range:ranges) if(khz>=range.lo && khz<=range.hi) name=range.name;
    field(0,0,0,65,39,name,teal);
    field(1,65,0,65,39,second?"VFO B":"VFO A",bg,teal);
    field(2,130,0,120,20,RadioClock::stamp(now,false)+" UTC");
    field(19,130,20,120,20,RadioClock::stamp(now,true)+" LOC",teal);
    bool low=battery.mv && battery.level<=10;
    field(3,250,0,70,20,bat,low ? TFT_RED : ink);
    field(20,250,20,70,20,battery.mv?String(battery.mv/1000.,2)+"V":String("--"),teal);
    unsigned long hz=dial();
    formatDial(digits,hz);
    field(4,0,40,268,53,digits,ink,bg,48);
    field(5,268,40,52,53,"MHz",teal);
    field(7,3,95,80,32,modeLabel(),teal,panel);
    field(8,87,95,126,32,widthLabel(BWset,true),ink,panel);
    field(9,217,95,100,32,stepLabel(),ink,panel);
    int level=SStatus/10, s9=hz<30000000 ? 34 : 14;
    int bars=constrain((level-s9+54)/3,0,30);
    static int prev;
    if(repaint || prev!=bars) for(int i=0;i<30;i++)
      tft.fillRect(6+6*i,137,4,10,i>=bars?panel:i<18?0x672c:0xfd26);
    prev=bars;
    String strength=level>s9 ? String("9+")+(level-s9) : String("S")+constrain((level-s9+54)/6,0,9);
    field(10,190,129,130,24,strength+"  "+level+" dBuV");
    String line=station();
    if (millis()-noticeAt>=2000 && notice.length()) notice="";
    static bool hadWater=false;
    bool show=waterTone()>=0 && !tunerLost && !notice.length();
    if(hadWater!=show){repaint=true;tft.fillRect(0,153,320,Water::H,bg);hadWater=show;}
    if(show){
      static unsigned lastRow;
      if(repaint || lastRow!=water->history.serial){
        drawWater(153,Water::H);
        if(iqStreamMode()>=0){
          int half=water->span;
          int tick=half>=10000?5000:half>=5000?2000:half>=2500?1000:half>=1000?500:half>=500?250:125;
          if(half)for(int f=0;f<half;f+=tick){
            int dx=f*160/half;
            tft.fillRect(160+dx,153,1,f?3:6,TFT_WHITE);
            if(f)tft.fillRect(160-dx,153,1,3,TFT_WHITE);
          }
          if(half && water->iq.alias){
            int x=constrain(160+water->iq.aliasHz*160/half,3,316);
            tft.fillRect(x-3,153,7,4,TFT_RED);
          }
        }
        lastRow=water->history.serial;
      }
    }else{
      if (tunerLost) field(11,2,153,316,22,line,TFT_RED);
      else if (band<BAND_GAP) {
        field(11,2,153,115,22,line.length()?line:"PS --",teal);
        field(18,117,153,105,22,"PI "+piCode(),ink);
        field(12,222,153,96,22,ptyLabel(true,UI::polish),teal);
      } else if (!TextShown() && band<=BAND_SW) radioText(153,line.length()?line:String("Deepena  /  SQ5NO"),1);
      else field(11,2,153,316,22,line.length()?line:"Deepena  /  SQ5NO",FTActive() && FT::count ? spotColor(FT::get(0).kind()) : teal);
      if ((band<BAND_GAP || (band<=BAND_SW && !TextShown())) && !tunerLost) radioText(176,notice.length() ? notice : detail());
      else field(13,0,176,320,22,notice.length() ? notice : detail());
    }
    const char *tabs[]={tr("BAND","PASMO"),tr("MODE","EMISJA"),FTActive()?tr("SPOTS","SPOTY"):tr("BW","FILTR"),"MENU"};
    for(int i=0;i<4;i++) field(14+i,2+i*80,201,76,37,tabs[i],i==1 && band<BAND_GAP ? 0x7BEF : teal,panel);
  }
  repaint=false;
}
}
