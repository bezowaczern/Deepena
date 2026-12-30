#pragma once
// Experimental V102, shared HF patch ONLY. The VHF patch needs 673..682
// and 712..717. Keep the base FA81 sub 16 reader at 622..632 (4 X words).
// X:1ec9..1fcc is the FM deviation + MPX area. The overlapping V102
// RDS2 ring (1f80..1fff) is also idle under the HF SSB patch.
// Entry 29 stays disabled until the host has verified a zero count.
// P address = 3800h + patch index. Branch after ssbPatch102[414], with
// r0=amplitude and r1=phase. r3 and r5 are overwritten at 416 and 418.
// Reuse the MPX pointer, test/decrement and postincrement store sequence
// (basePatch102 97,109,113..117,648,651..652) without the audio packing.
static const PatchWord burst102[]={
  {415,{0xf0,0x00,0x3a,0x87,0xd0,0x80}}, // -> 647
  {647,{0xf0,0x00,0x1e,0xc9,0x60,0x08}}, // mirror for single-pair diagnostics
  {648,{0xf0,0x00,0x70,0x00,0xf0,0x00}},
  {649,{0xf0,0x00,0x30,0x01,0xf0,0x00}},
  {650,{0xf0,0x00,0x30,0x80,0xf0,0x00}},
  {651,{0xf0,0x00,0x1e,0xcb,0x60,0x08}}, // r8 = control
  {652,{0xf0,0x00,0x70,0x00,0xf0,0x00}},
  {653,{0xf0,0x00,0x20,0x09,0xf0,0x00}}, // r9 = next
  {654,{0xf0,0x00,0x3a,0xa1,0xd0,0x80}}, // -> 673
  {673,{0xf0,0x00,0x20,0x83,0xf0,0x00}}, // r3 = remaining pairs
  {674,{0xf0,0x00,0x70,0x00,0xf0,0x00}},
  {675,{0x90,0xc3,0x70,0x00,0xf0,0x00}},
  {676,{0xf0,0x00,0x3a,0xc8,0xd1,0x80}}, // idle -> 712
  {677,{0x5f,0xf5,0x70,0x00,0xf0,0x00}},
  {678,{0x9e,0xfb,0x70,0x00,0xf0,0x00}},
  {679,{0xf0,0x00,0x10,0x11,0xf0,0x00}}, // phase -> X[r9++]
  {680,{0xf0,0x00,0x10,0x10,0xf0,0x00}}, // amplitude -> X[r9++]
  {681,{0xf0,0x00,0x30,0x09,0xf0,0x00}}, // commit pointer before count
  {682,{0xf0,0x00,0x3a,0xbc,0xd0,0x80}}, // -> 700
  {700,{0xf0,0x00,0x30,0x83,0xf0,0x00}},
  {701,{0xf0,0x00,0x3a,0xc8,0xd0,0x80}},
  {712,{0xf0,0x00,0x05,0x1a,0x60,0x08}}, // restore detector registers
  {713,{0xf0,0x00,0x04,0xf6,0x60,0x09}},
  {714,{0xf0,0x00,0x20,0x22,0xf0,0x00}}, // displaced 415
  {715,{0xf0,0x00,0x39,0xa0,0xd0,0x80}}  // -> 416
};

