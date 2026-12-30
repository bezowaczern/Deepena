#include "ft.h"
#include "ft_pacing.h"
#include "iq_water.h"
#include "console.h"
extern byte BWset;
extern bool CWActive();
#include "cw.h"
#include "comms.h"
#include "constants.h"
#include "TEF668X.h"
#include "Tuner_Interface.h"

extern TEF6686 radio;
extern bool RTTYActive();
extern bool PSKActive();
extern bool TextShown();
extern bool rttyReverse;
extern byte rttyMode;
extern bool seek;
#define CW_SAMPLES 512            // Kept by the task that reads the tuner at variable intervals during decoding
#define CW_MARKS 12               // Lengths kept to tell dots from dashes
#define CW_LINES 3                // The field takes the place of PS, PI and radiotext: 318 x 57 pixels below the line at 180
#define CW_LENGTH 63              // Characters a line can hold at most


static char text[CW_LINES][CW_LENGTH + 1];
static byte row = 0;
static char side[4][13];
String decoderLine(byte back) {
  if (CWActive() && back && BWset!=1) {
    byte i=BWset==5 && (millis()/3000)%2 ? 2 : 0;
    return "-"+String(i?200:100)+" "+side[i]+"  +"+String(i?200:100)+" "+side[i+1];
  }
  return back <= row ? String(text[row-back]) : String(); }
// A word that does not fit goes to the next line, and at the bottom all lines move up
static void add(char c) {
  size_t len = strlen(text[row]);
  if (c == ' ' && (len == 0 || text[row][len - 1] == ' ')) return;
  text[row][len] = c;
  text[row][len + 1] = 0;
  if (len + 1 < 32) return;
  char rest[CW_LENGTH + 1] = "";
  text[row][len] = 0;
  char *space = strrchr(text[row], ' ');
  if (c != ' ' && space && space[1]) {
    strcpy(rest, space + 1);
    space[1] = 0;
  }
  if (c != ' ') {
    size_t n = strlen(rest);
    rest[n] = c;
    rest[n + 1] = 0;
  }
  if (row == CW_LINES - 1) {
    memmove(text[0], text[1], sizeof(text[0]) * (CW_LINES - 1));
    strcpy(text[row], rest);
  } else {
    strcpy(text[++row], rest);
  }
}
#include "tone_sample.h"
static ToneSample *samples = nullptr;                             // 4 kB, taken when a decoder starts
static ToneQueue queue;
static uint32_t generation,readErrors,rateStart,rateCount,rateHz;
static volatile bool sampling=false;
static TaskHandle_t sampler=nullptr;
static portMUX_TYPE samplerLock=portMUX_INITIALIZER_UNLOCKED;
static uint16_t audioCell;
// Single producer, single consumer. Only hand off complete contiguous
// windows. A second buffer overlaps acquisition and display work.
static_assert(IqProbe::burstCount>=IqWater::n,"stream window capacity");
static IqProbe::Sample frame[2][IqProbe::burstCount];
static IqProbe::Result frameResult[2];
static bool wideIQ,verifyIQ,haltIQ,burstIQ;
static unsigned dspRate[2];
static unsigned frameNumber,consumed;
static void pauseSampler() {
  portENTER_CRITICAL(&samplerLock);
  sampling=false;
  wideIQ=false;
  audioCell=0;
  ++generation;
  portEXIT_CRITICAL(&samplerLock);
}
String FT::samplingStats(bool pl) {
  portENTER_CRITICAL(&samplerLock);
  uint32_t failed=readErrors,lost=queue.lost,rate=rateHz;
  portEXIT_CRITICAL(&samplerLock);
  return String(rate)+" S/s · I2C: "+failed+(pl?" / utracone: ":" / lost: ")+lost;
}

