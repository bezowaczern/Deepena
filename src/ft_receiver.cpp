#include "ft_receiver.h"
#include "radio_fft.h"
#include "ftx/encode.h"
#include "ftx/constants.h"
#ifdef ESP32
#include <esp_heap_caps.h>
#endif
#include <stdlib.h>
#include <string.h>

namespace ft {
Receiver::Receiver(Mode m) : mode(m) {
  // Decodium FT2 uses the FT4 framing, whitening and tone map at twice the rate.
  period = 15000000 >> m;
  symbol = m == FT8 ? 160000 : m == FT4 ? 48000 : 24000;
  size = m == FT8 ? 2048 : m == FT4 ? 512 : 256;
  blocks = period / symbol - 1;
  bins = 3000 * symbol / 1000000;
  input = (int16_t *)calloc(size, sizeof(int16_t));
  real = (float *)malloc(8192); // Also scratch for a tile of the unpacked waterfall
  imag = (float *)malloc(size * sizeof(float));
  fraction=(uint8_t*)calloc(size,1);
  peaks=(Peak*)calloc(2*blocks,sizeof(Peak));
  stride = m==FT8 ? 96 : (bins+7)/8;
#ifdef FT_TEST_COMPACT
  if(m==FT8) { compact=true; stride=60; }
#endif
  if (!allocateRows() && m==FT8) {
    for (auto &r:rows) { free(r); r=nullptr; }
    compact=true;
    stride=60;
    allocateRows();
  }
}

bool Receiver::allocateRows() {
  for (int i = 0; i * 8 < blocks; ++i) {
    // As in rft.cpp, use spare instruction RAM with aligned 32-bit accesses.
    size_t bytes = 16 * stride * sizeof(uint32_t);
#ifdef ESP32
    rows[i] = (uint32_t *)heap_caps_malloc(bytes, MALLOC_CAP_EXEC | MALLOC_CAP_32BIT);
    if (!rows[i] && heap_caps_get_free_size(MALLOC_CAP_8BIT) < bytes + 22000) return false;
#endif
    if (!rows[i]) rows[i] = (uint32_t *)malloc(bytes);
    if (!rows[i]) return false;
  }
  return true;
}

bool Receiver::ready() const {
  return input && real && imag && rows[(blocks - 1) / 8];
}

Receiver::~Receiver() {
  free(real);
  free(imag);
  free(input);
  free(fraction);
  free(peaks);
  for (auto r : rows) free(r);
}

// The detector cell holds one instantaneous value. Place irregular reads on
// the symbol's FFT grid, leaving unread points at zero (no uniform PCM assumed).
void Receiver::sample(int64_t utcUs, int16_t audio, void (*receive)(const Report &)) {
  int phase = utcUs % period;
  if (utcUs - phase != slot) {
    if (slot >= 0 && utcUs - phase == slot + period) {
      lastRate = int64_t(count) * 1000000 / period;

    }
    slot = utcUs - phase;
    if(fraction) memset(fraction,0,size);
    memset(input, 0, size * sizeof(*input));
    // A tune in mid-slot cannot yield a complete packet. Wait for the next
    // boundary instead of running hundreds of FFTs on missing samples.
    half = phase > 500000 ? -1 : 0;
    count = 0;
    used=0;
    nextTry=mode==FT8 ? 12000000 : 105*symbol;
  }
  if (half < 0) return;
  ++count;
  int target = phase * 2 / symbol;
  while (half < target && half <= blocks * 2) {
    if (half) spectrum();
    ++half;
    if(fraction) memset(fraction+(half&1)*size/2,0,size/2);
    memset(input + (half & 1) * size / 2, 0, size / 2 * sizeof(*input));
  }
  int pos=(phase%symbol)*size;
  input[pos/symbol]=audio;
  if(fraction) fraction[pos/symbol]=1+(pos%symbol)*255/symbol;
  // Spread LDPC attempts across the remainder of the current UTC slot.
  if(phase>=nextTry && used<64) {
    nextTry=phase+10000;
    if(mode==FT8) decode8(phase,receive);
    else decodeFast(phase,receive);
  }
}

void Receiver::spectrum() {
  if (mode==FT8) return spectrum8();
  // Circular rotation changes phase only. Keep the two halves in place.
  for (int i = 0; i < size; ++i) {
    real[i] = input[i];
    imag[i] = 0;
  }
  float scale = separate(transform());
  uint32_t *dst = row(half - 1);
  uint32_t packed = 0;
  for (int i = 0; i < bins; ++i) {
    // 2 dB per level relative to mean power, compact enough for internal RAM.
    int level = 6 + int(1.50515f * log2f(real[i + 1] * scale + .001f));
    level = level < 0 ? 0 : level > 15 ? 15 : level;
    packed |= uint32_t(level) << (4 * (i & 7));
    if ((i & 7) == 7 || i + 1 == bins) {
      dst[i / 8] = packed;
      packed = 0;
    }
  }
  // At 105 symbols the first three sync groups can cover delayed starts.
  // Refresh with all four as the end of each candidate becomes available.
  if(half==209) {
    memset(sync,0,sizeof(sync));
    for(int t=0;t<=60;t++) scoreFast(t,3);
  }
  if(half==210) {
    memset(sync,0,sizeof(sync));
    for(int t=0;t<=1;t++) scoreFast(t,4);
  }
  if(half>210) scoreFast(half-209,4);
}

static bool unpack(ftx_message_t &msg, Report &r) {
  ftx_message_offsets_t fields;
  if (ftx_message_decode(&msg, nullptr, r.message, &fields) != FTX_MESSAGE_RC_OK) return false;
  if (fields.types[1] == FTX_FIELD_CALL && fields.offsets[1] >= 0) {
    const char *from = r.message + fields.offsets[1];
    size_t len = strcspn(from, " ");
    if (len < sizeof(r.sender)) memcpy(r.sender, from, len);
  }
  if (fields.types[2] == FTX_FIELD_GRID && fields.offsets[2] >= 0) {
    const char *grid = r.message + fields.offsets[2];
    if (!strncmp(grid, "R ", 2)) grid += 2;
    if (strlen(grid) == 4 && strcmp(grid, "RR73")) memcpy(r.grid, grid, 4);
  }
  return true;
}

void Receiver::scoreFast(int t,int groups) {
  for(int f=0;f<=bins-4;f++) {
    int score=0;
    for(int g=0;g<groups;g++) for(int k=0;k<4;k++) {
      int y=t+2*(1+33*g+k);
      int tone=kFT4_Costas_pattern[g][k];
      score+=4*fastLevel(y,f+tone);
      for(int j=0;j<4;j++) score-=fastLevel(y,f+j);
    }
    // Up to 102 half-symbol alignments. Keep the best for each frequency.
    score/=3;
    if(score>abs(sync[f])/128) sync[f]=score*128+t;
  }
}

void Receiver::decodeFast(int phase,void (*receive)(const Report &)) {
  int best=0,f=-1;
  for(int bin=0;bin<=bins-4;bin++)
    if(sync[bin]>best) { best=sync[bin]; f=bin; }
  if(best/128<12) return;
  sync[f]=-best;
  int t=best%128,available=half-1;
  for(int j=0;j<used;j++) if(seen[j].bin==f) return;
  auto mag=reinterpret_cast<uint8_t*>(imag);
  ftx_waterfall_t wf={105,105,4,1,1,mag,4,FTX_PROTOCOL_FT4};
  ftx_candidate_t candidate={};
  ftx_decode_status_t status;
  ftx_message_t msg;
  for(int pass=0;pass<2;pass++) {
    for(int k=0;k<105;k++) for(int j=0;j<4;j++) {
      int y=t+2*k,x=f+j;
      if(y>=available) { mag[k*4+j]=0; continue; }
      int v=fastLevel(y,x);
      mag[k*4+j]=pass ? 4*v+fastLevel(y?y-1:y,x)+fastLevel(y+1<available?y+1:y,x) : 4*v;
    }
    if(!ftx_decode_candidate(&wf,&candidate,24,&msg,&status)) continue;
    for(int j=0;j<used;j++) if(!memcmp(seen[j].payload,msg.payload,10)) return;
    Report r={};
    if(!unpack(msg,r)) return;
    uint8_t tones[105];
    ft4_encode(msg.payload,tones);
    float power[16],on=0,off=0;
    for(int j=0;j<16;j++) power[j]=powf(10.f,.2f*j);
    for(int k=1;k<104 && t+2*k<available;k++)
      for(int j=0;j<4;j++) (tones[k]==j?on:off)+=power[fastLevel(t+2*k,f+j)];
    float observations=fmaxf(1,float(count)*symbol/phase);
    r.snr=lroundf(10*log10f(fmaxf(.01f,3*on/off-1)*2.4f/observations));
    estimate(r,t,f,tones,105);
    r.dtMs=t*symbol/2000-500;
    r.hz=lroundf((f+1)*1e6f/symbol);
    memcpy(seen[used].payload,msg.payload,10);
    seen[used++].bin=f;
    receive(r);
    return;
  }
}

float Receiver::transform() {
  if(mode!=FT8) {
    Fft(real, imag, size);
    float sum = 0;
    for (int i = 1; i <= bins; ++i) {
      real[i] = real[i] * real[i] + imag[i] * imag[i];
      sum += real[i];
    }
    return bins / (sum + 1);
  }
  Fft(real,imag,2048);
  float sum=0,c=1,s=0;
  constexpr float dc=.99999882345f,ds=.00153398019f;
  for(int j=1;j<=960;j++) {
    float next=c*dc-s*ds;
    s=s*dc+c*ds; c=next;
    float a=real[j],b=imag[j],u=real[2048-j],v=imag[2048-j];
    float x=a+u+c*(b+v)-s*(a-u);
    float y=b-v-c*(a-u)-s*(b+v);
    real[j]=x*x+y*y;
    sum+=real[j];
  }
  return 960/(sum+1);
}

// Irregular sampling spreads a loud carrier over the entire spectrum.
// Fit its complex envelope on short intervals at the actual sample times.
// Keep the original peak for decoding and use the residual elsewhere.
float Receiver::separate(float scale) {
  if(!fraction || !peaks) return scale;
  Peak &peak=peaks[half-1];
  peak={};
  int width=mode==FT8?2:1, n=bins*width, best=1;
  for(int i=2;i<=n;i++) if(real[i]>real[best]) best=i;
  if(real[best]*scale < (mode==FT8?18:mode==FT4?12:8)) return scale;
  float original[9]={};
  for(int d=-4;d<=4;d++) if(best+d>0 && best+d<=n)
    original[d+4]=real[best+d]*scale;

  float total=0,residual=0;
  int samples=0,params=0;
  int base=half&1?0:size/2;
  float omega=6.283185307f*best/(width*size);
  int span=mode==FT8?256:mode==FT4?128:64;
  // Scratch is the unused second half of the padded FT8 transform.
  // For the shorter modes, imag[] is free before the real-input FFT.
  float *cs=imag+(mode==FT8?1024:0), *sn=cs+span;
  for(int start=0;start<size;start+=span) {
    float a[4][5]={};
    int usedHere=0;
    for(int j=0;j<span;j++) {
      int i=(base+start+j)&(size-1);
      if(!fraction[i]) continue;
      float angle=omega*(j+(fraction[i]-.5f)/255);
      cs[j]=cosf(angle); sn[j]=sinf(angle);
      float x=2.f*j/span-1;
      float v[]={cs[j],sn[j],x*cs[j],x*sn[j],float(input[i])};
      for(int k=0;k<4;k++) for(int l=0;l<=4;l++) a[k][l]+=v[k]*v[l];
      ++usedHere;
    }
    bool fit=usedHere>=(mode==FT2?7:10);
    for(int k=0;fit && k<4;k++) {
      if(a[k][k]<.05f) { fit=false; break; }
      float inv=1/a[k][k];
      for(int l=k+1;l<=4;l++) a[k][l]*=inv;
      for(int m=0;m<4;m++) if(m!=k)
        for(int l=k+1;l<=4;l++) a[m][l]-=a[m][k]*a[k][l];
    }
    if(fit) params+=4;
    samples+=usedHere;
    for(int j=0;j<span;j++) {
      int i=(base+start+j)&(size-1);
      float y=input[i],x=2.f*j/span-1;
      total+=y*y;
      if(fit && fraction[i])
        y-=(a[0][4]+x*a[2][4])*cs[j]+(a[1][4]+x*a[3][4])*sn[j];
      residual+=y*y;
      if(mode==FT8) ((start+j)&1?imag:real)[(start+j)/2]=y;
      else real[i]=y;
    }
  }
  if(mode==FT8) {
    memset(real+1024,0,1024*sizeof(float));
    memset(imag+1024,0,1024*sizeof(float));
  } else memset(imag,0,size*sizeof(float));
  float clean=transform();
  float ratio=total/(residual+1)*(samples-params)/fmaxf(1,samples)-1;
  if(ratio>.2f) {
    peak.bin=best-1;
    peak.db10=lroundf(100*log10f(1.2f*ratio));
  }
  for(int d=-4;d<=4;d++) if(original[d+4]>3)
    real[best+d]=fmaxf(real[best+d],original[d+4]/clean);
  return clean;
}

// The packed waterfall saturates for loud signals. Use the median fit
// on matching decoded tones only, never on a nearby weaker station.
void Receiver::estimate(Report &r,int t,int f,const uint8_t *tones,int length) {
  if(!fraction || !peaks) return;
  int16_t values[105];
  int hits=0;
  for(int k=0;k<length && t+2*k<half-1;k++) {
    Peak p=peaks[t+2*k];
    if(!p.db10 || abs(int(p.bin)-f-(mode==FT8?2:1)*tones[k])>(mode==FT8?1:0)) continue;
    int j=hits++;
    while(j && values[j-1]>p.db10) { values[j]=values[j-1]; --j; }
    values[j]=p.db10;
  }
  if(hits>length/2) r.snr=lroundf(values[hits/2]/10.f);
}

// Real 4096-point transform using one 2048-point complex FFT. Rotate the
// 160 ms circular buffer BEFORE padding so the 3.125 Hz bins stay coherent.
void Receiver::spectrum8() {
  int base=(half&1)?0:1024;
  for (int j=0;j<1024;j++) {
    int a=(base+2*j)&2047;
    real[j]=input[a]; imag[j]=input[a+1];
    real[j+1024]=imag[j+1024]=0;
  }
  float scale=separate(transform());
  auto dst=row(half-1);
  int per=compact?16:10,bits=compact?2:3;
  for(int i=0;i<stride;i++) {
    uint32_t word=0;
    for(int k=0;k<per;k++) {
      float p=real[i*per+k+1]*scale;
      unsigned q=compact ? (p<.65f?0:p<1.6f?1:p<3.6f?2:3) :
        (p<1.7f?(p<.45f?0:p<1?1:2):(p<4.5f?(p<2.8f?3:4):p<8?5:p<17?6:7));
      word|=q<<(bits*k);
    }
    dst[i]=word;
  }
  // At 12.00 and 12.32 s rank likely starts using the first two
  // Costas arrays. Later retry with all three, even if an early try failed.
  int rowsReady=half;
  if(rowsReady==149 || rowsReady==153) {
    memset(sync,0,sizeof(sync));
    for(int t=0;t<=12;t++) score8(t,2);
  }
  if(rowsReady>=157) {
    if(rowsReady==157) memset(sync,0,sizeof(sync));
    score8(rowsReady-157,3);
  }
}

void Receiver::score8(int t,int groups) {
  for(int f=0;f<=945;f++) {
    int score=0;
    for(int group=0;group<groups;group++) for(int k=0;k<7;k++) {
      int y=t+72*group+2*k,x=f+2*kFT8_Costas_pattern[k];
      score+=2*level(y,x)-level(y,x+(x>=2?-2:2))-level(y,x+(x<958?2:-2));
    }
    if(score>abs(sync[f])/32) sync[f]=score*32+t;
  }
}

void Receiver::decode8(int phase,void (*receive)(const Report &)) {
  const int available=half-1;
  int f=-1,best=0;
  for(int bin=0;bin<=945;bin++) {
    if(sync[bin]>best) { best=sync[bin]; f=bin; }
  }
  if(f<0 || best/32<(compact?16:22)) return;
  int t=best%32;
  sync[f]=-best; // only retry if a better alignment arrives
  for(int j=0;j<used;j++) if(abs(f-int(seen[j].bin))<=1) return;
  auto mag=reinterpret_cast<uint8_t*>(imag);
  static const float power[]={.21f,.70f,1.31f,2.18f,3.48f,5.9f,11.5f,26.f};
  static const float low[]={.29f,1.05f,2.3f,6.f};
  const float *energy=compact?low:power;
  // Try the selected 79 x 8 soft symbols, then adjacent time slices
  // for off-grid frames, then linear power to emphasize reliable tones.
  ftx_waterfall_t wf={79,79,8,1,1,mag,8,FTX_PROTOCOL_FT8};
  ftx_candidate_t candidate={};
  ftx_decode_status_t status;
  ftx_message_t msg;
  bool ok=false;
  for(int pass=0;pass<3;pass++) {
    for(int k=0;k<79;k++) for(int j=0;j<8;j++) {
      int y=t+2*k,x=f+2*j;
      // An unavailable symbol has equal likelihood for all eight tones.
      if(y>=available) { mag[k*8+j]=0; continue; }
      int v=level(y,x);
      mag[k*8+j]=pass==2 ? int(8*energy[v]) : pass ? 4*v+level(y?y-1:y,x)+level(y+1<available?y+1:y,x) : v*4;
    }
    if(ftx_decode_candidate(&wf,&candidate,pass?24:16,&msg,&status)) { ok=true; break; }
  }
  if(!ok) return;
  for(int j=0;j<used;j++) if(!memcmp(seen[j].payload,msg.payload,10)) return;
  Report r={};
  if(!unpack(msg,r)) return;
  uint8_t tones[79];
  ft8_encode(msg.payload,tones);
  float on=0,off=0;
  for(int k=0;k<79;k++) {
    int y=t+2*k;
    if(y>=available) break;
    for(int j=0;j<8;j++) {
      float e=energy[level(y,f+2*j)];
      if(j==tones[k]) on+=e;
      else off+=e;
    }
  }
  // Random sparse real samples give N/2 processing gain for a real tone.
  // Normalize to 2500 Hz assuming the detector noise spans 3000 Hz.
  float observations=fmaxf(1,count*160000.f/phase);
  float excess=fmaxf(.01f,7*on/off-1);
  r.snr=lroundf(10*log10f(excess*2/observations*(3000.f/2500)));
  estimate(r,t,f,tones,79);
  r.dtMs=t*80-500;
  r.hz=lroundf((f+1)*3.125f);
  receive(r);
  memcpy(seen[used].payload,msg.payload,10);
  seen[used++].bin=f;
}
}
