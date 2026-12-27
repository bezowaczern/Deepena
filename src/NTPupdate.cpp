#include "deepena.h"
#include "NTPupdate.h"
#include "radio_clock.h"

static WiFiUDP ntpUdp;                 // Own socket, so NTP replies and control-protocol packets on port 9031 never get mixed up
static bool    ntpUdpStarted = false;

void sendNTPpacket(IPAddress &address) {
  byte packetBuffer[NTP_PACKET_SIZE] = {0};

  packetBuffer[0] = 0b11100011; // LI, Version, Mode
  packetBuffer[2] = 6;          // Polling interval
  packetBuffer[3] = 0xEC;       // Peer clock precision

  packetBuffer[12] = 49;        // Reference identifier
  packetBuffer[13] = 0x4E;
  packetBuffer[14] = 49;
  packetBuffer[15] = 52;

  if (!ntpUdp.beginPacket(address, 123)) return;
  ntpUdp.write(packetBuffer, NTP_PACKET_SIZE);
  ntpUdp.endPacket();
}

static uint8_t       _ntpState   = 0;  // 0=idle, 1=waiting for reply
static unsigned long _ntpSendMs  = 0;
static uint8_t       _ntpFailures = 0; // consecutive failed syncs, for the retry back-off
static const unsigned long NTP_TIMEOUT_MS = 3000;

// Time to wait before the next request: 30 minutes after a good sync. After a failed
// one 30 s, doubling up to 32 minutes, so a sync that fails right after connecting
// (DNS not ready yet, no reply in time) is retried soon without hammering the server.
unsigned long ntpInterval() {
  if (NTPupdated) return 1800000UL;
  return 30000UL << (_ntpFailures < 6 ? _ntpFailures : 6);
}

static void ntpFailed() {
  Deepena::event("NTP failed");
  NTPupdated = false;
  if (_ntpFailures < 255) _ntpFailures++;
}

// Starts an NTP request; ntpPoll() in the main loop takes the reply
void NTPupdate() {
  if (_ntpState == 1) return;  // a request is still in flight
  if (!wifi || WiFi.status() != WL_CONNECTED) {
    NTPupdated = false;
    return;
  }

  IPAddress ntpServerIP;

  if (!ntpUdpStarted) ntpUdpStarted = ntpUdp.begin(localPort);
  if (!ntpUdpStarted) {
    ntpFailed();
    return;
  }

  while (ntpUdp.parsePacket() > 0);     // Drop replies that came in too late

  if (!WiFi.hostByName(ntpServerName, ntpServerIP)) {
    ntpFailed();
    return;
  }

  sendNTPpacket(ntpServerIP);
  _ntpState  = 1;
  _ntpSendMs = millis();
}

void ntpPoll() {
  if (_ntpState != 1) return;

  byte packetBuffer[NTP_PACKET_SIZE];

  int packetSize = ntpUdp.parsePacket();
  if (packetSize >= NTP_PACKET_SIZE && ntpUdp.remotePort() == 123) {
    ntpUdp.read(packetBuffer, NTP_PACKET_SIZE);

    uint64_t secsSince1900 =            // Transmit timestamp, bytes 40-43
      ((uint32_t)packetBuffer[40] << 24) |
      ((uint32_t)packetBuffer[41] << 16) |
      ((uint32_t)packetBuffer[42] << 8)  |
      (uint32_t)packetBuffer[43];
    if (secsSince1900 < 2208988800ULL) secsSince1900 += (1ULL << 32);   // NTP era 1 starts on 7 Feb 2036

    time_t currentTime = (time_t)(secsSince1900 - 2208988800ULL);      // Seconds from 1900 to 1970

    if ((packetBuffer[0]&7)!=4 || (packetBuffer[0]>>6)==3 || !packetBuffer[1] ||
        packetBuffer[1]>15 || currentTime<1704067200) { _ntpState=0; ntpFailed(); return; }
    uint32_t fraction=(uint32_t(packetBuffer[44])<<24)|(uint32_t(packetBuffer[45])<<16)|
                      (uint32_t(packetBuffer[46])<<8)|packetBuffer[47];
    uint32_t us=(uint64_t(fraction)*1000000ULL)>>32;
    RadioClock::network(currentTime,us+(millis()-_ntpSendMs)*500);
    Deepena::event("NTP synchronized");
    NTPupdated = true;
    _ntpFailures = 0;
    _ntpState = 0;
    return;
  }

  if (millis() - _ntpSendMs >= NTP_TIMEOUT_MS) {
    ntpFailed();
    _ntpState = 0;
  }
}
