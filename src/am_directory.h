#pragma once
#include <stdint.h>
namespace AMDirectory {
struct Station {
  uint16_t khz;
  const char *name,*site,*language;
};
extern const Station stations[];
extern const unsigned size;
}
