#pragma once
// Hz of a sample against the one before, from the turn of the phase
static float turnHz(const ToneSample &s, const ToneSample &before, bool mirrored) {
  if(s.t==before.t) return 0;
  float re = (float)s.i * before.i + (float)s.q * before.q;
  float im = (float)s.q * before.i - (float)s.i * before.q;
  float hz = atan2f(im, re) / (2 * PI) * 1e6f / (s.t - before.t);
  return mirrored ? -hz : hz;
}

// The strength of noise varies a lot, about half its average, a tone with noise much less. The floor of the noise
// only goes up on such varying strength, else a signal that fell below the threshold once would become the floor and
// never be seen again.
static bool noiseLike(float read, float &mean, float &square) {
  mean += (read - mean) * 0.05f;
  square += (read * read - square) * 0.05f;
  return mean > 0 && sqrtf(max(square - mean * mean, 0.0f)) > mean * 0.4f;
}



// RTTY: 45.45 baud with 170 Hz shift (amateurs), 50 baud with 450 Hz (weather services) or 75 baud with 170 Hz,
// ITA2 with 1.5 stop bits. The filter of the patch is set to the middle of mark and space, so the turn of the phase
// tells which of the two is sent: mark is the higher frequency, the shown one.
static const uint32_t rttyBitUs[] = {22000, 20000, 13333};
static const char *const rttyBaud[] = {"45", "50", "75"};
#define RTTY_BIT_US rttyBitUs[rttyMode]

static const char baudotLetters[32] PROGMEM = {0, 'E', '\n', 'A', ' ', 'S', 'I', 'U', '\r', 'D', 'R', 'J', 'N', 'F', 'C', 'K',
                                               'T', 'Z', 'L', 'W', 'H', 'Y', 'P', 'Q', 'O', 'B', 'G', 0, 'M', 'X', 'V', 0};
static const char baudotFigures[32] PROGMEM = {0, '3', '\n', '-', ' ', '\'', '8', '7', '\r', 0, '4', 0, ',', '!', ':', '(',
                                               '5', '+', ')', '2', '#', '6', '0', '1', '9', '?', '&', 0, '.', '/', '=', 0};

static struct {
  float level, peak, noise, hz, markHz, spaceHz, mean, square;
  bool mark, figures, receiving;
  int8_t bit;                                                       // -1 start bit, 0 - 4 data, 5 stop
  float sum,weight;
  byte code;
  uint32_t start, charAt;
} rtty;

static void rttyReset() {
  memset(&rtty, 0, sizeof(rtty));
  rtty.mark = true;
  rtty.markHz = radio.rttyShift / 2;
  rtty.spaceHz = -radio.rttyShift / 2;
}

static void rttyChar(byte code) {
  if (code == 31) { rtty.figures = false; return; }
  if (code == 27) { rtty.figures = true; return; }
  char c = pgm_read_byte(rtty.figures ? &baudotFigures[code] : &baudotLetters[code]);
  if (code == 4) rtty.figures = false;                              // Back to letters after a space
  if (c == '\n' || c == '\r') c = ' ';
  if (c) add(c);
  rtty.charAt = millis();
}