static void Sampler(void *) {
  ft::Pacing pace;
  uint8_t idle = 0;
  for (;;) {
    portENTER_CRITICAL(&samplerLock);
    bool running=sampling;
    uint32_t epoch=generation;
    uint16_t cell=audioCell;
    bool stream=wideIQ,burst=burstIQ,full=haltIQ || frameNumber-consumed>=2,verify=verifyIQ;
    unsigned ordinal=frameNumber;
    portEXIT_CRITICAL(&samplerLock);
    if (!running) {
      vTaskDelay(pdMS_TO_TICKS(20));
      if (++idle < 100) continue;                                   // 2 s without a decoder: the task goes, with its task stack
      bool leave = false;
      portENTER_CRITICAL(&samplerLock);
      if (!sampling) {
        sampler = nullptr;
        leave = true;
      }
      portEXIT_CRITICAL(&samplerLock);
      if (leave) vTaskDelete(nullptr);
      continue;
    }
    idle = 0;
    if(stream){
      if(full){vTaskDelay(1);continue;}
      // Short validation windows at a second cadence expose aliases.
      // Keep the 1 MHz bus clock constant for both.
      unsigned fs=0;
      auto result=burst?radio.burstIQ(frame[ordinal%2],verify,fs):radio.iqWindow(frame[ordinal%2],verify,(ordinal%2)?IqWater::extraUs:0);
      portENTER_CRITICAL(&samplerLock);
      if(sampling && wideIQ && epoch==generation){
        frameResult[ordinal%2]=result;
        dspRate[ordinal%2]=fs;
        verifyIQ=result!=IqProbe::OK;
        ++frameNumber;
        haltIQ=result==IqProbe::Restore || result==IqProbe::Unsupported;
      }
      portEXIT_CRITICAL(&samplerLock);
      vTaskDelay(pdMS_TO_TICKS(result==IqProbe::OK?4:100));
      continue;
    }
    uint16_t i, q = 0;
    uint32_t t;
    bool ok;
    if(cell) {
      ok=Tuner_Read_Memory_Now(cell,i);
      t=micros();
    } else {
      // A single recursive lock prevents RDS/status reads between I and Q.
      Tuner_Lock();
      uint16_t addr=radio.toneCell();
      uint32_t start=micros();
      ok=Tuner_Read_Memory_Now(addr,i) && Tuner_Read_Memory_Now(addr+1,q);
      t=start+(micros()-start)/2;
      Tuner_Unlock();
    }
    portENTER_CRITICAL(&samplerLock);
    if(sampling && epoch==generation) {
      if(ok) {
        queue.push<CW_SAMPLES>(samples,{t,(int16_t)i,(int16_t)q});
        if(!rateCount) rateStart=t;
        if(t-rateStart>=1000000) {
          rateHz=uint32_t(uint64_t(rateCount)*1000000/(t-rateStart));
          rateCount=0;
          rateStart=t;
        }
        ++rateCount;
      } else ++readErrors;
    }
    portEXIT_CRITICAL(&samplerLock);
    if (cell) {
      if(pace.yieldTick(ok)) vTaskDelay(pace.ticks());
      else delayMicroseconds(pace.jitter());
      continue;
    }
    vTaskDelay(1); // Let the idle task run between I/Q pairs.
  }
}

#include "text_dsp.h"
#include "cw_tracks.h"

// The strongest tone between 300 and 1300 Hz: the filter of the patch (about 200 Hz wide) is moved in steps of
// 100 Hz and the highest strength in 60 ms is kept, long enough for a dash. Then the turn of the phase there gives
// the exact tone.
int CWSearch() {
  float best = 0;
  int bestHz = 0;
  for (int hz = 300; hz <= 1300; hz += 100) {
    if (!radio.setToneStep(hz)) return 0;
    delay(5);
    float top = 0;
    for (unsigned long start = millis(); millis() - start < 60;) {
      uint16_t re, im;
      if (!Tuner_Read_Memory_Now(radio.toneCell(), re) || !Tuner_Read_Memory_Now(radio.toneCell() + 1, im)) continue;
      float x = (int16_t)re, y = (int16_t)im;
      top = max(top, sqrtf(x * x + y * y));
    }
    if (top > best) {
      best = top;
      bestHz = hz;
    }
  }
  if (best < 1500) return 0;                                                                     // Noise is up to about 1000
  radio.setToneStep(bestHz);
  delay(5);
  float turn = 0;
  byte count = 0;
  for (unsigned long start = millis(); millis() - start < 300 && count < 20;) {                   // Only while the key is down
    uint16_t re1, im1, re2, im2;
    unsigned long t1 = micros();
    if (!Tuner_Read_Memory_Now(radio.toneCell(), re1) || !Tuner_Read_Memory_Now(radio.toneCell() + 1, im1)) continue;
    unsigned long t2 = micros();
    if (!Tuner_Read_Memory_Now(radio.toneCell(), re2) || !Tuner_Read_Memory_Now(radio.toneCell() + 1, im2)) continue;
    ToneSample a = {t1, (int16_t)re1, (int16_t)im1}, b = {t2, (int16_t)re2, (int16_t)im2};
    if (sqrtf((float)b.i * b.i + (float)b.q * b.q) < best * 0.5f) continue;
    turn += turnHz(b, a, radio.toneMirrored());
    count++;
  }
  radio.setToneStep(PSKActive() ? PSK_TONE : radio.cwPitch);
  return bestHz + (count ? lroundf(turn / count) : 0);
}

