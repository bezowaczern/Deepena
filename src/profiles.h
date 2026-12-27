#pragma once
#include <stdint.h>
#include <string.h>

struct NetworkProfile {
  char ssid[33], password[65];
  bool fixed;
  uint32_t ip, gateway, mask;
};

struct NetworkList {
  static constexpr int limit = 5;
  uint8_t count;
  NetworkProfile items[limit];

  bool valid() const {
    if (count > limit) return false;
    for (int i = 0; i < count; ++i)
      if (!items[i].ssid[0] || items[i].ssid[32] || items[i].password[64]) return false;
    return true;
  }
  int find(const char *ssid) const {
    for (int i = 0; i < count; ++i)
      if (!strcmp(items[i].ssid, ssid)) return i;
    return -1;
  }
  bool remove(int i) {
    if (i < 0 || i >= count) return false;
    for (; i + 1 < count; ++i) items[i] = items[i+1];
    items[--count] = {};
    return true;
  }
  bool save(NetworkProfile p) {
    if (!p.ssid[0] || p.ssid[32] || p.password[64]) return false;
    remove(find(p.ssid));
    if (count == limit) return false;
    for (int i = count; i > 0; --i) items[i] = items[i-1];
    items[0] = p;
    ++count;
    return true;
  }
  int candidate(int first, int attempt) const {
    return count && attempt < count ? (first + attempt) % count : -1;
  }
};