static void rttySample(const ToneSample &s, const ToneSample &before, bool mirrored, bool reverse) {
  float read = sqrtf((float)s.i * s.i + (float)s.q * s.q);
  rtty.level += (read - rtty.level) * 0.35f;
  rtty.peak = rtty.level > rtty.peak ? rtty.level : rtty.peak * 0.99925f;
  bool present = rtty.level > rtty.noise * 4.0f + 100.0f;
  bool varies = noiseLike(read, rtty.mean, rtty.square);
  if (rtty.level < rtty.noise || (!present && varies)) rtty.noise += (rtty.level - rtty.noise) * 0.01f;
  uint32_t dt=s.t-before.t;
  if(!dt) return;
  if(dt>RTTY_BIT_US/2) {
    rtty.receiving=false;
    rtty.mark=false;
    rtty.hz=0;
    return;
  }
  // With a wide shift a late phase observation can wrap. Compare both
  // hypotheses modulo one turn instead of treating it as the opposite tone.
  float cycle=1e6f/dt;
  float hz = turnHz(s, before, mirrored);
  float highError=remainderf(hz-rtty.markHz,cycle);
  float lowError=remainderf(hz-rtty.spaceHz,cycle);
  float distance=fabsf(remainderf(rtty.markHz-rtty.spaceHz,cycle));
  if(distance<radio.rttyShift*.22f) return;
  bool high=fabsf(highError)<fabsf(lowError);
  float error=high?highError:lowError;
  float confidence=1-fabsf(error)/(distance*.5f);
  if(!present || confidence<.15f) return;
  float &tone=high?rtty.markHz:rtty.spaceHz;
  float nominal=(high?.5f:-.5f)*radio.rttyShift;
  tone=nominal+constrain(tone+error*.012f-nominal,-.32f*radio.rttyShift,.32f*radio.rttyShift);
  bool mark=high!=reverse;
  float weight=confidence*min(dt,RTTY_BIT_US/6);

  if (!rtty.receiving) {
    if (present && rtty.mark && !mark) {                            // The edge of a start bit
      rtty.receiving = true;
      rtty.start = s.t - (s.t - before.t) / 2;
      rtty.bit = -1;
      rtty.sum = rtty.weight = 0;
      rtty.code = 0;
    }
  } else {
    uint32_t centre = rtty.start + (uint32_t)((rtty.bit + 1.5f) * RTTY_BIT_US);
    if ((int32_t)(s.t - (centre - RTTY_BIT_US / 4)) >= 0 && (int32_t)(s.t - (centre + RTTY_BIT_US / 4)) <= 0) {
      rtty.sum += mark ? weight : -weight;
      rtty.weight+=weight;
    } else if ((int32_t)(s.t - (centre + RTTY_BIT_US / 4)) > 0) {
      if(rtty.weight<RTTY_BIT_US*.08f || fabsf(rtty.sum)<.35f*rtty.weight) {
        rtty.receiving=false;
        rtty.mark=mark;
        return;
      }
      bool value = rtty.sum > 0;
      if (rtty.bit == -1 && value) rtty.receiving = false;          // Not a start bit
      else if (rtty.bit >= 0 && rtty.bit < 5) rtty.code |= value << rtty.bit;
      else if (rtty.bit == 5) {
        if (value) rttyChar(rtty.code);                             // Without its stop bit it is noise
        rtty.receiving = false;
      }
      rtty.bit++;
      rtty.sum = rtty.weight = 0;
    }
  }
  rtty.mark = mark;
}

// PSK31: BPSK at 31.25 baud: a 1 keeps the phase, a 0 turns it over, and the text is in varicode with 00 between the
// characters. The strength drops where the phase turns, which gives the clock: the weakest of 16 parts of a symbol,
// averaged, is the border. The middle half of each symbol is added up, with the offset of the tone turned out. That
// offset follows from the turn of the square of the samples, which a phase turned over does not change.
#define PSK_SYMBOL_US 32000L
#define PSK_PARTS 16

static const uint16_t varicode[95] PROGMEM = {                      // ' ' to '~', with the leading 1
  1, 511, 351, 501, 475, 725, 699, 383, 251, 247, 367, 479, 117, 53, 87, 431, 183, 189, 237, 255, 375, 347, 363, 429,
  427, 439, 245, 445, 493, 85, 471, 687, 701, 125, 235, 173, 181, 119, 219, 253, 341, 127, 509, 381, 215, 187, 221,
  171, 213, 477, 175, 111, 109, 343, 437, 349, 373, 379, 685, 503, 495, 507, 703, 365, 735, 11, 95, 47, 45, 3, 61, 91,
  43, 13, 491, 191, 27, 59, 15, 7, 63, 447, 21, 23, 5, 55, 123, 107, 223, 93, 469, 695, 443, 693, 727};

static struct {
  float level, peak, noise, hz;                                     // hz: the turn of the tone, not mirrored
  float mean, square;
  float quality;                                                    // 1 when every symbol keeps or turns over the phase
  float parts[PSK_PARTS];
  float zi, zq, lastI, lastQ;                                       // The sum of this symbol and of the one before
  uint32_t origin, windowAt, lastWindowAt, charAt;
  byte observations;
  byte border;                                                      // The weakest part
  bool summing, last;
  uint16_t bits;
} psk;

static void pskReset() {
  memset(&psk, 0, sizeof(psk));
}

static void pskChar(uint16_t code) {
  char c = 0;
  if (code == 0b11101 || code == 0b11111) c = ' ';                  // LF and CR
  for (byte i = 0; i < 95 && !c; i++) if (pgm_read_word(&varicode[i]) == code) c = ' ' + i;
  if (c && psk.quality > 0.5f) add(c);                              // Noise gives turns of any size
  psk.charAt = millis();
}

static void pskSymbol() {
  bool before = psk.last;
  psk.last = psk.observations>=3 && (psk.zi != 0 || psk.zq != 0);
  if(!psk.last) {psk.bits=0;psk.quality=0;return;}
  if (!before || psk.windowAt - psk.lastWindowAt > (uint32_t)(PSK_SYMBOL_US * 3 / 2)) {psk.bits=0; return;}   // No symbol just before
  float turn = -2 * PI * psk.hz * (psk.windowAt - psk.lastWindowAt) * 1e-6f;                      // The offset between the two
  float re = psk.zi * psk.lastI + psk.zq * psk.lastQ, im = psk.zq * psk.lastI - psk.zi * psk.lastQ;
  float dr = re * cosf(turn) - im * sinf(turn), di = re * sinf(turn) + im * cosf(turn);
  bool bit = dr > 0;                                                // The same phase is a 1
  float size = dr * dr + di * di;
  if (size > 0) psk.quality += ((dr * dr - di * di) / size - psk.quality) * 0.1f;   // cos of twice the turn
  psk.bits = psk.bits << 1 | bit;
  if ((psk.bits & 3) == 0) {
    if (psk.bits >> 2) pskChar(psk.bits >> 2);
    psk.bits = 0;
  } else if (psk.bits > 0x3FFF) {
    psk.bits &= 1;                                                  // Longer than any character: noise
  }
}