namespace Dsp102 {
constexpr uint16_t mirror=0x1ec9,ptr=0x1ecb,left=0x1ecc,base=0x1ecd;
constexpr unsigned pairs=IqProbe::burstCount;
constexpr unsigned endWord=base+2*pairs;
static_assert(pairs%2==0 && endWord<=0x1fff,"DSP data and guard must fit");
static bool active=false;
static bool write(uint16_t addr,uint16_t value){
  uint8_t cmd[]={0xfa,2,1,0,0,highByte(addr),lowByte(addr),highByte(value),lowByte(value)};
  Wire.beginTransmission(tefAddress);
  Wire.write(cmd,sizeof(cmd));
  return Wire.endTransmission()==0;
}
static bool check(uint16_t addr,uint16_t expected){
  uint16_t v;
  return Tuner_Read_Memory_Now(addr,v) && v==expected;
}
static bool disarm(){
  return write(left,0) && check(left,0);
}
static uint16_t unpack(const uint8_t *b){return uint16_t(b[0])<<8|b[1];}
static bool read4(uint16_t addr,uint8_t *b){
  uint8_t cmd[]={0xfa,0x81,1,0,16,highByte(addr),lowByte(addr)};
  Wire.beginTransmission(tefAddress);
  Wire.write(cmd,sizeof(cmd));
  return Wire.endTransmission()==0 && Tuner_ReadBuffer(b,8);
}
// Check the complete four-word path against the independent single-word
// command, using a stationary section of the stopped buffer.
static bool reference(){
  uint8_t b[8];
  if(!check(left,0) || !read4(base,b))return false;
  for(unsigned k=0;k<4;k++)if(!check(base+k,unpack(b+2*k)))return false;
  return true;
}
static IqProbe::Result capture(IqProbe::Sample *out,bool validate,unsigned &rate){
  using namespace IqProbe;
  rate=0;
  TunerGuard guard;
  uint16_t osc;
  if(!active)return Unsupported;
  if(!Tuner_Read_Memory_Now(0x0cdc,osc))return Bus;
  if(!check(left,0) && !disarm())return Restore;
  if(validate){
    // Distinct words detect a wrong FA81 handler or word order.
    for(unsigned j=0;j<4;j++)if(!write(base+j,0x5140+j) || !check(base+j,0x5140+j))return Bus;
    if(!reference())return Reference;
    // Before the first full burst require a two-pair stop and an intact
    // guard word. Abort on wrong count, stride, or a stale detector.
    if(!write(base+4,0x53a5) || !check(base+4,0x53a5) ||
       !write(ptr,base) || !check(ptr,base))return Bus;
    if(!write(left,2) || !check(left,0) || !check(ptr,base+4) || !check(base+4,0x53a5))
      return disarm()?Reference:Restore;
  }
  if(!write(endWord,0x52a5) || !check(endWord,0x52a5))return Reference;
  if(!write(ptr,base) || !check(ptr,base))return Bus;
  const uint32_t start=micros();
  Result status=write(left,pairs)?IqProbe::OK:Bus;
  uint16_t remaining=pairs;
  while(status==IqProbe::OK && remaining){
    if(micros()-start>8500){status=Timeout;break;}
    uint16_t v;
    if(!Tuner_Read_Memory_Now(left,v)){status=Bus;break;}
    if(v>remaining){status=Reference;break;}
    remaining=v;
  }
  if(status!=IqProbe::OK)return disarm()?status:Restore;
  // At either nominal DSP clock the block needs at least 3.6 ms.
  if(micros()-start<3300 || !check(ptr,endWord) || !check(endWord,0x52a5) || !check(left,0) || !check(0x0cdc,osc))return Reference;
  // Freeze completed data. Never concatenate samples across captures.
  uint32_t clock=Wire.getClock();
  if(!Wire.setClock(1000000))status=Bus;
  if(status==IqProbe::OK && validate && !reference())status=Reference;
  const unsigned fs=osc==1?42188:40625;
  bool signal=false,changed=false;
  for(unsigned j=0;j<pairs && status==IqProbe::OK;j+=2){
    uint8_t b[8];
    if(micros()-start>48000){status=Timeout;break;}
    if(!read4(base+2*j,b)){status=Bus;break;}
    for(unsigned k=0;k<2;k++){
      auto &v=out[j+k];
      v={uint32_t(((j+k)*1000000u+fs/2)/fs),unpack(b+4*k),unpack(b+4*k+2)};
      signal|=v.amplitude && v.amplitude!=65535;
      changed|=v.phase!=out[0].phase;
    }
  }
  if(!Wire.setClock(clock)){Wire.setClock(400000);return Restore;}
  if(status!=IqProbe::OK)return status;
  if(!check(ptr,endWord) || !check(endWord,0x52a5) || !check(left,0))return Reference;
  if(!signal || !changed)return Static;
  rate=fs;
  return IqProbe::OK;
}
}
