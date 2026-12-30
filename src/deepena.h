#pragma once
#include "profiles.h"
#include <Arduino.h>

#define DEEPENA_VERSION "2.0.0"
namespace Deepena {
bool webEnglish();
extern NetworkList networks;
void initNetworks();
bool store(const NetworkList &next);
void connect(int attempt);
void connected();
void event(const char *message, int number = -1);
void routes();
const char *debugPin();
bool passwordSaved();
bool resetPassword();
String escape(String s);
}