static void pskSample(const ToneSample &s, const ToneSample &before) {
  float read = sqrtf((float)s.i * s.i + (float)s.q * s.q);
  psk.level += (read - psk.level) * 0.35f;
  psk.peak = psk.level > psk.peak ? psk.level : psk.peak * 0.99925f;
  bool present = psk.level > psk.noise * 4.0f + 100.0f;                                         // Only for the signal to noise shown
  bool varies = noiseLike(read, psk.mean, psk.square);
  if (psk.level < psk.noise || (!present && varies)) psk.noise += (psk.level - psk.noise) * 0.01f;
  uint32_t dt = s.t - before.t;                                     // Noise is not left out: the quality of the turns is what counts
  if(!dt) return;
  if(dt>PSK_SYMBOL_US/2) {
    psk.last=psk.summing=false;
    psk.bits=0;
    psk.quality=0;
    return;
  }
  if (dt < 5000 && read>psk.level*.55f && read>20) {                                                  // The square turns twice as fast
    float i2 = (float)s.i * s.i - (float)s.q * s.q, q2 = 2.0f * s.i * s.q;
    float bi = (float)before.i * before.i - (float)before.q * before.q, bq = 2.0f * before.i * before.q;
    float hz = atan2f(q2 * bi - i2 * bq, i2 * bi + q2 * bq) / (4 * PI) * 1e6f / dt;
    // Nulls at a phase reversal and isolated spikes should not pull AFC.
    float delta=constrain(hz-psk.hz,-32.f,32.f);
    psk.hz+=delta*(dt*0.000006f);
  }

  if (s.t - psk.origin >= PSK_SYMBOL_US * 100000UL) psk.origin += PSK_SYMBOL_US * 100000UL;     // A whole number of symbols, so micros() may wrap
  uint32_t inSymbol = (s.t - psk.origin) % PSK_SYMBOL_US;
  byte part = inSymbol * PSK_PARTS / PSK_SYMBOL_US;
  psk.parts[part] += (read - psk.parts[part]) * 0.05f;
  long rel = ((long)inSymbol - (psk.border * PSK_SYMBOL_US / PSK_PARTS + PSK_SYMBOL_US / PSK_PARTS / 2) + 2 * PSK_SYMBOL_US) % PSK_SYMBOL_US;
  if (rel >= PSK_SYMBOL_US / 4 && rel < PSK_SYMBOL_US * 3 / 4) {    // The middle half
    if (!psk.summing) {
      uint32_t start=s.t-(rel-PSK_SYMBOL_US/4);
      // A timing update can move the trailing edge past the current
      // sample. Do not integrate the tail of the same symbol twice.
      if(psk.last && int32_t(start-psk.lastWindowAt)<PSK_SYMBOL_US/2) return;
      psk.summing=true;
      psk.windowAt=start;
      psk.observations=0;
      psk.zi = psk.zq = 0;
    }
    float turn = -2 * PI * psk.hz * (s.t - psk.windowAt) * 1e-6f;
    float c = cosf(turn), sn = sinf(turn);
    // Integrate in time so bursts on the bus do not dominate the symbol.
    float w=min(dt,4000u)*.001f;
    ++psk.observations;
    psk.zi += w*(s.i * c - s.q * sn);
    psk.zq += w*(s.i * sn + s.q * c);
  } else if (psk.summing) {
    psk.summing = false;
    pskSymbol();
    psk.lastI = psk.zi;
    psk.lastQ = psk.zq;
    psk.lastWindowAt = psk.windowAt;
    float sum = 0, low = psk.parts[0];                              // A new border when it stands out
    byte lowest = 0;
    for (byte i = 0; i < PSK_PARTS; i++) {
      sum += psk.parts[i];
      if (psk.parts[i] < low) { low = psk.parts[i]; lowest = i; }
    }
    if(low<sum/PSK_PARTS*.85f && lowest!=psk.border) {
      int delta=(lowest+PSK_PARTS-psk.border)%PSK_PARTS;
      psk.border=(psk.border+PSK_PARTS+(delta<=PSK_PARTS/2?1:-1))%PSK_PARTS;
    }
  }
}
