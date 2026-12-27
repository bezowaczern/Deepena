#pragma once
// Included in Console. Slot numbers are stable, the index is display order only.
static Stations::Index<EE_PRESETS_CNT> directory;
static unsigned revision=1;
static bool dirty=true;
void stationsChanged() { ++revision; dirty=true; }
static void indexStations() {
  if (!dirty) return;
  directory.build(presets);
  dirty=false;
}
static String stationName(const mem &p) {
  char name[9]={};
  memcpy(name,p.RDSPS,8);
  String text(name);
  // A legacy preset may end in half of a UTF-8 character.
  for (unsigned i=0;i<text.length();) {
    byte c=text[i];
    int n=c<128 ? 1 : c>=194 && c<224 ? 2 : c>=224 && c<240 ? 3 : c>=240 && c<245 ? 4 : 0;
    if (!n || i+n>text.length()) return text.substring(0,i);
    for (int j=1;j<n;j++) if ((text[i+j]&192)!=128) return text.substring(0,i);
    i+=n;
  }
  text.trim();
  return text;
}
static String stationLabel(int slot) {
  const mem &p=presets[slot];
  char freq[16];
  formatDial(freq,Stations::hz(p));
  String label=String(slot+1)+"  "+(p.band<=BAND_AIR ? bandNames[p.band] : "?")+" "+freq;
  if (p.band>BAND_GAP && p.demod<=DEMOD_FT2) label+=" "+String(DemodNames[p.demod]);
  return label+"  "+stationName(p);
}
static void stagePreset(int slot,const mem &p) {
  EEPROM.writeByte(EE_PRESETS_BAND_START+slot,p.band);
  EEPROM.writeUInt(EE_PRESETS_FREQUENCY_START+4*slot,p.frequency);
  EEPROM.writeByte(EE_PRESET_BW_START+slot,p.bw);
  EEPROM.writeByte(EE_PRESET_MS_START+slot,p.ms);
  EEPROM.writeByte(EE_PRESET_DEMOD_START+slot,p.demod==255 ? 0 : p.demod+1);
  EEPROM.writeByte(EE_PRESET_FINE_START+slot,p.fine);
  EEPROM.writeBytes(EE_PRESETS_RDSPI_START+5*slot,p.RDSPI,5);
  EEPROM.writeBytes(EE_PRESETS_RDSPS_START+9*slot,p.RDSPS,9);
}
static bool writePreset(int slot,const mem &p) {
  stagePreset(slot,p);
  if (!EEPROM.commit()) {
    stagePreset(slot,presets[slot]);
    return false;
  }
  presets[slot]=p;
  stationsChanged();
  indexStations();
  return true;
}
static bool recall(const mem &p) {
  if (!BandSelectable(p.band) || p.frequency>400000) return false;
  bool fm=p.band<BAND_GAP;
  long k=fm ? Stations::hz(p)/1000 : p.frequency;
  if (!inRange(p.band,k)) return false;
  if (!fm && p.demod!=255 && !supportsMode(p.band,p.demod,radio.hasSAM(),radio.hasToneFilter())) return false;
  finestep=false;
  if (!tuneKHz(k,p.band)) return false;
  if (fm) {
    StereoToggle=p.ms;
    radio.setMono(!StereoToggle);
    EEPROM.write(EE_BYTE_STEREO,StereoToggle);
  } else {
    if (p.demod!=255 && !changeMode(p.demod)) return false;
    frequency_AM=k;
    if (band==BAND_AIR) frequency_AIR=k;
    byte fine=p.fine<100 ? p.fine : 0;
    if (FineActive()) radio.SetFreqFine(k,fine);
    else if (band==BAND_AIR) {
      if (fine && Demod()==DEMOD_AM) {
        finestep=true;
        stepsize=0;
        EEPROM.write(EE_BYTE_STEPSIZE,0);
      }
      radio.SetFreqAIR(k,fine ? fine : -1);
    }
  }
  BWset=p.bw;
  doBW();
  tunedNow();
  return true;
}
static bool stationAction(const String &action,int slot,String name) {
  indexStations();
  bool adding=action=="memAdd";
  if (adding) slot=directory.freeSlot;
  if (slot<0 || slot>=EE_PRESETS_CNT) return false;
  if (!adding && (!presets[slot].frequency || presets[slot].frequency==UINT32_MAX)) return false;
  if (action=="memTune") return recall(presets[slot]);
  mem p{};
  p.band=BAND_FM;
  p.demod=255;
  p.ms=true;
  if (action=="memDelete") return writePreset(slot,p);
  name.trim();
  if (action=="memName") {
    p=presets[slot];
  } else if (adding || action=="memReplace") {
    p.band=band;
    p.bw=BWset;
    p.ms=StereoToggle;
    if (band<BAND_GAP) {
      p.frequency=dial()/10000;
      p.fine=dial()/1000%10;
      if (radio.rds.hasRDS && radio.rds.piLocked) piCode().toCharArray(p.RDSPI,5);
      if (!name.length() && radio.rds.hasRDS) {
        radio.rds.stationName.toCharArray(p.RDSPS,9);
        name=stationName(p);
      }
    } else {
      p.frequency=frequency_AM;
      p.demod=Demod();
      p.fine=FineActive() || AirHundredHz() ? radio.fine : 0;
    }
  } else return false;
  if (name.length()>8) return false;
  for (unsigned i=0;i<name.length();i++) if (byte(name[i])<32) return false;
  memset(p.RDSPS,0,sizeof p.RDSPS);
  name.toCharArray(p.RDSPS,9);
  return stationName(p)==name && writePreset(slot,p);
}
bool remoteStation(const String &action,long number,const String &name,const String &version) {
  if (remoteBusy() || version!=String(revision) || number<0 || number>EE_PRESETS_CNT) return false;
  return stationAction(action,number-1,name);
}
static void listStations(String &s,const String &version) {
  s+=",\"memRev\":";
  s+=String(revision);
  if (version==String(revision)) return;
  indexStations();
  s+=",\"stations\":[";
  for (int i=0;i<directory.size;i++) {
    int id=directory.ids[i];
    if (i) s+=',';
    s+="["+String(id+1)+","+quote(stationLabel(id))+","+quote(stationName(presets[id]))+"]";
  }
  s+=']';
}
