#include "../src/ft_receiver.h"
#include "../src/ftx/encode.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>

static int hits,phaseUs,startUs,periodUs;
static void testCountries() {
  for(const char *call:{"SQ5NO","SP1ABC","3Z1ABC","HF5ABC","sn1abc/p","SO1ZZ","SR1ZZ"})
    assert(!strcmp(ft::entity(call),"Poland"));
  for(char c='A';c<='R';c++) {
    char call[]="DA1ZZZ";
    call[1]=c;
    assert(!strcmp(ft::entity(call),"Germany"));
  }
  for(const char *call:{"OK1ZZ","OL1ZZ"}) assert(!strcmp(ft::entity(call),"Czech Republic"));
  assert(!strcmp(ft::entity("EA8/SQ5NO"),"Canary Islands"));
  assert(!strcmp(ft::entity("SQ5NO/DL"),"Germany"));
  assert(!strcmp(ft::entity("SQ5NO/MM"),"?"));
  assert(!strcmp(ft::entity("<...>"),"?"));
}
static void check(const ft::Report &r) {
  assert(phaseUs>=startUs && phaseUs<periodUs);
  printf("%u Hz %s %s\n", r.hz, r.message, ft::entity(r.sender));
  if (!strcmp(r.sender, "SQ5NO")) {
    assert(!strcmp(r.grid, "KO02"));
    assert(!strcmp(ft::entity(r.sender), "Poland"));
    hits |= 1;
  }
  if (!strcmp(r.sender, "K1ABC")) {
    assert(!r.grid[0]);
    if (r.hz > 2700) assert(r.hz == 2875 && abs(r.dtMs) <= 80 && r.snr < 0);
    hits |= 2;
  }
}

static void replay() {
  ft::Receiver rx(ft::FT8);
  assert(rx.ready());
  std::mt19937 rand(7);
  int16_t audio;
  int next = 0;
  hits = 0;
  auto receive = [](const ft::Report &r) {
    printf("%u Hz %s\n", r.hz, r.message);
    if (!strcmp(r.message, "CQ TA6CQ KN70")) hits |= 1;
    if (!strcmp(r.message, "CQ R7IW LN35")) hits |= 2;
    if (!strcmp(r.message, "CQ DX R6WA LN32")) hits |= 4;
  };
  for (int i = 0; i < 180000 && fread(&audio, 2, 1, stdin); ++i) {
    if (i < next) continue;
    rx.sample(i * 1000000LL / 12000, audio, receive);
    next = i + 4 + rand() % 3;
  }
  rx.sample(14999000, 0, receive);
  rx.sample(15000000, 0, receive);
  assert(hits == 7);
}

int main(int argc, char **) {
  if (argc > 1) { replay(); return 0; }
  testCountries();
  int km, bearing;
  assert(ft::path("JO00", "JO10", km, bearing) && km == 141 && bearing == 89);
  assert(!ft::path("ZZ00", "JO10", km, bearing));
  assert(ft::path("KO02AA", "KO02AA", km, bearing) && km == 0 && bearing == -1);
  for (auto mode : {ft::FT8, ft::FT4, ft::FT2}) {
    ft::Receiver rx(mode);
    assert(rx.ready());
    hits = 0;
    int symbol = mode == ft::FT8 ? 160000 : mode == ft::FT4 ? 48000 : 24000;
    periodUs=15000000 >> mode;
    startUs=mode==ft::FT8 ? 12000000 : 105*symbol;
    int length = mode == ft::FT8 ? 79 : 105;
    uint8_t tones[2][105] = {};
    for (int i = 0; i < 2; ++i) {
      ftx_message_t msg;
      assert(ftx_message_encode(&msg, nullptr, i ? "SQ5NO K1ABC -12" : "CQ SQ5NO KO02") == FTX_MESSAGE_RC_OK);
      (mode == ft::FT8 ? ft8_encode : ft4_encode)(msg.payload, tones[i]);
    }
    std::mt19937 rand(7);
    double phase[2] = {};
    int previous = 0;
    for (int t = 0; t <= (15000000 >> mode) + 1000; t += 300 + rand() % 160) {
      int pos = (t - 500000) / symbol;
      double audio = int(rand() % 501) - 250;
      if (t >= 500000 && pos < length) {
        for (int i = 0; i < 2; ++i) {
          phase[i] += 6.283185307 * (t - previous) * ((i ? (mode == ft::FT8 ? 2875 : 2375) : 500) / 1e6 + double(tones[i][pos]) / symbol);
          audio += 6000 * sin(phase[i]);
        }
      }
      previous = t;
      phaseUs=t;
      rx.sample(t, audio, check);
    }
    assert(hits == 3);
    hits = 0;
    for (int t = 1000; t <= (15000000 >> mode) + 1000; t += 500)
      rx.sample((15000000 >> mode) + t, 0, [](const ft::Report &) { assert(false); });
  }
}