void CWDecode() {
  static bool active = false;
  static byte mode = 0;
  static ToneSample before;
  static bool haveBefore;
  static unsigned long stepAt = 0;

  const int tone=Console::waterTone();
  // Sharing the existing decoder stream must not restart an FT frame.
  const int streamMode=Console::iqStreamMode();
  const bool stream=streamMode>=0;
  const int extraTone=TextShown()?-1:tone;
  static int lastStream=-1;
  static unsigned lastSpan=0;
  const unsigned span=Console::panoramaHz();
  static int lastTone=-1;
  if ((!TextShown() && tone<0) || seek || tunerLost || Console::sweeping()) {
    if(active) {pauseSampler(); FT::stop(); active=false;}
    if (samples && !sampler) {                                     // The task has gone: FM needs the memory for Wi-Fi and RDS2
      free(samples);
      samples = nullptr;
    }

    if (!TextShown()) {                                            // Another mode: the text is forgotten. Behind a menu it stays
      active = false;
      memset(text, 0, sizeof(text));
      row = 0;

    }
    return;
  }
  static byte lastWidth;
  static uint32_t lastDial;
  uint32_t dial=Console::dial();
  byte now = FTActive() ? 4+activeFTMode() : RTTYActive() ? 2 : PSKActive() ? 3 : 1;
  static byte lastFormat;
  byte format=now==2 ? rttyMode*2+rttyReverse : 0;
  if (!active || lastSpan!=span || lastStream!=streamMode || lastTone!=extraTone || mode != now || lastDial!=dial || lastWidth!=BWset || lastFormat!=format) {
    lastStream=streamMode;
    lastSpan=span;
    lastTone=extraTone;
    if(tone>=0)Console::resetWater(true);
    lastFormat=format;
    lastWidth=BWset;
    pauseSampler(); FT::stop();
    lastDial=dial; stepAt=millis()-250;
    active = true;
    mode = now;
    cwReset();
    rttyReset();
    pskReset();
    memset(text, 0, sizeof(text));
    row = 0;

  }

  unsigned long ms = millis();
  if (ms - stepAt >= 250) {                                         // A new patch clears the step, and the oscillator may change
    stepAt = ms;
    if (mode>=4) {
      if (!FT::start(dial)) { pauseSampler(); return; }
    } else if (!stream && tone!=0 && !radio.setToneStep(tone>0?tone:mode == 2 ? RTTY_CENTER : mode == 3 ? PSK_TONE : radio.cwPitch)) return;   // No filter in this patch
    if (!stream && !samples) samples = (ToneSample *)calloc(CW_SAMPLES, sizeof(ToneSample));
    if (!stream && !samples) return;
    uint16_t nextCell=mode>=4?radio.ssbAudioCell():0;
    portENTER_CRITICAL(&samplerLock);
    if(!sampling || audioCell!=nextCell) {
      ++generation;
      audioCell=nextCell;
      wideIQ=stream;
      burstIQ=streamMode>=256;
      haltIQ=false;
      consumed=0;
      verifyIQ=true;
      frameNumber=0;
      queue.clear();
      haveBefore=false;
      readErrors=rateCount=rateHz=0;
    }
    sampling = true;
    const bool start = !sampler;
    if (start) sampler = (TaskHandle_t)1;                           // Taken, until the real handle is there
    portEXIT_CRITICAL(&samplerLock);
    if (start && xTaskCreatePinnedToCore(Sampler, "tone", 3072, nullptr, 2, &sampler, 0) != pdPASS) {
      sampler = nullptr;
      sampling = false;
      if(stream)Console::iqFailed();
      return;
    }
  }
  if (!sampling) return;

  if(stream){
    portENTER_CRITICAL(&samplerLock);
    bool ready=consumed!=frameNumber;
    unsigned slot=consumed%2;
    auto result=frameResult[slot];
    unsigned fs=dspRate[slot];
    portEXIT_CRITICAL(&samplerLock);
    if(ready){
      Console::iqFrame(frame[slot],result,slot!=0,fs);
      if(Console::iqStreamMode()<0){pauseSampler();return;}
      portENTER_CRITICAL(&samplerLock);
      ++consumed;
      portEXIT_CRITICAL(&samplerLock);
    }
    return;
  }
  bool mirrored=radio.toneMirrored();
  for(unsigned n=0;n<CW_SAMPLES;++n) {
    ToneSample s;
    portENTER_CRITICAL(&samplerLock);
    bool available=queue.pop<CW_SAMPLES>(samples,s);
    portEXIT_CRITICAL(&samplerLock);
    if(!available) break;
    if(tone>=0 && mode<4) Console::waterSample(s,mirrored);
    if(mode>=4) FT::sample(s.t,s.i);
    else if(!haveBefore || s.t==before.t) {before=s;haveBefore=true;continue;}
    else if (mode == 2) rttySample(s, before, mirrored, rttyReverse);
    else if (mode == 3) pskSample(s, before);
    else if(CWActive()) for (int id=0;id<(BWset==1?1:BWset==5?5:3);id++) cwSample(s,before,mirrored,id);
    before=s;
  }

}
