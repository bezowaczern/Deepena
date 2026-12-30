#pragma once
#include "audio_patch102.h"
namespace Audio102 {
static unsigned applied=0,clockRate=0;
static bool put(uint16_t a,uint16_t v){
  return Dsp102::write(a,v) && Dsp102::check(a,v);
}
static bool bypass(){
  applied=clockRate=0;
  return put(enable,0) || put(enable,0);
}
static bool verified=false;
static uint16_t literal(unsigned i){
  auto p=pPatchBytes102+6*(962+i)+2;
  return (uint16_t(pgm_read_byte(p))<<8)|pgm_read_byte(p+1);
}
static bool init(){
  verified=false;
  // P[962..1001] in the *unmodified* vendor image contain the literals.
  // Readback is checked after the memory read command has been unlocked.
  for(unsigned i=0;i<40;i++){
    if(!Dsp102::write(0x16e3+i,literal(i)))return false;
  }
  return Dsp102::write(enable,0);
}
static bool load(unsigned edgeHz,unsigned fs){
  if(edgeHz<900 || edgeHz>6000 || !Dsp102::check(0xdb3,0) || !Dsp102::check(0xdd8,0))return false;
  if(!verified){
    for(unsigned i=0;i<40;i++)if(!Dsp102::check(0x16e3+i,literal(i)))return false;
    verified=true;
  }
  int16_t q[taps];
  design(edgeHz,fs,q);
  for(unsigned i=0;i<taps;i++){
    if(!put(delayBase+i,0) || !put(coeff(i),uint16_t(q[i])))return false;
  }
  if(!put(witness,0) || !put(enable,1))return false;
  // Require a new completion marker from the audio tail, not just
  // successful I2C writes. Check both correction list boundaries.
  return Dsp102::check(witness,1) && Dsp102::check(0xdd8,0) && Dsp102::check(0xdb3,0);
}
static bool configure(unsigned hz){
  TunerGuard lock;
  if(!Dsp102::active)return !hz;
  if(!hz)return bypass();
  uint16_t osc;
  bool ok=Tuner_Read_Memory_Now(0x0cdc,osc);
  unsigned fs=ok && osc==1?42188:40625;
  if(ok && applied==hz && clockRate==fs && Dsp102::check(enable,1))return true;
  if(!bypass() || !ok || !load(hz,fs)){
    bypass();
    return false;
  }
  applied=hz;clockRate=fs;
  return true;
}
}
bool Tuner_Audio_Filter(unsigned hz){return Audio102::configure(hz);}
