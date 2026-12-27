#include "rds.h"
#include "Tuner_Interface.h"
#include "constants.h"
#include "radio_clock.h"
#include <TimeLib.h>
void readRds() {
  if (band >= BAND_GAP) return;

  radio.readRDS(showrdserrors);
  RDSstatus = radio.rds.hasRDS;

  static uint32_t seen;
  if (RDSstatus && radio.rds.hasCT && seen!=radio.rds.ctReceived) {
    seen=radio.rds.ctReceived;
    RadioClock::receive(radio.rds.time,radio.rds.offset,seen);
  }
  if (radio.rds.hasCompleteGroup && (!radio.rds.rdsAerror || !radio.rds.rdsBerror || !radio.rds.rdsCerror || !radio.rds.rdsDerror)) {
    char hexbuf[5];

    if (RDSSPYUSB || RDSSPYTCP) {
      RDSSPYRDS = F("G:\r\n");
      uint16_t blocks[4] = {radio.rds.rdsA, radio.rds.rdsB,
                            radio.rds.rdsC, radio.rds.rdsD
                           };
      bool errors[4] = {radio.rds.rdsAerror, radio.rds.rdsBerror,
                        radio.rds.rdsCerror, radio.rds.rdsDerror
                       };

      for (uint8_t i = 0; i < 4; i++) {
        if (errors[i]) {
          RDSSPYRDS += F("----");
        } else {
          sprintf(hexbuf, "%04X", blocks[i]);
          RDSSPYRDS += hexbuf;
        }
      }
      RDSSPYRDS += F("\r\n\r\n");

      if (RDSSPYUSB) Serial.print(RDSSPYRDS);
      if (RDSSPYTCP) TcpPrint(RDSSPYRDS);
    }

    if (XDRGTKUSB || XDRGTKTCP) {
      XDRGTKRDS = F("R");
      sprintf(hexbuf, "%04X", radio.rds.rdsB); XDRGTKRDS += hexbuf;
      sprintf(hexbuf, "%04X", radio.rds.rdsC); XDRGTKRDS += hexbuf;
      sprintf(hexbuf, "%04X", radio.rds.rdsD); XDRGTKRDS += hexbuf;

      uint8_t erroutput = 0;                                                  // Error levels of blocks B, C and D in the order XDR-GTK expects
      erroutput |= ((radio.rds.rdsErr >> 8) & 0b00110000) >> 4;
      erroutput |= ((radio.rds.rdsErr >> 8) & 0b00001100);
      erroutput |= ((radio.rds.rdsErr >> 8) & 0b00000011) << 4;

      sprintf(hexbuf, "%X%X", (erroutput >> 4) & 0xF, erroutput & 0xF);
      XDRGTKRDS += hexbuf;
      XDRGTKRDS += '\n';

      if (XDRGTKRDS != XDRGTKRDSold) {
        uint8_t piError = radio.rds.rdsErr >> 14;
        if (piError < 3 && radio.rds.piLocked) {                              // Skip while TEF6686::processRDSGroup() is still feeding piBuffer itself (pre-lock), to avoid double-counting the same sample
          uint8_t piState = radio.rds.piBuffer.add(radio.rds.rdsA, piError);
          if (piState != RdsPiBuffer::STATE_INVALID) {
            DataPrint(F("P"));
            sprintf(hexbuf, "%04X", radio.rds.rdsA);
            DataPrint(hexbuf);
            while (piState--) DataPrint(F("?"));
            DataPrint(F("\n"));
          }
        }
        XDRGTKRDSold = XDRGTKRDS;
        DataPrint(XDRGTKRDS);
      }
    }
    radio.rds.hasCompleteGroup = false;                                       // Consumed; readRDS() only sets it again when a new group arrives
  }
}
