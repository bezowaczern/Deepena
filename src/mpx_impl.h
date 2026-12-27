#pragma once
// Reuse the FM deviation hook. A snapshot stops copying by itself, so no
// patch reload, bus overclock, RDS2 takeover or continuous background capture.
static Spectrum::Mpx *mpx=nullptr;
static uint32_t capturedAt,mpxHz;
static bool captureMPX() {
  if(band>=BAND_GAP || sweepActive || !available() || tunerLost || Tuner_Rds2_Active()) return false;
  if(mpx && mpxHz==dial() && millis()-capturedAt<220) return true;
  if(!mpx) mpx=new(std::nothrow) Spectrum::Mpx;
  if(!mpx) return false;
  static_assert(MPX_SAMPLES==512,"MPX length");
  bool fast=Data_Accelerator;
  Data_Accelerator=true;
  Tuner_MPX_Start();
  delay(5);
  unsigned long rate=0;
  bool ok=Tuner_MPX_Ready(rate);
  for(int i=0;ok && i<512;i+=8) ok=Tuner_MPX_Read(i,mpx->samples+i);
  Data_Accelerator=fast;
  if(!ok) {mpxHz=0;return false;}
  mpx->compute(rate);
  capturedAt=millis();
  mpxHz=dial();
  return true;
}
String mpxData() {
  if(!captureMPX()) return "[]";
  String out="[";
  out.reserve(480);
  for(int i=0;i<Spectrum::points;++i) {
    if(i) out+=',';
    out+=String(int(mpx->level[i]));
  }
  return out+"]";
}
