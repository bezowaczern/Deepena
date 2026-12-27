#include "../src/profiles.h"
#include <cassert>
#include <cstdio>

int main() {
  NetworkList list = {};
  assert(list.valid() && list.candidate(0,0) == -1);
  assert(!list.save({}));
  for (int i = 1; i <= 5; ++i) {
    NetworkProfile p = {};
    snprintf(p.ssid, sizeof(p.ssid), "test-%d", i);
    p.fixed = i == 2;
    p.ip = i;
    assert(list.save(p) && list.count == i);
  }
  assert(list.find("test-2") == 3 && list.items[3].fixed && list.items[3].ip == 2);
  assert(!list.save({"overflow"}) && list.count == 5);
  NetworkProfile update = {};
  strcpy(update.ssid, "test-2");
  strcpy(update.password, " spaces retained ");
  assert(list.save(update) && list.count == 5);
  assert(!strcmp(list.items[0].password, " spaces retained ") && !list.items[0].fixed);
  for (int i = 0; i < 5; ++i) assert(list.candidate(3,i) == (3+i)%5);
  assert(list.candidate(3,5) == -1);
  assert(!list.remove(-1) && !list.remove(5));
  assert(list.remove(0) && list.find("test-2") == -1);
  NetworkProfile longest = {};
  memset(longest.ssid, 'a', 32);
  memset(longest.password, 'b', 64);
  assert(list.save(longest) && list.valid());
  NetworkList copy;
  memcpy(&copy, &list, sizeof(copy));
  assert(copy.valid() && !strcmp(copy.items[0].password, longest.password));
  copy.items[0].ssid[32] = 'x';
  assert(!copy.valid());
  while (list.count) assert(list.remove(0));
  assert(list.valid() && list.candidate(0,0) == -1);
  puts("Profile tests passed");
}
