#pragma once
#include "iq_water.h"
#include "iq_dsp102.h"
// Only the shared demodulator patch has this FA81 handler. The normal FM
// and polar patches keep their four consecutive reads for MPX/RDS2.
// Preserve the command prologue and first X read (phase via caller pointer).
// Replace reads 2..4 with pointer := detector amplitude, literal "IQ" in
// result register 3 during pointer latency, and X read into result register 2.
// V205 returns in its last instruction. V102 retains its ROM epilogue at 632.
static const PatchWord probe205[]={
  {938,{0xF0,0x00,0x05,0x33,0x60,0x09}},
  {939,{0xF0,0x00,0x49,0x51,0x60,0x03}},
  {940,{0xF0,0x00,0x00,0x12,0xD0,0x08}}
};
static const PatchWord probe102[]={
  {629,{0xF0,0x00,0x05,0x1A,0x60,0x09}},
  {630,{0xF0,0x00,0x49,0x51,0x60,0x03}},
  {631,{0xF0,0x00,0x00,0x12,0xF0,0x00}}
};

static IqProbe::Result readPolarPair(bool v102,uint16_t address,IqProbe::Sample &s,unsigned bytes=8){
  if(v102 && Dsp102::active){
    uint8_t words[8];
    uint32_t first=micros();
    if(!Dsp102::read4(Dsp102::mirror,words))return IqProbe::Bus;
    s={uint32_t(first+(micros()-first)/2),Dsp102::unpack(words),Dsp102::unpack(words+2)};
    return IqProbe::OK;
  }
  uint8_t cmd[]={0xfa,0x81,1,0,uint8_t(v102?16:0),highByte(address),lowByte(address)},b[8];
  uint32_t start=micros();
  Wire.beginTransmission(tefAddress);
  Wire.write(cmd,sizeof(cmd));
  if(Wire.endTransmission()!=0 || !Tuner_ReadBuffer(b,bytes))return IqProbe::Bus;
  s.us=start+(micros()-start)/2;
  return IqProbe::parse(b,s);
}
static IqProbe::Result probeReference(bool v102){
  using namespace IqProbe;
  if(v102 && Dsp102::active)return Dsp102::reference()?IqProbe::OK:Reference;
  const uint16_t oscillator=v102?0x0cdc:0x0d75;
  uint16_t ref;
  if(!Tuner_Read_Memory_Now(oscillator,ref))return Bus;
  Sample s;
  Result r=readPolarPair(v102,oscillator,s);
  if(r!=IqProbe::OK)return r;
  if(s.phase!=ref)return Reference;
  // Read amplitude twice within a single DSP invocation before accepting
  // any phase/amplitude tuples. Allow a frame boundary during the check.
  unsigned matches=0;
  for(unsigned n=0;n<8;n++){
    r=readPolarPair(v102,v102?0x051a:0x0533,s);
    if(r!=IqProbe::OK)return r;
    if(s.phase==s.amplitude && s.amplitude!=0 && s.amplitude!=65535)++matches;
  }
  return matches<4?Duplicate:IqProbe::OK;
}
static IqProbe::Result probeBlock(bool v102,IqProbe::Capture &block){
  using namespace IqProbe;
  auto r=probeReference(v102);
  if(r!=IqProbe::OK)return r;
  uint32_t start=micros(),origin=0;
  for(unsigned n=0;n<count;n++){
    if(micros()-start>450000)return Timeout;
    Sample &v=block.data[n];
    r=readPolarPair(v102,v102?0x04f6:0x050f,v);
    if(r!=IqProbe::OK)return r;
    if(!n)origin=v.us;
    v.us-=origin;
  }
  return block.check();
}
template<class Reader>
static IqProbe::Result withIQ(byte tef,bool fast,Reader read){

  using namespace IqProbe;
  if(tef!=102 && tef!=205)return Unsupported;
  TunerGuard guard;

  uint16_t saved=0,actual=0;
  constexpr uint16_t vector=0x1923,handler=0x63a7;
  if(tef==205 && !Tuner_Read_Memory_Now(vector,saved))return Bus;
  const bool change=tef==205 && saved!=handler;
  if(change)Tuner_Write_Memory(vector,handler);
  Result result=Bus;
  if(!change || (Tuner_Read_Memory_Now(vector,actual) && actual==handler)){
    const uint32_t clock=Wire.getClock();
    if(!fast || Wire.setClock(1000000))result=read(tef==102);
    if(fast && !Wire.setClock(clock)){
      Wire.setClock(400000);
      result=Restore;
    }
  }
  if(change){
    for(int attempt=0;attempt<2;attempt++){
      Tuner_Write_Memory(vector,saved);
      if(Tuner_Read_Memory_Now(vector,actual) && actual==saved)return result;
    }
    return Restore;
  }
  return result;
}

IqProbe::Result Tuner_ProbeIQ(byte tef,IqProbe::Capture &block,bool fast){
  block.tef=tef;
  return withIQ(tef,fast,[&](bool v102){return probeBlock(v102,block);});
}

// One complete transform per bus reservation. Never splice across UI or
// status transactions. The guard restores the previous clock on every exit.
static IqProbe::Result streamWindow(byte tef,IqProbe::Sample *out,bool validate,unsigned extra){
  return withIQ(tef,true,[&](bool v102){
    if(validate){
      auto status=probeReference(v102);
      if(status!=IqProbe::OK)return status;
    }
    // Only the first three words carry phase, amplitude and IQ marker.
    // Retry a failed short transfer as a fresh full window on the next pass.
    static unsigned bytes=6;
    const uint32_t started=micros();
    for(unsigned i=0;i<IqWater::n;i++){
      if(micros()-started>48000u)return IqProbe::Timeout;
      if(i && extra)delayMicroseconds(extra);
      auto status=readPolarPair(v102,v102?0x04f6:0x050f,out[i],bytes);
      if(status!=IqProbe::OK){
        bytes=8;
        return status;
      }
    }
    return IqProbe::OK;
  });
}
