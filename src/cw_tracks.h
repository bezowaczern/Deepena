#pragma once
static const char morse[] PROGMEM = "**ETIANMSURWDKGOHVF*L*PJBXCYZQ**54*3***2**+****16=/*****7***8*90";
// Each tone has its own noise estimate. Only qualified marks train the speed estimator.
// A mark longer than twice a dot is a dash; the length of a dot follows from the shortest and longest marks.
struct Track {
  bool down, pending, spaced;
  uint32_t changed, edge, warm;
  float markPeak;
  uint32_t strongUs;

  float level, peak, noise, phase, re[3], im[3];
  uint16_t marks[CW_MARKS], limit;
  byte markCount, code;
};
static Track tracks[5];
static void cwReset() {
  memset(side,0,sizeof(side));
  for (auto &cw:tracks) {
    cw={}; cw.spaced=true; cw.code=1; cw.limit=100;
  }
}
static void cwEmit(int id,char c) {
  if (!id) { add(c); return; }
  char *out=side[id-1];
  if (strlen(out)==12) memmove(out,out+1,12);
  out[strlen(out)]=c;
}
static void cwSample(const ToneSample &s, const ToneSample &before, bool mirrored,int id) {
  auto &cw=tracks[id];
  static const int offsets[]={0,-100,100,-200,200};
  float dt=min(uint32_t(s.t-before.t),10000U)*1e-6f;
  cw.phase=remainderf(cw.phase+offsets[id]*dt*(mirrored?-2*PI:2*PI),2*PI);
  float sn=sinf(cw.phase),cs=cosf(cw.phase);
  float re=cs*s.i+sn*s.q, im=cs*s.q-sn*s.i;
  float alpha=1-expf(-2*PI*48*dt);
  for(int j=0;j<3;j++) {
    cw.re[j]+=alpha*(re-cw.re[j]); cw.im[j]+=alpha*(im-cw.im[j]);
    re=cw.re[j]; im=cw.im[j];
  }
  float read=hypotf(re,im);
  cw.level += (read - cw.level) * 0.35f;                            // The filter passes peaks of noise of a few ms
  cw.peak=max(cw.level,cw.peak*expf(-dt*2.6f));
  uint32_t elapsed=s.t-before.t;
  if (elapsed>30000) {
    cw={}; cw.spaced=true; cw.code=1; cw.limit=100;
    return;
  }
  // Estimate the floor after tuning. Avoid the downward bias of tracking
  // valleys faster than peaks, which turns noise into isolated E/T marks.
  if (cw.warm<70000) {
    cw.warm+=elapsed;
    cw.noise+=(cw.level-cw.noise)*min(1.f,dt*55);
    cw.edge=cw.changed=s.t;
    return;
  }
  float threshold=max(cw.peak*.40f,cw.noise*2.65f+3.f);
  bool key=cw.level>(cw.down ? threshold*.57f : threshold);
  if (!key && !cw.down)
    cw.noise+=(cw.level-cw.noise)*min(1.f,dt*12);
  if (key) {
    cw.markPeak=max(cw.markPeak,cw.level);
    if(cw.level>cw.noise*2.4f+3.f) cw.strongUs+=elapsed;
  } else if (!cw.down) {
    cw.markPeak=0;
    cw.strongUs=0;
  }
  if (key == cw.down) {
    cw.edge = s.t;
  } else if (s.t - cw.edge >= (uint32_t)constrain(cw.limit / 9, 4, 14) * 1000) {   // Shorter than a quarter of a dot is not a sign
    uint32_t length = (cw.edge - cw.changed) / 1000;
    cw.down = key;
    cw.changed = cw.edge;
    if(cw.down) return;
    // A pulse must stay above the floor, not merely cross it at one peak.
    bool sustained=cw.strongUs>=min(22000U,length*600U);
    float peak=cw.markPeak;
    cw.markPeak=0;
    cw.strongUs=0;
    if (sustained && length >= uint32_t(constrain(cw.limit/4,16,30)) &&
        length<=650 && peak>cw.noise*(length<32 ? 4.f : 3.1f)+3.f) {                               // The end of a mark; longer is a carrier, not a sign

      if (cw.markCount == CW_MARKS) memmove(cw.marks, cw.marks + 1, sizeof(cw.marks[0]) * --cw.markCount);
      cw.marks[cw.markCount++] = length;
      // Use trimmed extremes once enough marks are available to ignore a single glitch.
      uint16_t durations[CW_MARKS];
      for (int i=0;i<cw.markCount;i++) {
        int j=i;
        while (j && durations[j-1]>cw.marks[i]) { durations[j]=durations[j-1]; --j; }
        durations[j]=cw.marks[i];
      }
      int trim=cw.markCount>=9;
      uint16_t shortest=durations[trim],longest=shortest;
      for (int i=trim;i<cw.markCount-trim;i++) if (durations[i]<=shortest*5) longest=durations[i];
      if (longest >= shortest * 2) cw.limit = constrain((shortest + longest) / 2, 35, 500);
      if (cw.code < 64) cw.code = cw.code * 2 + (length > cw.limit);
      cw.pending = true;
    }
  }

  if (!cw.down && !key) {
    uint32_t gap = (s.t - cw.changed) / 1000;
    if (cw.pending && gap > cw.limit) {                             // Between two characters there are 3 dots
      char c = cw.code < 64 ? pgm_read_byte(&morse[cw.code]) : '*';
      if (c != '*') { cwEmit(id,c); cw.spaced=false; }
      cw.code = 1;
      cw.pending = false;
    }
    if (!cw.spaced && !cw.pending && gap > cw.limit * 5 / 2) {      // Between two words there are 7
      cwEmit(id,' ');
      cw.spaced = true;
    }
  }
}
