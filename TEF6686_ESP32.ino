#include "src/if_filters.h"
#include "src/deepena.h"
#include "src/ui_language.h"
bool UI::polish=false;
#include "src/console.h"
#include "src/ft.h"
#include "src/battery.h"
static Battery::Gauge battery;
static Battery::Timer batteryTimer;
#include "src/eibi.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include <WiFiClient.h>
#include <EEPROM.h>
#include <Preferences.h>
#include <Wire.h>
#include <math.h>
#include <ESP32Time.h>              // https://github.com/fbiego/ESP32Time
#include <TimeLib.h>                // https://github.com/PaulStoffregen/Time
#include <TFT_eSPI.h>               // https://github.com/PE5PVB/TFT_eSPI_DynamicSpeed
#include <Hash.h>                   // https://github.com/bbx10/Hash_tng/archive/refs/heads/master.zip
#include <RX8010SJ.h>               // https://github.com/Wh1teRabbitHU/RX8010SJ
#include <FS.h>
using fs::FS;
#include <WebServer.h>
#include <SPIFFS.h>
#include "src/NTPupdate.h"
#include "src/WiFiConnect.h"
#include "src/config.h"
#include "src/TEF668X.h"
#include "src/constants.h"
#include "src/dial.h"
#include "src/dial_resume.h"
#include "src/spectrum_data.h"
#include "src/tuning_steps.h"
#include "src/waterfall.h"
#include <new>
#include "src/station_list.h"
#include "src/rds_view.h"
#include "src/panel_logic.h"
#include "src/language.h"
#include "src/tft_panel.h"
#include "src/frequency_input.h"
#include "src/comms.h"
#include "src/rds.h"
#include "src/logbook.h"
#include "src/cw.h"
#include "src/rtc_rx8010.h"
#include "src/radio_clock.h"

#include "src/pins.h"

TFTPanel tft = TFTPanel(240, 320);  // switched to 320 x 240 at boot for an ARS panel

#ifdef DYNAMIC_SPI_SPEED
bool dynamicspi = true;
#else
bool dynamicspi = false;
#endif

bool aftest;
bool autoDST;
bool clockampm;
bool autosquelch = true;
bool localAutoSQ;
bool tunerLost=false;
static unsigned appliedPanoramaHz=0;
bool batterydetect = true;
const char* resetReasonText = "unknown";                                                      // Diagnostics (issue #988): why the ESP32 last started
unsigned int wifiDisconnects;                                                                   // Wi-Fi links lost after a successful connection
static volatile bool wifiWasConnected;
bool arsdisplay;
const byte freqInputBands[FREQ_INPUT_BANDS] = {
  BAND_FM, BAND_OIRT, BAND_LW, BAND_MW, BAND_SW,
#ifdef HAS_AIR_BAND
  BAND_AIR
#endif
};
bool direction;
byte audiofeedback;
bool externaltune;
bool firstTouchHandled = false;
bool fmsi;
bool fullsearchrds;
bool hasFMSI;
bool invertdisplay;
bool leave;
bool lwmwstepsize;
#ifdef HAS_AIR_BAND
bool airstepsize;
#endif
bool NTPupdated;
bool optenc;
bool RDSSPYTCP;
bool RDSSPYUSB;
bool RDSstatus;
bool rtcset;
bool scandxmode;
bool scanholdflag;
bool scanholdonsignal;
bool scanmem;
bool scanmute;
bool seek;
bool seekinit;
bool usesquelch;
bool softmuteam;
bool softmutefm;
bool SQ;
bool StereoToggle;
bool store;
bool touch_detect;
bool tuned;
bool USBmode;
bool XDRGTKTCP;
bool XDRGTKUSB;
bool XDRMute;
bool XDRScan;
bool wifi;
bool wificonnected;
bool wifiStaticIP;
uint32_t wifiIP;
uint32_t wifiGateway;
uint32_t wifiSubnet;
byte af;
byte amagc;
byte amnb;
byte amscansens;
byte audiomode;
byte band;
byte BWset;
byte BWsets[BW_PLACES][BW_KINDS];  // The filter per band and per kind of mode, see BWsetOfBand()
bool rttyReverse;                 // Mark and space swapped
bool agcFast;
byte rttyMode;                    // 45.45 Bd / 170 Hz, 50 Bd / 450 Hz, 75 Bd / 170 Hz
static const int rttyShifts[] = {170, 450, 170};
byte BWsetFM;
byte chipmodel;
byte hardwaremodel;
byte ContrastSet;
byte displayflip;
byte EQset;
byte fmagc;
byte fmscansens;
byte fmdefaultstepsize;
byte fmnb;
byte fmdeemphasis;
byte amcodect;
byte amcodectcount;
byte amgain;
byte HighCutLevel;
byte HighCutOffset;
byte iMSset;
byte memorypos;
byte memoryposprevious;
byte rotarymode;
byte scancancel;
byte scanstart;
byte scanstop;
byte scanhold;
byte showrdserrors;
byte stationlistid;
byte stepsize;
bool finestep;                         // When stepsize is 0: 10 Hz in place of 100 Hz for SSB, 1 kHz in place of the default step for FM
byte StereoLevel;
byte subnetclient;
byte TEF;
byte tunemode;
byte unit;
byte spispeed;
char eonpicodeold[20][6];
char programTypePrevious[18];
int AGC;
int AMLevelOffset;
int DeEmphasis;
static byte lmModes[2];
volatile int rotary;                        // Written by the encoder interrupt handler
volatile int rotaryclicks;                   // Clicks since rotary was last handled, below 0 is the same way as rotary -1
volatile int rotarycounter;
int Squelch;
int Stereostatus;
int16_t OStatus;
int16_t SStatus;
int16_t MP;
int8_t LevelOffset;
int8_t LowLevelSet;
int8_t NTPoffset;    // UTC offset of the clock in whole hours
byte NTPoffsetmin;   // and 0, 15, 30 or 45 minutes further from UTC
int8_t CN;
int8_t VolSet;
IPAddress remoteip;
String RabbitearsUser;
String RDSSPYRDS;
String XDRGTK_key;
String XDRGTKRDS;
String XDRGTKRDSold;
uint16_t BW;
static uint32_t autoWidthHz;
static uint16_t autoWidthKHz;
uint16_t MStatus;
uint16_t TouchCalData[5];
uint16_t USN;
uint16_t WAM;
unsigned int ConverterSet;
unsigned int frequency;
unsigned int frequency_OIRT;
unsigned int frequency_AM;
unsigned int frequency_LW;
unsigned int frequency_MW;
unsigned int frequency_SW;
#ifdef HAS_AIR_BAND
unsigned int frequency_AIR;
unsigned int AIRHighEdgeSet;
unsigned int AIRLowEdgeSet;
#endif
unsigned int frequencyold;
unsigned int HighEdgeOIRTSet;
unsigned int HighEdgeSet;
unsigned int LowEdgeOIRTSet;
unsigned int logcounter;
unsigned int LowEdgeSet;
unsigned int LWHighEdgeSet;
unsigned int LWLowEdgeSet;
unsigned int MWHighEdgeSet;
unsigned int MWLowEdgeSet;
unsigned int SWHighEdgeSet;
unsigned int SWLowEdgeSet;
unsigned long aftimer;
unsigned long keypadtimer;
unsigned long keypadpolltimer;
bool keypadpresent;
unsigned long NTPtimer;
volatile unsigned long rotarytimer;
unsigned long scantimer;
unsigned long tottimer;
unsigned long tuningtimer;
unsigned long udplogtimer;

mem presets[EE_PRESETS_CNT];
TEF6686 radio;
ESP32Time rtc(0);

WiFiConnect wc;
WiFiServer Server(7373);
WiFiClient RemoteClient;
WiFiUDP Udp;
WebServer webserver(80);

static void IRAM_ATTR RotaryClick(int direction);

void IRAM_ATTR read_encoder();                                                                // The attribute goes on the prototype only; a second IRAM_ATTR on the definition would be ignored

static void identifyTuner() {
  uint16_t device, hw, sw;
  radio.getIdentification(device,hw,sw);
  if (TEF != (highByte(hw) * 100 + highByte(sw))) { TEF=0; SetTunerPatch(); }

  // The type after switching on FMSI, the name is that of the chip itself
  hasFMSI = lowByte(device) == 1 || lowByte(device) == 3;
  if (!hasFMSI) fmsi = false;
  fullsearchrds = hasFMSI && TEF == 205;                                                       // The V102 does not have this RDS decoder

  const char *chip = nullptr;
  uint16_t model = tunerModel ? tunerModel : device;
  switch (model) {
    case 0x090E: chipmodel = 0; chip = "TEF6686 Lithio"; break;
    case 0x0901: chipmodel = 1; chip = "TEF6687 Lithio"; break;
    case 0x0909: chipmodel = 2; chip = "TEF6688 Lithio"; break;
    case 0x0903: chipmodel = 3; chip = "TEF6689 Lithio"; break;

  }
  if (!chip) {
    tftPrint(ACENTER,UI::tr("Tuner error","Błąd tunera"),160,165,TFT_RED,TFT_BLACK,16);
    while(true) delay(100);
  }
}

static void pollBattery();

void Touch_IRQ_Handler();
#include "src/physical_impl.h"

void setup() {

  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
#ifndef ATTAKY                                                                                  // Drive strength of the SPI lines on the reference board
  gpio_set_drive_capability((gpio_num_t) 5, GPIO_DRIVE_CAP_0);
  gpio_set_drive_capability((gpio_num_t) 16, GPIO_DRIVE_CAP_0);
  gpio_set_drive_capability((gpio_num_t) 17, GPIO_DRIVE_CAP_0);
  gpio_set_drive_capability((gpio_num_t) 18, GPIO_DRIVE_CAP_0);
  gpio_set_drive_capability((gpio_num_t) 19, GPIO_DRIVE_CAP_0);
  gpio_set_drive_capability((gpio_num_t) 21, GPIO_DRIVE_CAP_0);
  gpio_set_drive_capability((gpio_num_t) 22, GPIO_DRIVE_CAP_0);
  gpio_set_drive_capability((gpio_num_t) 23, GPIO_DRIVE_CAP_0);
#endif

  EEPROM.begin(EE_TOTAL_CNT);
  if (EEPROM.readByte(EE_BYTE_CHECKBYTE) != EE_CHECKBYTE_VALUE) DefaultSettings();

  // A build with ARS defined in the TFT_eSPI User_Setup keeps working: the panel type
  // defaults to ARS for an erased setting.
#ifdef ARS
  arsdisplay = EEPROM.readByte(EE_BYTE_ARS_DISPLAY) != 0;
#else
  arsdisplay = EEPROM.readByte(EE_BYTE_ARS_DISPLAY) == 1;
#endif
  frequency = EEPROM.readUInt(EE_UINT16_FREQUENCY_FM);
  frequency_OIRT = EEPROM.readUInt(EE_UINT16_FREQUENCY_OIRT);
  VolSet = EEPROM.readByte(EE_BYTE_VOLSET);
  ConverterSet = EEPROM.readUInt(EE_UINT16_CONVERTERSET);
  LowEdgeSet = Stations::lowKHz/100;
  HighEdgeSet = Stations::highKHz/100;
  ContrastSet = EEPROM.readByte(EE_BYTE_CONTRASTSET);
  StereoLevel = EEPROM.readByte(EE_BYTE_STEREOLEVEL);
  HighCutLevel = EEPROM.readByte(EE_BYTE_HIGHCUTLEVEL);
  HighCutOffset = EEPROM.readByte(EE_BYTE_HIGHCUTOFFSET);
  LevelOffset = EEPROM.readByte(EE_BYTE_LEVELOFFSET);
  radio.rds.rtbuffer = EEPROM.readByte(EE_BYTE_RTBUFFER);
  audiofeedback = EEPROM.readByte(EE_BYTE_EDGEBEEP);
  if (audiofeedback > 1) audiofeedback = 0;
  softmuteam = EEPROM.readByte(EE_BYTE_SOFTMUTEAM);
  softmutefm = EEPROM.readByte(EE_BYTE_SOFTMUTEFM);
  frequency_AM = EEPROM.readUInt(EE_UINT16_FREQUENCY_AM);
  showrdserrors = EEPROM.readByte(EE_BYTE_SHOWRDSERRORS);
  TEF = EEPROM.readByte(EE_BYTE_TEF);
  displayflip = EEPROM.readByte(EE_BYTE_DISPLAYFLIP);
  rotarymode = EEPROM.readByte(EE_BYTE_ROTARYMODE);
  tunemode = TUNE_MAN;
  stepsize = EEPROM.readByte(EE_BYTE_STEPSIZE);
  if (stepsize>4) stepsize=0;
  optenc = EEPROM.readByte(EE_BYTE_OPTENC);
  iMSset = EEPROM.readByte(EE_BYTE_IMSSET);
  EQset = EEPROM.readByte(EE_BYTE_EQSET);
  band = EEPROM.readByte(EE_BYTE_BAND);
  if (!BandSelectable(band)) band=BAND_FM;
  LowLevelSet = EEPROM.readByte(EE_BYTE_LOWLEVELSET);
  memorypos = EEPROM.readByte(EE_BYTE_MEMORYPOS);
  if (memorypos>=EE_PRESETS_CNT) memorypos=0;
  memoryposprevious = memorypos;
  radio.rds.region = EEPROM.readByte(EE_BYTE_REGION);
  radio.underscore = EEPROM.readByte(EE_BYTE_RDS_UNDERSCORE);
  USBmode = EEPROM.readByte(EE_BYTE_USBMODE);
  wifi = EEPROM.readByte(EE_BYTE_WIFI);
  subnetclient = EEPROM.readByte(EE_BYTE_SUBNETCLIENT);
  wifiStaticIP = (EEPROM.readByte(EE_BYTE_WIFI_STATICIP) == 1);
  wifiIP = EEPROM.readUInt(EE_UINT16_WIFI_IP);
  wifiGateway = EEPROM.readUInt(EE_UINT16_WIFI_GATEWAY);
  wifiSubnet = EEPROM.readUInt(EE_UINT16_WIFI_SUBNET);
  radio.rds.filter = EEPROM.readByte(EE_BYTE_RDS_FILTER);
  radio.rds.pierrors = EEPROM.readByte(EE_BYTE_RDS_PIERRORS);
  frequency_LW = EEPROM.readUInt(EE_UINT16_FREQUENCY_LW);
  frequency_MW = EEPROM.readUInt(EE_UINT16_FREQUENCY_MW);
  frequency_SW = EEPROM.readUInt(EE_UINT16_FREQUENCY_SW);
#ifdef HAS_AIR_BAND
  frequency_AIR = EEPROM.readUInt(EE_UINT16_FREQUENCY_AIR);
  if (frequency_AIR < FREQ_AIR_LOW_EDGE_MIN || frequency_AIR > FREQ_AIR_HIGH_EDGE_MAX) frequency_AIR = FREQ_AIR_DEFAULT;   // Never stored yet
#endif
  XDRGTK_key = EEPROM.readString(EE_STRING_XDRGTK_KEY);
  RabbitearsUser = EEPROM.readString(EE_STRING_RABBITEARSUSER);
  usesquelch = EEPROM.readByte(EE_BYTE_USESQUELCH);
  amnb = EEPROM.readByte(EE_BYTE_AM_NB);
  fmnb = EEPROM.readByte(EE_BYTE_FM_NB);
  audiomode = EEPROM.readByte(EE_BYTE_AUDIOMODE);
  hardwaremodel = EEPROM.readByte(EE_BYTE_HARDWARE_MODEL);
#ifdef ATTAKY
  hardwaremodel = PORTABLE_TOUCH_ILI9341;                                                       // Always the touch model on this hardware
#endif
  fmdefaultstepsize = EEPROM.readByte(EE_BYTE_FMDEFAULTSTEPSIZE);
  if (fmdefaultstepsize>2) fmdefaultstepsize=1;
  AMLevelOffset = EEPROM.readInt(EE_INT16_AMLEVELOFFSET);
  unit = EEPROM.readByte(EE_BYTE_UNIT);
  af = EEPROM.readByte(EE_BYTE_AF);
  // AF cannot work behind a converter: the RDS AF list carries the real broadcast
  // frequencies, which do not exist on the tuner side of the converter.
  if (ConverterSet != 0 && af != 0) {
    af = 0;
    EEPROM.writeByte(EE_BYTE_AF, 0);
    EEPROM.commit();
  }
  radio.rds.afreg = (af == 2);
  StereoToggle = EEPROM.readByte(EE_BYTE_STEREO);
  amcodect = EEPROM.readByte(EE_BYTE_AM_CO_DECT);
  amcodectcount = EEPROM.readByte(EE_BYTE_AM_CO_DECT_COUNT);
  amgain = EEPROM.readByte(EE_BYTE_AM_RF_GAIN);
  radio.rds.sortaf = EEPROM.readByte(EE_BYTE_SORTAF);
  stationlistid = EEPROM.readByte(EE_BYTE_STATIONLISTID);
  BWsetFM = EEPROM.readByte(EE_BYTE_BWSET_FM);
  BWLoad();
  byte pitch = EEPROM.readByte(EE_BYTE_CWPITCH);
  radio.cwPitch = pitch >= 40 && pitch <= 100 ? pitch * 10 : 700;
  radio.cwReverse = EEPROM.readByte(EE_BYTE_CWREVERSE) == 1;
  rttyReverse = EEPROM.readByte(EE_BYTE_RTTYREVERSE) == 1;
  agcFast = EEPROM.readByte(EE_BYTE_AGC_FAST) == 1;
  radio.setSSBAGC(agcFast);
  radio.samSide = EEPROM.readByte(EE_BYTE_SAM_SIDE);
  if (radio.samSide > 2) radio.samSide = 0;
  radio.nr=VoiceNR::legacy(EEPROM.readByte(EE_BYTE_NR));
  rttyMode = EEPROM.readByte(EE_BYTE_RTTY_MODE);
  if (rttyMode > 2) rttyMode = 0;
  radio.rttyShift = rttyShifts[rttyMode];
  lmModes[0]=EEPROM.readByte(EE_BYTE_LMDEMOD);
  lmModes[1]=EEPROM.readByte(EE_BYTE_MWDEMOD);
  radio.demod = EEPROM.readByte(EE_BYTE_AMDEMOD);
  if (radio.demod > DEMOD_FT2 || radio.demod == DEMOD_WFM) radio.demod = DEMOD_AM;                                          // Never stored yet
  radio.demodAIR = EEPROM.readByte(EE_BYTE_AIRDEMOD);

  if (radio.demodAIR > DEMOD_FT2) radio.demodAIR = DEMOD_AM;
  radio.rds.fastps = EEPROM.readByte(EE_BYTE_FASTPS);
#ifdef HAS_AIR_BAND
  airstepsize = EEPROM.readByte(EE_BYTE_AIRSTEPSIZE) == 1;
#endif
  spispeed = EEPROM.readByte(EE_BYTE_SPISPEED);
  amscansens = EEPROM.readByte(EE_BYTE_AMSCANSENS);
  fmscansens = EEPROM.readByte(EE_BYTE_FMSCANSENS);

  fmagc = EEPROM.readByte(EE_BYTE_FMAGC);
  amagc = EEPROM.readByte(EE_BYTE_AMAGC);
  fmsi = EEPROM.readByte(EE_BYTE_FMSI);
  scanstart = EEPROM.readByte(EE_BYTE_SCANSTART);
  scanstop = EEPROM.readByte(EE_BYTE_SCANSTOP);
  scanhold = EEPROM.readByte(EE_BYTE_SCANHOLD);
  scanmem = EEPROM.readByte(EE_BYTE_SCANMEM);
  scancancel = EEPROM.readByte(EE_BYTE_SCANCANCEL);
  scanmute = EEPROM.readByte(EE_BYTE_SCANMUTE);
  localAutoSQ = autosquelch = EEPROM.readByte(EE_BYTE_AUTOSQUELCH)==1;
  scanholdonsignal = EEPROM.readByte(EE_BYTE_WAITONLYONSIGNAL);
  TouchCalData[0] = EEPROM.readUInt(EE_UINT16_CALTOUCH1);
  TouchCalData[1] = EEPROM.readUInt(EE_UINT16_CALTOUCH2);
  TouchCalData[2] = EEPROM.readUInt(EE_UINT16_CALTOUCH3);
  TouchCalData[3] = EEPROM.readUInt(EE_UINT16_CALTOUCH4);
  TouchCalData[4] = EEPROM.readUInt(EE_UINT16_CALTOUCH5);
  invertdisplay = EEPROM.readByte(EE_BYTE_INVERTDISPLAY);
  NTPoffset = EEPROM.readByte(EE_BYTE_NTPOFFSET);
  NTPoffsetmin = EEPROM.readByte(EE_BYTE_NTPOFFSET_MIN);
  if (NTPoffsetmin > 45) NTPoffsetmin = 0;  // new byte reads 0xFF
  autoDST = EEPROM.readByte(EE_BYTE_AUTODST);
  RadioClock::load(NTPoffset*4+(NTPoffset<0 ? -1 : 1)*(NTPoffsetmin/15),autoDST);
  clockampm = EEPROM.readByte(EE_BYTE_CLOCKAMPM)==1;
  logcounter = EEPROM.readUInt(EE_UINT16_LOGCOUNTER);
  radio.rds.PICTlock = EEPROM.readUInt(EE_UINT16_PICTLOCK);

  ApplySPISpeed();

  LWLowEdgeSet = FREQ_LW_LOW_EDGE_MIN;
  LWHighEdgeSet = FREQ_LW_HIGH_EDGE_MAX;
  Console::loadRegion();
  pinMode(BANDBUTTON,INPUT);
  pinMode(BWBUTTON,INPUT);
  Physical::load();
  SWLowEdgeSet = FREQ_SW_LOW_EDGE_MIN;
  SWHighEdgeSet = FREQ_SW_HIGH_EDGE_MAX;
#ifdef HAS_AIR_BAND
  AIRLowEdgeSet = FREQ_AIR_LOW_EDGE_MIN;
  AIRHighEdgeSet = FREQ_AIR_HIGH_EDGE_MAX;
#endif
  LowEdgeOIRTSet = FREQ_FM_OIRT_START;
  HighEdgeOIRTSet = FREQ_FM_OIRT_END;

  for (int i = 0; i < EE_PRESETS_CNT; i++) presets[i].band = EEPROM.readByte(i + EE_PRESETS_BAND_START);
  for (int i = 0; i < EE_PRESETS_CNT; i++) presets[i].frequency = EEPROM.readUInt((i * 4) + EE_PRESETS_FREQUENCY_START);
  for (int i = 0; i < EE_PRESETS_CNT; i++) presets[i].bw = EEPROM.readByte(i + EE_PRESET_BW_START);
  for (int i = 0; i < EE_PRESETS_CNT; i++) presets[i].ms = EEPROM.readByte(i + EE_PRESET_MS_START);
  for (int i = 0; i < EE_PRESETS_CNT; i++) {                                                     // Stored as the mode + 1, so 0 from before is no mode
    byte stored = EEPROM.readByte(i + EE_PRESET_DEMOD_START);
    presets[i].demod = stored >= 1 && stored <= DEMOD_FT2 + 1 ? stored - 1 : 255;
  }
  for (int i = 0; i < EE_PRESETS_CNT; i++) presets[i].fine = EEPROM.readByte(i + EE_PRESET_FINE_START);

  for (int i = 0; i < EE_PRESETS_CNT; i++) {
    for (int y = 0; y < 9; y++) {
      presets[i].RDSPS[y] = EEPROM.readByte((i * 9) + y + EE_PRESETS_RDSPS_START);
    }
    for (int y = 0; y < 5; y++) {
      presets[i].RDSPI[y] = EEPROM.readByte((i * 5) + y + EE_PRESETS_RDSPI_START);
    }
  }

  if (USBmode) Serial.begin(19200); else Serial.begin(115200);
  Serial.setTimeout(100);                                                                       // readStringUntil() waits at most 100 ms for a line end

  switch (esp_reset_reason()) {                                                                 // Diagnostics (issue #988)
    case ESP_RST_POWERON: resetReasonText = "power-on"; break;
    case ESP_RST_SW: resetReasonText = "software restart"; break;
    case ESP_RST_PANIC: resetReasonText = "panic (crash)"; break;
    case ESP_RST_INT_WDT: resetReasonText = "interrupt watchdog"; break;
    case ESP_RST_TASK_WDT: resetReasonText = "task watchdog"; break;
    case ESP_RST_WDT: resetReasonText = "other watchdog"; break;
    case ESP_RST_DEEPSLEEP: resetReasonText = "wake from deep sleep"; break;
    case ESP_RST_BROWNOUT: resetReasonText = "brownout"; break;
    case ESP_RST_EXT: resetReasonText = "external reset"; break;
    default: resetReasonText = "unknown"; break;
  }

  switch (band) {
    case BAND_LW:
      frequency_LW = frequency_AM;
      if (stepsize > 3) stepsize = 3;
      break;
    case BAND_MW:
      frequency_MW = frequency_AM;
      if (stepsize > 3) stepsize = 3;
      break;
    case BAND_SW: frequency_SW = frequency_AM; break;
    case BAND_FM:
      if (frequency<LowEdgeSet*10 || frequency>HighEdgeSet*10) frequency=8750;
      break;
    case BAND_OIRT:
      if (frequency_OIRT<LowEdgeOIRTSet || frequency_OIRT>HighEdgeOIRTSet) frequency_OIRT=LowEdgeOIRTSet;
      break;
  }

  if (arsdisplay) tft.setPanelSize(320, 240);

#ifndef DYNAMIC_SPI_SPEED
  tft.setSPISpeed(SPI_FREQUENCY / 1000000);                                                   // The library starts at 0 MHz until told otherwise
#endif
  tft.init();
  tft.initDMA();

  SetDisplayRotation();

  tft.invertDisplay(!invertdisplay);

#ifdef ATTAKY
  AttakyInit();                                                                                 // Main bus, key matrix and touch controller
#else
  pinMode(BANDBUTTON, INPUT);
  pinMode(MODEBUTTON, INPUT);
  pinMode(BWBUTTON, INPUT);
  pinMode(ROTARY_BUTTON, INPUT);
  pinMode(ROTARY_PIN_A, INPUT);
  pinMode(ROTARY_PIN_B, INPUT);
  pinMode (STANDBYLED, OUTPUT);
  pinMode(TOUCHIRQ, INPUT);
  pinMode(EXT_IRQ, INPUT_PULLUP);
  digitalWrite(STANDBYLED, HIGH);

  Physical::inputs(true);
  attachInterrupt(digitalPinToInterrupt(ROTARY_PIN_A), read_encoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ROTARY_PIN_B), read_encoder, CHANGE);
#endif

  tft.setSwapBytes(true);
  SPIFFS.begin(true);

  tft.setTouch(TouchCalData);
  tft.fillScreen(TFT_BLACK);
  analogWrite(CONTRASTPIN,map(ContrastSet,0,100,15,255));
  if (Physical::cfg.touch && ReadButton(BWBUTTON)==LOW && ReadButton(MODEBUTTON)==LOW) {
    while (ReadButton(BWBUTTON)==LOW || ReadButton(MODEBUTTON)==LOW) delay(10);
    tftPrint(ACENTER,UI::tr("Touch the corners","Dotknij narożników"),160,104,0xFF9B,TFT_BLACK,16);
    tft.calibrateTouch(TouchCalData,0x3EFA,TFT_BLACK,15);
    tft.setTouch(TouchCalData);
    if(Physical::cfg.flip!=!!EEPROM.readByte(EE_BYTE_DISPLAYFLIP)) TouchCalData[4]^=6;
    for (int i=0;i<5;i++) EEPROM.writeUInt(EE_UINT16_CALTOUCH1+i*4,TouchCalData[i]);
    EEPROM.commit();
    if(Physical::cfg.flip!=!!EEPROM.readByte(EE_BYTE_DISPLAYFLIP)) TouchCalData[4]^=6;
    tft.fillScreen(TFT_BLACK);
  }
  tftPrint(ACENTER,"Deepena",160,65,0x3EFA,TFT_BLACK,28);
  tftPrint(ACENTER,"SQ5NO  /  " DEEPENA_VERSION,160,119,0xFF9B,TFT_BLACK,16);
  TEF = EEPROM.readByte(EE_BYTE_TEF);
  if (TEF != 102 && TEF != 205) SetTunerPatch();
  radio.init(TEF);
  identifyTuner();
  Console::loadDial();
  radio.power(0);
  ApplySPISpeed();
#ifdef TUNE_PROBE
  extern void TuneProbe(byte version);                                                          // Test builds only, see tuneprobe.ini
  TuneProbe(TEF);
#endif

  Wire.beginTransmission(0x20);
  Wire.write(0x06);
  Wire.write(0xFF);
  Wire.write(0xFF);
  keypadpresent = (Wire.endTransmission() == 0);
  if (keypadpresent) {
    // Let the inputs settle, then discard one sample. The read also clears a pending INT.
    delay(50);
    Wire.beginTransmission(0x20);
    Wire.write(0x00);
    Wire.endTransmission();
    Wire.requestFrom(0x20, 2);
    while (Wire.available()) Wire.read();
  }

  if (rx8010_init()) {
    struct tm t{};
    if (rx8010_getTime(&t) && t.tm_year>=124 && t.tm_year<138) {
      RadioClock::source="RTC";
      rtc.setTime(mktime(&t));
      rtcset = true;
    }
  }

  if (!SPIFFS.exists("/logbook.csv")) handleCreateNewLogbook();

  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {                                   // Count links lost after a good connection, not the retries while connecting
    if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) wifiWasConnected = true;
    if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED && wifiWasConnected) {
      wifiWasConnected = false;
      wifiDisconnects++;
    }
  });
  radio.clearRDS(fullsearchrds);
  radio.setMute();
  ApplyTunerSettings();

  if (ConverterSet >= 200) {
    Wire.beginTransmission(0x12);
    Wire.write(ConverterSet >> 8);
    Wire.write(ConverterSet & (0xFF));
    Wire.endTransmission();
  }

  SelectBand();
  Console::restoreDial();

  if (audiofeedback) radio.tone(50, -5, 2000);
  if (!usesquelch) radio.setUnMute();

  // Measure after the tuner and display have settled, before connecting.
  pollBattery();
  tottimer = millis();
}

void cancelDXScan() {
  scandxmode=false;
  scanholdflag=false;
  if (XDRGTKUSB || XDRGTKTCP) DataPrint("J0\n");
}

void startFMDXScan() {
  if (band>=BAND_GAP) { band=BAND_FM; SelectBand(); }
  finestep=false;
  seek=false;
  scanholdflag=false;
  scantimer=millis();
  scandxmode=true;
  if (XDRGTKUSB || XDRGTKTCP) DataPrint("J1\n");
}

static void pollScan() {
  if (!scandxmode) return;
  unsigned elapsed=millis()-scantimer;
  if (elapsed<110) return;
  bool detected=USN<fmscansens*30 && WAM<230 && abs(OStatus)<80;
  if ((scancancel==SIGNAL && detected) || (scancancel==CORRECTPI && RDSstatus && radio.rds.piLocked)) {
    cancelDXScan();
    return;
  }
  scanholdflag |= detected;
  if ((!scanholdonsignal || scanholdflag) && elapsed<(scanhold ? scanhold*1000UL : 500UL)) return;
  scanholdflag=false;
  if (scanmem) {
    byte start=min(int(scanstart),EE_PRESETS_CNT-1);
    byte end=constrain(int(scanstop),int(start),EE_PRESETS_CNT-1);
    bool found=false;
    for (int i=start; i<=end; ++i) {
      memorypos=memorypos<start || memorypos>=end ? start : memorypos+1;
      auto &p=presets[memorypos];
      if (IsStationEmpty() || (p.band!=BAND_FM && p.band!=BAND_OIRT)) continue;
      if (p.band==BAND_FM) frequency=p.frequency; else frequency_OIRT=p.frequency;
      band=p.band;
      SelectBand();
      if (p.fine>0 && p.fine<=9) radio.SetFreq(p.frequency,p.fine);
      found=true;
      break;
    }
    if (!found) { cancelDXScan(); return; }
  } else {
    TuneUp();
    ShowFreq(0);
  }
  AnnounceFreq();
  scantimer=millis();
}

// ADC2 on the original ESP32 is reserved for the entire Wi-Fi driver
// lifetime. Modem sleep alone is insufficient. Run in the main loop, never
// from a timer ISR or while a synchronous schedule transfer is in progress.
static void pollBattery() {
  const bool resume=wifi;
  if(resume) {
    wifiWasConnected=false; // planned disconnect, not a radio link failure
    wifi=false;             // runtime only, never persisted
    tryWiFi();
    delay(5);
  }
  // Confirm the cold reading before starting Wi-Fi, without extra disconnects.
  const bool boot=batteryTimer.attempts==0;
  int previous=0;
  for(int attempt=0;attempt<4;attempt++) {
    if(attempt) delay(boot && previous ? 250 : 40);
    batterydetect=BatteryPresent();
    if(battery.missed) continue;
    if(!boot || (previous && abs(battery.mv-previous)<12)) break;
    previous=battery.mv;
  }
  batteryTimer.restart(millis());
  if(resume) {
    wifi=true;
    tryWiFi();
  }
}

void loop() {
  wifiPoll();
  if (wifi && WiFi.status()==WL_CONNECTED) {
    webserver.handleClient();
    ntpPoll();
    if (millis()-NTPtimer >= ntpInterval()) { NTPupdate(); NTPtimer=millis(); }
  } else NTPupdated=false;
  if(Console::sweeping()) {
    Console::sweepTick();
    Console::poll();
    delay(1);
    return;
  }
  Communication();
  RDSSpyCheck();
  static byte previous=255;
  if (previous!=band) {
    previous=band;
    Deepena::event("Band",band);
  }
  radio.amOnly = band==BAND_LW || band==BAND_MW;
  radio.updateLevel(!WFMActive(),TextActive());
  EibiTune(band>=BAND_LW && band<=BAND_SW && !TextActive() && !seek && !scandxmode ? Console::dial()/1000 : 0,rtcset);
  FT::poll(Console::dial());
  if(!tunerLost && appliedPanoramaHz!=Console::panoramaHz())doBW();
  CWDecode();
  if (seek) Seek(direction);
  static uint32_t lastStatus;
  if (millis()-lastStatus>=30) {
    lastStatus=millis();
    autoWidthKHz=0;
    bool ok;
    if (FMTuned()) {
      ok=radio.getStatus(SStatus,USN,WAM,OStatus,BW,MStatus,CN);
      if (ok && band<BAND_GAP && !BWset && BW) {
        autoWidthHz=Console::dial();
        autoWidthKHz=BW;
      }
    } else ok=radio.getStatusAM(SStatus,USN,WAM,OStatus,BW,MStatus,CN);
    static byte failures;
    if (ok) failures=0;
    else if (failures<10) ++failures;
    if (tunerLost!=(failures>=10)) {
      tunerLost=failures>=10;
      Deepena::event(tunerLost ? "TEF I2C offline" : "TEF I2C online");
      Console::tunerChanged();
    }
    if (tunerLost) { SStatus=0; CN=0; }
    Stereostatus=FMTuned() && radio.getStereoStatus();
    doSquelch();
  }
  if (!tunerLost && band<BAND_GAP && millis()-tuningtimer>=200) readRds();
  if (batteryTimer.due(millis(),!battery.mv)) pollBattery();
  pollScan();
  if (wifi && remoteip!=IPAddress(0,0,0,0) && millis()-udplogtimer>=500) {
    sendUDPlog();
    udplogtimer=millis();
  }
  Console::poll();
  Console::saveDialIfStable();
  if (store && millis()-tuningtimer>=2000 && !XDRGTKTCP && !XDRGTKUSB) {
    // Only actual settings changes dirty the EEPROM buffer.
    EEPROM.commit();
    store=false;
  }
  delay(1);
}

bool BandSelectable(byte b) {
  return b<=BAND_AIR && b!=BAND_GAP;
}
void ApplyTunerSettings() {
  radio.setVolume(VolSet);
  radio.setOffset(LevelOffset);
  radio.setAMOffset(AMLevelOffset);
  if (band > BAND_GAP && band != BAND_AIR) {
    radio.setAMCoChannel(amcodect, amcodectcount);
    radio.setAMAttenuation(amgain);
  }
  if (band < BAND_GAP) {
    radio.setiMS(iMSset == 0);
    radio.setEQ(EQset == 0);
  }
  radio.setStereoLevel(StereoLevel);
  radio.setHighCutLevel(HighCutLevel);
  radio.setHighCutOffset(HighCutOffset);
  if (!StereoToggle) radio.setMono(true);
  radio.setSoftmuteFM(softmutefm);
  radio.setSoftmuteAM(softmuteam);
  radio.setAMNoiseBlanker(amnb);
  radio.setFMNoiseBlanker(fmnb);
  radio.setAudio(audiomode);
  radio.setDeemphasis(fmdeemphasis);
  radio.setAGC(fmagc);
  radio.setAMAGC(amagc);
  radio.setFMSI(fmsi ? 2 : 1);
  if (radio.mute) radio.setMute(); else radio.setUnMute();
}

bool AirBandAvailable() {
#ifdef HAS_AIR_BAND
  return true;
#else
  return false;
#endif
}

void LimitAMFrequency() {
  switch (band) {
    case BAND_LW:
      frequency_AM = frequency_LW;
      if (frequency_AM > LWHighEdgeSet || frequency_AM < LWLowEdgeSet) {
        frequency_AM = LWLowEdgeSet;
      }
      break;
    case BAND_MW:
      frequency_AM = frequency_MW;
      if (frequency_AM > MWHighEdgeSet || frequency_AM < MWLowEdgeSet) {
        frequency_AM = MWLowEdgeSet;
      }
      break;
    case BAND_SW:
      frequency_AM = frequency_SW;
      if (frequency_AM > SWHighEdgeSet || frequency_AM < SWLowEdgeSet) {
        frequency_AM = SWLowEdgeSet;
      }
      break;
#ifdef HAS_AIR_BAND
    case BAND_AIR:
      frequency_AM = frequency_AIR;
      if (frequency_AM > AIRHighEdgeSet || frequency_AM < AIRLowEdgeSet) {
        frequency_AM = AIRLowEdgeSet;
      }
      break;
#endif
  }
}

void SelectBand() {
  radio.amOnly = band==BAND_LW || band==BAND_MW;
  if (radio.amOnly) {
    byte mode=lmModes[band-BAND_LW];
    radio.demodLM=supportsMode(band,mode,radio.hasSAM(),radio.hasToneFilter()) ? mode : DEMOD_AM;
  }
  if (band>BAND_GAP) {
    LimitAMFrequency();
    BWset=BWsetOfBand();
    RetuneAM();
    if (band!=BAND_AIR) {
      radio.setAMAttenuation(amgain);
      radio.setAMCoChannel(amcodect,amcodectcount);
    }
  } else {
    radio.power(0);
    delay(50);
    unsigned f=band==BAND_FM ? frequency : frequency_OIRT;
    radio.SetFreq(f,radio.getKHz(f));
    if (!XDRGTKUSB && !XDRGTKTCP) radio.setDeemphasis(fmdeemphasis);
    BWset=BWsetFM;
  }
  doBW();
  radio.clearRDS(fullsearchrds);
  ShowFreq(0);
}

void doStereoToggle() {
  StereoToggle=!StereoToggle;
  radio.setMono(!StereoToggle);
  if (!XDRGTKUSB && !XDRGTKTCP) {
    EEPROM.writeByte(EE_BYTE_STEREO,StereoToggle);
    EEPROM.commit();
  }
}
void Round30K(unsigned int freq) {
  if (freq % FREQ_OIRT_STEP_30K == 1) {
    frequency_OIRT = (freq + 1);
  } else if (freq % FREQ_OIRT_STEP_30K == 0) {
    frequency_OIRT = (freq - 1);
  }
}

void Round50K(unsigned int freq) {
  if (freq % 10 < 3) {
    frequency = (freq - freq % 10);
  } else if (freq % 10 > 2 && freq % 10 < 8) {
    frequency = (freq - (freq % 10 - 5));
  } else if (freq % 10 > 7) {
    frequency = (freq - (freq % 10) + 10);
  }
}

void Round100K(unsigned int freq) {
  if (freq % 10 < 5) {
    frequency = (freq - freq % 10);
  } else {
    frequency = (freq - (freq % 10) + 10);
  }
}

void Round200K(unsigned int freq) {
  frequency = (freq / 10) * 10;

  if (freq % 10 >= 5) frequency += 10;
  if ((frequency / 100) % 2 == 0) frequency += 10;
  if (frequency > HighEdgeSet * 10) frequency = HighEdgeSet * 10 - 10;
  if (frequency % 20 == 0 && (frequency / 10) % 2 == 0) frequency -= 10;
}

void Round5K(unsigned int freqAM) {
  if (freqAM % 10 < 3) {
    frequency_AM = (freqAM - freqAM % 10);
  } else if (freqAM % 10 > 2 && freqAM % 10 < 8) {
    frequency_AM = (freqAM - (freqAM % 10 - 5));
  } else if (freqAM % 10 > 7) {
    frequency_AM = (freqAM - (freqAM % 10) + 10);
  }
}

void RoundStep() {
  if (FineActive() || KHzActive() || AirHundredHz()) return;                                    // The step is 100 Hz, 12.5 kHz or 1 kHz then
  if (band == BAND_FM) {
    unsigned int freq = frequency;
    switch (fmdefaultstepsize) {
      case 0: Round50K(freq); break;
      case 1: Round100K(freq); break;
      case 2: Round200K(freq); break;
    }
    radio.SetFreq(frequency);
  } else if (band == BAND_OIRT) {
    Round30K(frequency_OIRT);
    radio.SetFreq(frequency_OIRT);
  } else {
    if (band == BAND_LW) {
      unsigned int freq = frequency_AM / (lwmwstepsize == false ? FREQ_MW_STEP_9K : FREQ_MW_STEP_10K);
      frequency_AM = freq * (lwmwstepsize == false ? FREQ_MW_STEP_9K : FREQ_MW_STEP_10K);
      if (frequency_AM < LWLowEdgeSet) frequency_AM = LWLowEdgeSet;
      frequency_LW = frequency_AM;
      radio.SetFreqAM(frequency_AM);
    } else if (band == BAND_MW) {
      unsigned int freq = frequency_AM / (lwmwstepsize == false ? FREQ_MW_STEP_9K : FREQ_MW_STEP_10K);
      frequency_AM = freq * (lwmwstepsize == false ? FREQ_MW_STEP_9K : FREQ_MW_STEP_10K);
      frequency_MW = frequency_AM;
      radio.SetFreqAM(frequency_AM);
    } else if (band == BAND_SW) {
      Round5K(frequency_AM);
      frequency_SW = frequency_AM;
      radio.SetFreqAM(frequency_AM);
    }
#ifdef HAS_AIR_BAND
    else if (band == BAND_AIR) {
      frequency_AIR = AirChannel(frequency_AIR);
      frequency_AM = frequency_AIR;
      radio.SetFreqAIR(frequency_AIR);
    }
#endif
  }

  uint32_t releasedAt=millis();
  while (Physical::cfg.knob && ReadButton(ROTARY_BUTTON)==LOW && millis()-releasedAt<500) delay(10);
}

bool IsStationEmpty() {
  if (presets[memorypos].band == BAND_FM && presets[memorypos].frequency == EE_PRESETS_FREQUENCY) {
    return true;
  }
#ifndef HAS_AIR_BAND
  if (presets[memorypos].band == BAND_AIR) return true;                                           // This build can not tune there
#endif
  return false;
}

bool IsFrequencyUsed(unsigned int freq) {
  for (byte x = scanstart; x <= scanstop; x++) {
    if ((presets[x].band == BAND_FM || presets[x].band == BAND_OIRT) && presets[x].frequency == freq) return true;
  }
  return false;
}

void ShowFreq(int) {
  RDSstatus=radio.rds.hasRDS;
  if (dynamicspi && spispeed==SPI_SPEED_AUTO) setAutoSpeedSPI();
  if (wifi && remoteip != IPAddress(0, 0, 0, 0) && Udp.beginPacket(remoteip, 9030)) {
    if (band == BAND_FM) {
      Udp.print("from=TEF_tuner_" + String(stationlistid, DEC) + ";freq=" + String(frequency * 10 + radio.getKHz(frequency)) + "000");
    } else if (band == BAND_OIRT) {
      Udp.print("from=TEF_tuner_" + String(stationlistid, DEC) + ";freq=" + String(frequency_OIRT * 10 + radio.getKHz(frequency_OIRT)) + "000");
    } else {
      Udp.print("from=TEF_tuner_" + String(stationlistid, DEC) + ";freq=" + String(frequency_AM) + "000");
    }
    Udp.endPacket();
  }
  tuningtimer = millis();

}

void doSquelch() {
  const bool remote=XDRGTKUSB || XDRGTKTCP;
  if (remote) Console::muted=false;
  bool block=remote ? XDRMute : Console::muted;
  if (remote ? autosquelch : localAutoSQ) {
    block |= FMTuned() ? USN>=fmscansens*30 || WAM>=230 || abs(OStatus)>=100 : !AMSignalPresent();
  } else if (remote && Squelch==-1) block |= !Stereostatus;
  else if (remote && Squelch>0) block |= SStatus<=Squelch;
  else if(!remote) {
    int threshold=Physical::threshold();
    block |= !Physical::gate.pass(threshold,SStatus,Stereostatus,FMTuned(),millis(),SSBActive()?1000:300);
  }
  block |= scandxmode && scanmute && !(scanholdonsignal && scanholdflag);
  SQ=block;
  if (seek || block) { if (!radio.mute) radio.setMute(); }
  else if (radio.mute) radio.setUnMute();
}
int ModeSquelchLevel() {
  if (band < BAND_GAP || !(SSBActive() || NFMActive()) || RTTYActive() || PSKActive()) return -1000;
  return XDRGTKUSB || XDRGTKTCP ? -1000 : Physical::threshold();
}
byte &Demod() {
  if (band == BAND_AIR) return radio.demodAIR;
  if (band == BAND_SW) return radio.demod;

  return radio.demodLM;
}

// VHF with the FM part of the tuner
bool WFMActive() {
  return band == BAND_AIR && radio.demodAIR == DEMOD_WFM;
}

// The tuner is in FM: the FM bands, and WFM on VHF
bool FMTuned() {
  return band < BAND_GAP || WFMActive();
}

static byte SelectorList(byte *list) {
  static const byte modes[] = {DEMOD_AM, DEMOD_SAM, DEMOD_USB, DEMOD_LSB, DEMOD_CW, DEMOD_RTTY, DEMOD_PSK, DEMOD_FT, DEMOD_NFM, DEMOD_WFM};
  byte count=0;
  for(byte mode:modes) if(supportsMode(band,mode,radio.hasSAM(),radio.hasToneFilter())) list[count++]=mode;
  return count;
}

// The mode of a button after the filters, 255 for none
byte SelectorMode(byte index) {
  byte list[10];
  return index < SelectorList(list) ? list[index] : 255;
}

#ifdef HAS_AIR_BAND
// VHF: the air band, 108.100 - 137 MHz, is AM with channels of 8.33 kHz, the rest NFM with 12.5 kHz. Tuning from one
// part to the other changes the mode, within a part every mode can be chosen. Returns the frequency on the new raster.
static bool AirBandPart(unsigned long freq) {
  return freq >= 108100 && freq <= 137000;
}

unsigned long AirModeFollow(unsigned long before, unsigned long freq, bool up) {                // Both in 10 Hz
  if (radio.demodAIR!=DEMOD_AM && radio.demodAIR!=DEMOD_NFM) return freq;
  if (band != BAND_AIR || AirBandPart(before / 100) == AirBandPart(freq / 100)) return freq;
  if (AirBandPart(freq / 100)) {
    radio.demodAIR = DEMOD_AM;
    airstepsize = true;
    EEPROM.write(EE_BYTE_AIRSTEPSIZE, airstepsize);
    freq = AirChannel(freq / 100) * 100L;
  } else {
    radio.demodAIR = DEMOD_NFM;
    freq = up ? (freq + 1249) / 1250 * 1250 : freq / 1250 * 1250;
  }
  BWset = BWsetOfBand();
  return freq;
}

// After AirModeFollow(): the filter and the name of the mode

void AirModeShow() { doBW(); }
#endif
static const uint16_t BWAddress[BW_PLACES][BW_KINDS] = {
  {EE_BYTE_BWSET_LW, 0, 0, 0},
  {EE_BYTE_BWSET_MW, 0, 0, 0},
  {EE_BYTE_BWSET_AM, EE_BYTE_BWSET_SSB, EE_BYTE_BWSET_CW, EE_BYTE_BWSET_NFM},
  {EE_BYTE_BWSET_AIR, EE_BYTE_BWSET_AIR_SSB, EE_BYTE_BWSET_AIR_CW, EE_BYTE_BWSET_AIR_NFM}
};
static const byte BWDefault[BW_KINDS] = {2, 3, 1, 4};                                           // AM 4 kHz, SSB 2.7, CW 1.5, NFM 8 kHz

static byte BWPlace() {
  return band == BAND_LW ? 0 : band == BAND_MW ? 1 : band == BAND_AIR ? 3 : 2;
}

static byte BWKind() {
  return NFMActive() ? 3 : TextActive() ? 2 : SSBActive() ? 1 : 0;                              // RTTY has the filter of CW
}

void BWLoad() {
  for (byte k = 0; k < BW_KINDS; k++) {
    for (byte p : {2, 3, 0, 1}) {                                                                // SW first, the others can follow it
      byte value = BWAddress[p][k] ? EEPROM.readByte(BWAddress[p][k]) : 0;
      if (value < 1 || value > (k == 0 ? AM_FILTERS : k == 3 ? IFSelect::nfmCount : 5)) value = p == 3 && k == 0 ? 4 : p != 2 && BWsets[2][k] ? BWsets[2][k] : BWDefault[k];
      BWsets[p][k] = value;
    }
  }
}

// The stored bandwidth for what is on
byte &BWsetOfBand() {
  static byte ftWidth=5;
  if (FTActive()) return ftWidth;
  return BWsets[BWPlace()][BWKind()];
}

static void SaveBWsetOfBand() {
  if (FTActive()) return;
  if (BWAddress[BWPlace()][BWKind()]) EEPROM.write(BWAddress[BWPlace()][BWKind()], BWsetOfBand());
}

// CW is a kind of SSB, with its own filter in the sound
bool CWActive() {
  return band > BAND_GAP && Demod() == DEMOD_CW;
}

bool RTTYActive() {
  return band > BAND_GAP && Demod() == DEMOD_RTTY;
}

bool FTActive() { return band > BAND_GAP && isFTMode(Demod()); }
ft::Mode activeFTMode() { return FTActive()?ft::Mode(Demod()-DEMOD_FT):ft::FT8; }

bool PSKActive() {
  return band > BAND_GAP && Demod() == DEMOD_PSK;
}

// CW, RTTY and PSK31 write their text where PS, PI and radiotext are
bool TextActive() {
  return CWActive() || RTTYActive() || PSKActive() || FTActive();
}

// The decoders need the filter of the patch of V205; without it the boxes of PS, PI and radiotext stay
bool TextShown() {
  return TextActive() && radio.hasToneFilter();
}

bool SSBActive() {
  return band > BAND_GAP && (Demod() == DEMOD_USB || Demod() == DEMOD_LSB || Demod() == DEMOD_CW || Demod() == DEMOD_RTTY || Demod() == DEMOD_PSK || FTActive());
}

bool NFMActive() {
  return band > BAND_GAP && Demod() == DEMOD_NFM;
}

// The frequency is shown and tuned in 100 Hz
bool FineActive() {
  return SSBActive() || (band == BAND_AIR && NFMActive());
}

// The step is 1 kHz on FM
bool KHzActive() {
  return finestep && stepsize == 0 && tunemode == TUNE_MAN && band < BAND_GAP && !scandxmode;
}

bool KHzShown() {
  return KHzActive() || (band < BAND_GAP && radio.getKHz(band == BAND_FM ? frequency : frequency_OIRT));
}

String FMFrequencyText(unsigned int freq) {                                                     // In 10 kHz, and with the kHz when those are in use
  char text[12];
  snprintf(text, sizeof(text), "%u.%02u", freq / 100, freq % 100);
  return String(text) + (KHzShown() ? String(radio.getKHz(band == BAND_FM ? frequency : frequency_OIRT)) : "");
}

bool TenHzActive() {
  return finestep && stepsize == 0 && tunemode == TUNE_MAN && SSBActive() && !scandxmode;
}

// VHF: AM and NFM can be tuned in 100 Hz; the AM of LW, MW and SW can not, the tuner has steps of 1 kHz there
bool AirFineMode() {
  return band == BAND_AIR && (Demod() == DEMOD_AM || Demod() == DEMOD_NFM);
}

bool AirHundredHz() {
  return finestep && stepsize == 0 && tunemode == TUNE_MAN && AirFineMode() && !scandxmode;
}

void doBW() {
  appliedPanoramaHz=Console::panoramaHz();
  autoWidthKHz=0;
  if (band < BAND_GAP) {
    if (BWset > FM_FILTERS) BWset = 0;
    if (BWset) radio.setFMBandw(FMWidths[BWset]); else radio.setFMABandw();
    BWsetFM = BWset;

    if ((XDRGTKUSB || XDRGTKTCP) && !XDRScan) {
      DataPrint("W" + String(FMWidths[BWset] * 1000UL) + "\n");
    }
  } else {
    if (WFMActive()) {                                                                         // The filter of FM follows the signal
      radio.setFMABandw();

      return;
    }
    if (NFMActive() && (BWset < 1 || BWset > (radio.hasSAM()?IFSelect::nfmCount:4))) BWset = 4;
    if (FTActive()) BWset=5;
    if ((PSKActive() || RTTYActive()) && BWset==5) BWset=1;
    if (SSBActive() && (BWset < 1 || BWset > 5)) BWset = TextActive() ? 1 : 3;
    if ((Demod()==DEMOD_AM || Demod()==DEMOD_SAM) && (BWset<1 || BWset>AM_FILTERS)) BWset=1;
    if (band > BAND_GAP && Demod() == DEMOD_SAM) {
      radio.setSSBBandw(4,appliedPanoramaHz,BWset);
      int offset=IFSelect::samOffset(radio.amFilterWidth(BWset));
      if (offset != radio.samOffset) {
        radio.samOffset = offset;
        if (radio.samSide) RetuneAM();
      }
    }
    if (SSBActive()) {
      bool narrow = TextActive() && !FTActive() && radio.hasToneFilter();                                         // CW and RTTY: 200 Hz, 1.5, 2.1 and 2.7 kHz
      radio.setCWNarrow(narrow && BWset == 1);
      radio.setSSBBandw(narrow && BWset==5 ? 6 : narrow ? max(BWset - 1, 1) : BWset,appliedPanoramaHz);
    } else if (Demod()!=DEMOD_SAM || band<=BAND_GAP) {
      radio.setAMFilter(IFSelect::filter(NFMActive(),BWset));
    }
    if (!((PSKActive() || RTTYActive()) && BWsetOfBand()==5 && BWset==1))
      BWsetOfBand() = BWset;
  }
}
void RetuneAM() {
#ifdef HAS_AIR_BAND
  if (band == BAND_AIR) {
    radio.SetFreqAIR(frequency_AIR);
    return;
  }
#endif
  radio.SetFreqAM(frequency_AM);
}
const char *BWLabelAM(byte filter) {
  static char text[8];
  if (SSBActive()) {
    if (filter==5) return TextActive() && !FTActive() ? "0.5 DSP" : "3.0";
    filter = constrain(filter, 1, 4) - 1;
    return TextActive() && radio.hasToneFilter() ? BWButtonLabelsCW[filter] : BWButtonLabelsSSB[filter];
  }
  uint16_t width = radio.amFilterWidth(IFSelect::filter(NFMActive(),filter));
  if (width % 10) snprintf(text, sizeof(text), "%d.%d", width / 10, width % 10); else snprintf(text, sizeof(text), "%d", width / 10);
  return text;
}
#ifdef DEEPELEC_DP_66X
static bool dpReadBattery() {
  // The saved Wi-Fi preference is not the ADC2 ownership state. All
  // callers have stopped the modem. Attach the pin before setting attenuation
  // and discard the first conversion after the change.
  analogRead(BATTERY_PIN);
  analogSetPinAttenuation(BATTERY_PIN, ADC_11db);
  delay(2);
  analogReadMilliVolts(BATTERY_PIN);
  int values[9];
  int n=0;
  for(int &v:values) {
    int pinMv=analogReadMilliVolts(BATTERY_PIN);
    v=pinMv*2;
    ++n;
  }
  battery.sample(values,n,millis());
  return battery.mv!=0;
}
#endif

bool BatteryPresent() {
  return dpReadBattery();
}
void DataPrint(String string) {
  if (XDRGTKUSB) Serial.print(string);
  if (XDRGTKTCP) TcpPrint(string);
}

String AirFrequencyText(unsigned int freq) {
  char text[12];
  snprintf(text, sizeof(text), "%u.%03u", freq / 1000, freq % 1000);
  return String(text);
}

#ifdef HAS_AIR_BAND
// 8.33 kHz channels are only used in Europe: the other regions (USA, Canada) keep the 25 kHz channels
bool Air833() {
  return airstepsize && radio.rds.region == 0;
}

// 100 Hz steps start where the tuner is: an 8.33 kHz carrier is 8.3 or 16.7 kHz above a multiple of 25 kHz, which the
// fine part holds, so nothing is rounded to a whole kHz by pressing the button
void AirEnterFine() {
  if (band != BAND_AIR || Demod() != DEMOD_AM) return;                                          // Whatever the region: the tuner is where it is
  unsigned int part = frequency_AIR % FREQ_AIR_CHANNEL;
  if (part != 8 && part != 17) return;
  if (part == 17) frequency_AIR--;
  frequency_AM = frequency_AIR;
  radio.SetFreqAIR(frequency_AIR, part == 8 ? 30 : 70);
}

// And back to whole kHz: 16.7 kHz is the channel at 17 again
void AirLeaveFine() {
  if (frequency_AIR % FREQ_AIR_CHANNEL == 16 && radio.fine == 70) frequency_AIR++;
  frequency_AM = frequency_AIR;
  radio.SetFreqAIR(frequency_AIR);
}

// The channel at or just below a frequency. With 8.33 kHz spacing there are three in every 25 kHz, kept in
// whole kHz as 0, 8 and 17; the tuner gets 8.3 and 16.7 kHz, see SetFreqAIR(). What is typed or stepped to can be the
// channel name (5, 10, 15 above a multiple of 25 kHz) or that carrier: both end up on the same channel.
unsigned int AirChannel(unsigned int freq) {
  unsigned int part = freq % FREQ_AIR_CHANNEL;
  return freq - part + (!Air833() || part < 8 ? 0 : part < 13 ? 8 : 17);
}

// The manual steps are 1, 10, 100 and 1000 kHz, as on the other bands
void TuneAir(bool up) {
  static const unsigned int steps[] = {0, 1, 10, 100, 1000};
  unsigned int freq = frequency_AIR;
  for (byte i = 0; i < (rotarycounter > 2 ? 2 : 1); i++) {
    if (stepsize > 0 && stepsize < 5) {
      freq = up ? freq + steps[stepsize] : freq - steps[stepsize];
    } else if (up) {
      unsigned int last = AirChannel(freq);
      while (AirChannel(freq) == last) freq += FREQ_AIR_STEP;
      freq = AirChannel(freq);
    } else {
      freq = AirChannel(freq - FREQ_AIR_STEP);
    }
  }
  if (freq > AIRHighEdgeSet || freq < AIRLowEdgeSet) {
    freq = up ? AIRLowEdgeSet : AIRHighEdgeSet;
    if (audiofeedback) EdgeBeeper();
  }
  byte mode = radio.demodAIR;
  unsigned long fine = AirModeFollow(frequency_AIR * 100L, freq * 100L, up);
  freq = fine / 100;
  frequency_AIR = freq;
  frequency_AM = freq;
  if (FineActive()) radio.SetFreqFine(freq, fine % 100); else radio.SetFreqAIR(freq);
  if (mode != radio.demodAIR) AirModeShow();
}
#endif

// Is there a station, for seek and the automatic squelch. The noise detector of the tuner says
// little about speech on VHF and an aircraft may be some kHz off, so the air band uses the level.
// In SSB the tuner is always set beside the station, and the sidebands of NFM look like noise.
bool AMSignalPresent() {
  if (band == BAND_AIR || SSBActive() || NFMActive()) return SStatus > 160 - amscansens * 5;                   // 15.5 dBuV down to 1
  return USN < amscansens * 30 && OStatus < 20 && OStatus > -20;
}

// With the automatic step SSB is tuned in 100 Hz (or 10 Hz), five times that when the knob is turned
// fast, and NFM on the air band in 12.5 kHz
bool TuneFine(bool up) {
  bool hundred = AirHundredHz() && !seek;                                                       // VHF AM and NFM in 100 Hz
  if (!(FineActive() || hundred) || stepsize != 0) return false;
  if (SSBActive() && (tunemode != TUNE_MAN || seek)) return false;
  long low, high;
  switch (band) {
    case BAND_LW: low = LWLowEdgeSet; high = LWHighEdgeSet; break;
    case BAND_MW: low = MWLowEdgeSet; high = MWHighEdgeSet; break;
#ifdef HAS_AIR_BAND
    case BAND_AIR: low = AIRLowEdgeSet; high = AIRHighEdgeSet; break;
#endif
    default: low = SWLowEdgeSet; high = SWHighEdgeSet; break;
  }
  long freq = frequency_AM * 100L + radio.fine;
  if (NFMActive() && !hundred) {
    freq = up ? (freq / 1250 + 1) * 1250 : (freq - 1) / 1250 * 1250;
  } else {
    byte step = (TenHzActive() ? 1 : 10) * (rotarycounter > 2 ? 5 : 1);
    if (up) freq += step; else freq -= step;
  }
  if (freq > high * 100 || freq < low * 100) {
    freq = 100 * (up ? low : high);
    if (audiofeedback) EdgeBeeper();
  }
#ifdef HAS_AIR_BAND
  byte mode = radio.demodAIR;
  freq = AirModeFollow(frequency_AM * 100L + radio.fine, freq, up);
#endif
  frequency_AM = freq / 100;
  switch (band) {
    case BAND_LW: frequency_LW = frequency_AM; break;
    case BAND_MW: frequency_MW = frequency_AM; break;
#ifdef HAS_AIR_BAND
    case BAND_AIR: frequency_AIR = frequency_AM; break;
#endif
    default: frequency_SW = frequency_AM; break;
  }
#ifdef HAS_AIR_BAND
  if (band == BAND_AIR && !FineActive()) radio.SetFreqAIR(frequency_AM, freq % 100); else
#endif
    radio.SetFreqFine(frequency_AM, freq % 100);
#ifdef HAS_AIR_BAND
  if (mode != radio.demodAIR) AirModeShow();
#endif
  return true;
}

// Keep the OIRT preset ID and channel raster, but wrap only at 64/108 MHz.
static void moveBroadcast(int deltaKHz,bool fine) {
  unsigned f=band==BAND_FM ? frequency : frequency_OIRT;
  int current=f*10+(fine ? radio.getKHz(f) : 0);
  int next=(fine || stepsize) ? Stations::nextFM(current,deltaKHz) :
      Stations::normalFM(current,deltaKHz,50<<min(int(fmdefaultstepsize),2));
  if (audiofeedback && ((deltaKHz>0 && next<current) || (deltaKHz<0 && next>current))) EdgeBeeper();
  band=Stations::broadcastBand(next);
  (band==BAND_FM ? frequency : frequency_OIRT)=next/10;
  radio.SetFreq(next/10,next%10);
}

bool TuneKHz(bool up) {
  if (!KHzActive() || seek || scandxmode) return false;
  int step=rotarycounter>2 ? 5 : 1;
  moveBroadcast(up ? step : -step,true);
  radio.clearRDS(fullsearchrds);
  RDSSpyReset();
  return true;
}

void TuneUp() {
  if (TuneFine(true) || TuneKHz(true)) return;
  aftest = true;
  aftimer = millis();
  unsigned int temp = 0;
  if (stepsize == 0) {
    if (band > BAND_GAP) {
      if (band==BAND_LW || band==BAND_MW) { // LW follows the MW region setting
        temp = lwmwstepsize ? FREQ_MW_STEP_10K : FREQ_MW_STEP_9K;
        frequency_AM = (frequency_AM / temp) * temp;
      } else if (frequency_AM <= SWHighEdgeSet && frequency_AM >= SWLowEdgeSet) {
        temp = FREQ_SW_STEP_5K;
        frequency_AM = (frequency_AM / FREQ_SW_STEP_5K) * FREQ_SW_STEP_5K;
      }
    } else {
      if (band == BAND_OIRT) {
        temp = FREQ_OIRT_STEP_30K;
      } else {
        switch (fmdefaultstepsize) {
          case 0: temp = FREQ_FM_STEP_50K; break;
          case 1: temp = FREQ_FM_STEP_100K; break;
          case 2: temp = FREQ_FM_STEP_200K; break;
        }
      }
    }
  }
  if (stepsize == 1) temp = 1;
  else if (stepsize == 2) temp = 10;
  else if (stepsize == 3) temp = 100;
  else if (stepsize == 4) temp = 1000;
  if (rotarycounter > 2) temp *= 2;

  if (band<BAND_GAP) {
    moveBroadcast(int(temp)*10,false);
  } else if (band == BAND_LW) {
    frequency_AM += temp;
    if (frequency_AM > LWHighEdgeSet) {
      frequency_AM = LWLowEdgeSet;
      if (audiofeedback) EdgeBeeper();
    }
    radio.SetFreqAM(frequency_AM);
    frequency_LW = frequency_AM;
  } else if (band == BAND_MW) {
    frequency_AM += temp;
    if (frequency_AM > MWHighEdgeSet) {
      frequency_AM = MWLowEdgeSet;
      if (audiofeedback) EdgeBeeper();
    }
    radio.SetFreqAM(frequency_AM);
    frequency_MW = frequency_AM;
  } else if (band == BAND_SW) {
    if (rotarycounter > 2) temp *= 2;
    frequency_AM += temp;
    if (frequency_AM > SWHighEdgeSet) {
      frequency_AM = SWLowEdgeSet;
      if (audiofeedback) EdgeBeeper();
    }
    radio.SetFreqAM(frequency_AM);
    frequency_SW = frequency_AM;
  }
#ifdef HAS_AIR_BAND
  else if (band == BAND_AIR) TuneAir(true);
#endif
  radio.clearRDS(fullsearchrds);
  RDSSpyReset();
}

void TuneDown() {
  if (TuneFine(false) || TuneKHz(false)) return;
  aftest = true;
  aftimer = millis();
  unsigned int temp = 0;
  if (stepsize == 0) {
    if (band > BAND_GAP) {
      if (band==BAND_LW || band==BAND_MW) { // LW follows the MW region setting
        temp = lwmwstepsize ? FREQ_MW_STEP_10K : FREQ_MW_STEP_9K;
        frequency_AM = (frequency_AM / temp) * temp;
      } else {
        temp = FREQ_SW_STEP_5K;
        frequency_AM = (frequency_AM / FREQ_SW_STEP_5K) * FREQ_SW_STEP_5K;
      }
    } else {
      if (band == BAND_OIRT) {
        temp = FREQ_OIRT_STEP_30K;
      } else {
        switch (fmdefaultstepsize) {
          case 0: temp = FREQ_FM_STEP_50K; break;
          case 1: temp = FREQ_FM_STEP_100K; break;
          case 2: temp = FREQ_FM_STEP_200K; break;
        }
      }
    }
  }
  if (stepsize == 1) temp = 1;
  else if (stepsize == 2) temp = 10;
  else if (stepsize == 3) temp = 100;
  else if (stepsize == 4) temp = 1000;
  if (rotarycounter > 2) temp *= 2;

  if (band<BAND_GAP) {
    moveBroadcast(-int(temp)*10,false);
  } else if (band == BAND_LW) {
    if (frequency_AM >= LWLowEdgeSet + temp) {                                              // Compared before subtracting, the result may be below 0
      frequency_AM -= temp;
    } else {
      frequency_AM = LWHighEdgeSet;
      if (audiofeedback) EdgeBeeper();
    }
    radio.SetFreqAM(frequency_AM);
    frequency_LW = frequency_AM;
  } else if (band == BAND_MW) {
    if (frequency_AM >= MWLowEdgeSet + temp) {                                              // Compared before subtracting, the result may be below 0
      frequency_AM -= temp;
    } else {
      frequency_AM = MWHighEdgeSet;
      if (audiofeedback) EdgeBeeper();
    }
    radio.SetFreqAM(frequency_AM);
    frequency_MW = frequency_AM;
  } else if (band == BAND_SW) {
    if (rotarycounter > 2) temp *= 2;
    if (frequency_AM >= SWLowEdgeSet + temp) {                                              // Compared before subtracting, the result may be below 0
      frequency_AM -= temp;
    } else {
      frequency_AM = SWHighEdgeSet;
      if (audiofeedback) EdgeBeeper();
    }
    radio.SetFreqAM(frequency_AM);
    frequency_SW = frequency_AM;
  }
#ifdef HAS_AIR_BAND
  else if (band == BAND_AIR) TuneAir(false);
#endif
  radio.clearRDS(fullsearchrds);
  RDSSpyReset();
}

void EdgeBeeper() {
  radio.tone(50, -5, 2000);
  if (radio.mute) {
    radio.setMute();
  } else {
    radio.setUnMute();
  }
}

void Seek(bool mode) {
  radio.setMute();
  if (seekinit) {
    if (stepsize != 0) {
      stepsize = 0;
      RoundStep();

    }
    seekinit = false;
  }

  seek = true;                                                                                  // Also when a client asked for it, TuneFine looks at it
  if (!mode) TuneDown(); else TuneUp();
  delay(50);

  ShowFreq(0);
  if (XDRGTKUSB || XDRGTKTCP) {
    AnnounceFreq();
  }

  if (FMTuned()) {
    radio.getStatus(SStatus, USN, WAM, OStatus, BW, MStatus, CN);
    if ((USN < fmscansens * 30) && (WAM < 230) && (OStatus < 80 && OStatus > -80) && (XDRGTKUSB || XDRGTKTCP || (Physical::threshold()==920 ? FMTuned() && Stereostatus : SStatus>=Physical::threshold()))) {
      seek = false;
      radio.setUnMute();
      store = true;
    } else {
      seek = true;
      RDSSpyReset();
    }
  } else {
    radio.getStatusAM(SStatus, USN, WAM, OStatus, BW, MStatus, CN);
    int level = ModeSquelchLevel();                                    // SSB, CW and NFM with squelch: stop where it opens
    if (level > -1000 && SStatus >= level) {                                                    // Noise peaks pass now and then: the average of more counts
      long sum = 0;
      for (byte i = 0; i < 5; i++) {
        delay(15);
        radio.getStatusAM(SStatus, USN, WAM, OStatus, BW, MStatus, CN);
        sum += SStatus;
      }
      SStatus = sum / 5;
    }
    if (level > -1000 ? SStatus >= level : AMSignalPresent() && (XDRGTKUSB || XDRGTKTCP || (Physical::threshold()==920 ? FMTuned() && Stereostatus : SStatus>=Physical::threshold()))) {
      seek = false;
      radio.setUnMute();
      store = true;
    } else {
      seek = true;
    }
  }
}

void SetTunerPatch() {
  if (TEF != 102 && TEF != 205) {
    radio.init(102);
    uint16_t device;
    uint16_t hw;
    uint16_t sw;
    radio.getIdentification(device, hw, sw);
    TEF = highByte(hw) * 100 + highByte(sw);
    tft.fillScreen(TFT_BLACK);
    analogWrite(CONTRASTPIN, map(ContrastSet, 0, 100, 15, 255));

    if (TEF != 102 && TEF != 205) {
      tftPrint(ACENTER, UI::tr("Tuner error","Błąd tunera"), 150, 78, TFT_RED, TFT_BLACK, 16);
      for (;;);
    }
    EEPROM.writeByte(EE_BYTE_TEF, TEF);
    EEPROM.commit();
    Tuner_Reset();
    ESP.restart();
  }
}

static void RotaryClick(int direction) {
  rotaryclicks = direction + (rotary ? rotaryclicks : 0);                                      // Starts again when the last one was handled
  rotary = direction;
}

void read_encoder() {
  if ((!digitalRead(ROTARY_PIN_A) || !digitalRead(ROTARY_PIN_B)) && millis() - rotarytimer >= 15) rotarycounter = 0;   // More than 2 = fast, double steps

  static uint8_t old_AB = 3;
  static int8_t encval = 0;
  static const int8_t enc_states[] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

  old_AB <<= 2;

  if (digitalRead(ROTARY_PIN_A)) old_AB |= 0x02;
  if (digitalRead(ROTARY_PIN_B)) old_AB |= 0x01;
  encval += enc_states[( old_AB & 0x0f )];
  if (!(255 - old_AB)) encval = 0; // Unstick -2 or 2

  if (optenc) {
    if (encval >= 2) {
      RotaryClick(rotarymode ? -1 : 1);
      encval = 0;
    } else if (encval <= -2) {
      RotaryClick(rotarymode ? 1 : -1);
      encval = 0;
    }
  } else {
    if (encval > 3) {
      RotaryClick(rotarymode ? -1 : 1);
      rotarycounter = rotarycounter + 1;                                                        // ++ on a volatile is deprecated in C++20
      rotarytimer = millis();
      encval = 0;
    } else if (encval < -3) {
      RotaryClick(rotarymode ? 1 : -1);
      rotarycounter = rotarycounter + 1;                                                        // ++ on a volatile is deprecated in C++20
      rotarytimer = millis();
      encval = 0;
    }
  }

  if ((old_AB & 0x03) == 0x03) encval = 0; // Discard stale partial count at rest
}

void DefaultSettings() {
  EEPROM.writeByte(EE_BYTE_ARS_DISPLAY, 0);
  EEPROM.writeByte(EE_BYTE_CHECKBYTE, EE_CHECKBYTE_VALUE);
  EEPROM.writeUInt(EE_UINT16_FREQUENCY_FM, 10000);
  EEPROM.writeUInt(EE_UINT16_FREQUENCY_OIRT, FREQ_FM_OIRT_START);
  EEPROM.writeByte(EE_BYTE_VOLSET, 0);
  EEPROM.writeUInt(EE_UINT16_CONVERTERSET, 0);
  EEPROM.writeUInt(EE_UINT16_FMLOWEDGESET, Stations::lowKHz/100);
  EEPROM.writeUInt(EE_UINT16_FMHIGHEDGESET, 1080);
  EEPROM.writeByte(EE_BYTE_CONTRASTSET, 50);
  EEPROM.writeByte(EE_BYTE_STEREOLEVEL, 0);
  EEPROM.writeByte(EE_BYTE_HIGHCUTLEVEL, 70);
  EEPROM.writeByte(EE_BYTE_HIGHCUTOFFSET, 0);
  EEPROM.writeByte(EE_BYTE_LEVELOFFSET, 0);
  EEPROM.writeByte(EE_BYTE_RTBUFFER, 1);
  EEPROM.writeByte(EE_BYTE_EDGEBEEP, 0);
  EEPROM.writeByte(EE_BYTE_SOFTMUTEAM, 1);
  EEPROM.writeByte(EE_BYTE_SOFTMUTEFM, 0);
  EEPROM.writeUInt(EE_UINT16_FREQUENCY_AM, 828);
  EEPROM.writeByte(EE_BYTE_SHOWRDSERRORS, 1);
  EEPROM.writeByte(EE_BYTE_TEF, 0);
  EEPROM.writeByte(EE_BYTE_STEPSIZE, 0);
  EEPROM.writeByte(EE_BYTE_OPTENC, 0);
  EEPROM.writeByte(EE_BYTE_IMSSET, 1);
  EEPROM.writeByte(EE_BYTE_EQSET, 1);
  EEPROM.writeByte(EE_BYTE_BAND, BAND_FM);
  EEPROM.writeByte(EE_BYTE_LOWLEVELSET, -15);
  EEPROM.writeByte(EE_BYTE_MEMORYPOS, 0);
  EEPROM.writeByte(EE_BYTE_REGION, 0);
  EEPROM.writeByte(EE_BYTE_RDS_UNDERSCORE, 0);
  EEPROM.writeByte(EE_BYTE_USBMODE, 0);
  EEPROM.writeByte(EE_BYTE_WIFI, 0);
  EEPROM.writeByte(EE_BYTE_SUBNETCLIENT, 1);
  EEPROM.writeByte(EE_BYTE_WIFI_STATICIP, 0);
  EEPROM.writeUInt(EE_UINT16_WIFI_IP, 0);
  EEPROM.writeUInt(EE_UINT16_WIFI_GATEWAY, 0);
  EEPROM.writeUInt(EE_UINT16_WIFI_SUBNET, 0);
  EEPROM.writeByte(EE_BYTE_RDS_FILTER, 1);
  EEPROM.writeByte(EE_BYTE_RDS_PIERRORS, 0);
  EEPROM.writeUInt(EE_UINT16_FREQUENCY_LW, 180);
  EEPROM.writeUInt(EE_UINT16_FREQUENCY_MW, 540);
  EEPROM.writeUInt(EE_UINT16_FREQUENCY_SW, 1800);
  EEPROM.writeString(EE_STRING_XDRGTK_KEY, "password");
  EEPROM.writeString(EE_STRING_RABBITEARSUSER, "");
  EEPROM.writeString(EE_STRING_RABBITEARSPASSWORD, "");
  EEPROM.writeByte(EE_BYTE_USESQUELCH, 1);
  EEPROM.writeByte(EE_BYTE_AM_NB, 0);
  EEPROM.writeByte(EE_BYTE_FM_NB, 0);
  EEPROM.writeByte(EE_BYTE_AUDIOMODE, 0);
  EEPROM.writeByte(EE_BYTE_POWEROPTIONS, 1);

  EEPROM.writeByte(EE_BYTE_FMDEFAULTSTEPSIZE, 1);
  EEPROM.writeInt(EE_INT16_AMLEVELOFFSET, 0);
  EEPROM.writeByte(EE_BYTE_UNIT, 0);
  EEPROM.writeByte(EE_BYTE_AF, 0);
  EEPROM.writeByte(EE_BYTE_STEREO, 1);
  EEPROM.writeByte(EE_BYTE_BATTERY_OPTIONS, BATTERY_VALUE);
  EEPROM.writeByte(EE_BYTE_AM_CO_DECT, 100);
  EEPROM.writeByte(EE_BYTE_AM_CO_DECT_COUNT, 3);
  EEPROM.writeByte(EE_BYTE_AM_RF_GAIN, 0);
  EEPROM.writeByte(EE_BYTE_SORTAF, 1);
  EEPROM.writeByte(EE_BYTE_STATIONLISTID, 1);
  EEPROM.writeByte(EE_BYTE_FM_DEEMPHASIS, DEEMPHASIS_50);
  EEPROM.writeByte(EE_BYTE_BWSET_FM, 0);
  EEPROM.writeByte(EE_BYTE_BWSET_AM, 2);
  EEPROM.writeByte(EE_BYTE_BWSET_NFM, 4);
  EEPROM.writeByte(EE_BYTE_BWSET_SSB, 3);
  EEPROM.writeByte(EE_BYTE_BWSET_CW, 1);
  for (uint16_t address = EE_BYTE_BWSET_LW; address <= EE_BYTE_BWSET_AIR_NFM; address++) EEPROM.writeByte(address, 0);   // Follow SW
  EEPROM.writeByte(EE_BYTE_CWPITCH, 70);
  EEPROM.writeByte(EE_BYTE_CWREVERSE, 0);
  EEPROM.writeByte(EE_BYTE_RTTYREVERSE, 0);
  EEPROM.writeByte(EE_BYTE_AGC_FAST, 0);
  EEPROM.writeByte(EE_BYTE_SAM_SIDE, 0);
  EEPROM.writeByte(EE_BYTE_NR, 0);
  EEPROM.writeByte(EE_BYTE_RTTY_MODE, 0);
  EEPROM.writeByte(EE_BYTE_AMDEMOD, DEMOD_AM);
  EEPROM.writeByte(EE_BYTE_LMDEMOD, DEMOD_AM);
  EEPROM.writeByte(EE_BYTE_MWDEMOD, DEMOD_AM);
  EEPROM.writeByte(EE_BYTE_FASTPS, 1);
  EEPROM.writeByte(EE_BYTE_TOT, 0);
  EEPROM.writeByte(EE_BYTE_MWREGION, 0);
  EEPROM.writeByte(EE_BYTE_AMSCANSENS, 4);
  EEPROM.writeByte(EE_BYTE_FMSCANSENS, 4);
  EEPROM.writeByte(EE_BYTE_SKIN, 0);
  EEPROM.writeByte(EE_BYTE_FMAGC, 92);
  EEPROM.writeByte(EE_BYTE_AMAGC, 100);
  EEPROM.writeByte(EE_BYTE_FMSI, 1);
  EEPROM.writeByte(EE_BYTE_SCANSTART, 0);
  EEPROM.writeByte(EE_BYTE_SCANSTOP, 9);
  EEPROM.writeByte(EE_BYTE_SCANHOLD, 5);
  EEPROM.writeByte(EE_BYTE_SCANMEM, 1);
  EEPROM.writeByte(EE_BYTE_SCANCANCEL, 0);
  EEPROM.writeByte(EE_BYTE_SCANMUTE, 0);
  EEPROM.writeByte(EE_BYTE_AUTOSQUELCH, 0);
  EEPROM.writeUInt(EE_UINT16_MEMSTARTFREQ, 875);
  EEPROM.writeUInt(EE_UINT16_MEMSTOPFREQ, 1080);
  EEPROM.writeByte(EE_BYTE_WAITONLYONSIGNAL, 1);
  EEPROM.writeUInt(EE_UINT16_CALTOUCH1, 300);
  EEPROM.writeUInt(EE_UINT16_CALTOUCH2, 3450);
  EEPROM.writeUInt(EE_UINT16_CALTOUCH3, 300);
  EEPROM.writeUInt(EE_UINT16_CALTOUCH4, 3450);
  EEPROM.writeUInt(EE_UINT16_CALTOUCH5, 3);
  EEPROM.writeByte(EE_BYTE_NTPOFFSET, 1);
  EEPROM.writeByte(EE_BYTE_NTPOFFSET_MIN, 0);
  EEPROM.writeByte(EE_BYTE_AUTODST, 1);
  EEPROM.writeByte(EE_BYTE_CLOCKAMPM, 0);
  EEPROM.writeUInt(EE_UINT16_PICTLOCK, 0);

#ifdef HAS_AIR_BAND
  EEPROM.writeUInt(EE_UINT16_FREQUENCY_AIR, FREQ_AIR_DEFAULT);
  EEPROM.writeByte(EE_BYTE_AIRSTEPSIZE, 0);
  EEPROM.writeByte(EE_BYTE_BWSET_AIR, 4);
  EEPROM.writeByte(EE_BYTE_AIRDEMOD, DEMOD_AM);
#endif

#ifdef DYNAMIC_SPI_SPEED
  EEPROM.writeByte(EE_BYTE_SPISPEED, 7);
#else
  EEPROM.writeByte(EE_BYTE_SPISPEED, 0);
#endif

#ifdef DEEPELEC_DP_66X
  EEPROM.writeByte(EE_BYTE_ROTARYMODE, 1);
  EEPROM.writeByte(EE_BYTE_INVERTDISPLAY, 0);
  EEPROM.writeByte(EE_BYTE_DISPLAYFLIP, 1);
  EEPROM.writeByte(EE_BYTE_HARDWARE_MODEL, PORTABLE_TOUCH_ILI9341);
#elif defined(ATTAKY)
  EEPROM.writeByte(EE_BYTE_ROTARYMODE, 0);
  EEPROM.writeByte(EE_BYTE_INVERTDISPLAY, 0);                                                   // This panel needs the inversion on
  EEPROM.writeByte(EE_BYTE_DISPLAYFLIP, 0);
  EEPROM.writeByte(EE_BYTE_HARDWARE_MODEL, PORTABLE_TOUCH_ILI9341);
  EEPROM.writeByte(EE_BYTE_USESQUELCH, 0);                                                      // No squelch potentiometer
#else
  EEPROM.writeByte(EE_BYTE_ROTARYMODE, 0);
  EEPROM.writeByte(EE_BYTE_INVERTDISPLAY, 1);
  EEPROM.writeByte(EE_BYTE_DISPLAYFLIP, 0);
  EEPROM.writeByte(EE_BYTE_HARDWARE_MODEL, BASE_ILI9341);
#endif

  for (int i = 0; i < EE_PRESETS_CNT; i++) {
    EEPROM.writeByte(i + EE_PRESETS_BAND_START, BAND_FM);
    EEPROM.writeUInt((i * 4) + EE_PRESETS_FREQUENCY_START, EE_PRESETS_FREQUENCY);
    EEPROM.writeByte(i + EE_PRESET_BW_START, 0);
    EEPROM.writeByte(i + EE_PRESET_MS_START, 1);

    for (int y = 0; y < 9; y++) {
      EEPROM.writeByte((i * 9) + y + EE_PRESETS_RDSPS_START, '\0');
    }

    for (int y = 0; y < 5; y++) {
      EEPROM.writeByte((i * 5) + y + EE_PRESETS_RDSPI_START, '\0');
    }
  }

  EEPROM.commit();

  handleCreateNewLogbook();
}

#include "src/smooth_text.h"
void ApplySPISpeed() {
#ifdef DYNAMIC_SPI_SPEED
  if (spispeed == SPI_SPEED_DEFAULT) {
    tft.setSPISpeed(SPI_FREQUENCY / 1000000);
  } else if (spispeed == SPI_SPEED_AUTO) {
    setAutoSpeedSPI();
  } else {
    tft.setSPISpeed(spispeed * 10);
  }
#endif
}

void setAutoSpeedSPI() {
#ifdef DYNAMIC_SPI_SPEED
  switch (frequency / 10) {
    case 875 ... 877: tft.setSPISpeed(28); break;
    case 878 ... 881: tft.setSPISpeed(24); break;
    case 882 ... 892: tft.setSPISpeed(42); break;
    case 893 ... 899: tft.setSPISpeed(31); break;
    case 900 ... 904: tft.setSPISpeed(12); break;
    case 905 ... 906: tft.setSPISpeed(16); break;
    case 907 ... 910: tft.setSPISpeed(11); break;
    case 911 ... 916: tft.setSPISpeed(15); break;
    case 917 ... 921: tft.setSPISpeed(24); break;
    case 922 ... 928: tft.setSPISpeed(13); break;
    case 929: tft.setSPISpeed(11); break;
    case 930 ... 932: tft.setSPISpeed(13); break;
    case 933 ... 939: tft.setSPISpeed(18); break;
    case 940 ... 941: tft.setSPISpeed(12); break;
    case 942: tft.setSPISpeed(17); break;
    case 943 ... 949: tft.setSPISpeed(15); break;
    case 950: tft.setSPISpeed(19); break;
    case 951: tft.setSPISpeed(15); break;
    case 952 ... 960: tft.setSPISpeed(22); break;
    case 961 ... 965: tft.setSPISpeed(15); break;
    case 966 ... 973: tft.setSPISpeed(22); break;
    case 974 ... 979: tft.setSPISpeed(17); break;
    case 980 ... 982: tft.setSPISpeed(20); break;
    case 983 ... 987: tft.setSPISpeed(18); break;
    case 988 ... 993: tft.setSPISpeed(11); break;
    case 994 ... 996: tft.setSPISpeed(18); break;
    case 997 ... 1005: tft.setSPISpeed(11); break;
    case 1006: tft.setSPISpeed(13); break;
    case 1007 ... 1011: tft.setSPISpeed(11); break;
    case 1012 ... 1016: tft.setSPISpeed(18); break;
    case 1017 ... 1026: tft.setSPISpeed(13); break;
    case 1027 ... 1035: tft.setSPISpeed(23); break;
    case 1036 ... 1038: tft.setSPISpeed(15); break;
    case 1039 ... 1042: tft.setSPISpeed(12); break;
    case 1043 ... 1047: tft.setSPISpeed(23); break;
    case 1048 ... 1050: tft.setSPISpeed(28); break;
    case 1051 ... 1062: tft.setSPISpeed(15); break;
    case 1063 ... 1068: tft.setSPISpeed(18); break;
    case 1069 ... 1074: tft.setSPISpeed(14); break;
    case 1075: tft.setSPISpeed(17); break;
    case 1076 ... 1080: tft.setSPISpeed(15); break;
    default: tft.setSPISpeed(30); break;
  }
#endif
}
void Touch_IRQ_Handler() {
  touch_detect = true;
}

byte numval[16] = {
  2, 3, 127, 5, 6, 0, 9, 13, 8, 7, 4, 1, 0, 0, 0, 0
};

static bool DirectFrequencyEntryActive() { return Console::editing(); }
// P2 is noisy on some sets. Keep it out of digit scanning and accept only a
// debounced press/release while editing; a held key at boot cannot be a click.
static bool DXBackspaceClick(bool down, bool enabled) {
  static bool lastDown = true, stableDown = true, armed = false;
  static unsigned long changedAt = 0;
  const unsigned long now = millis();
  if (!enabled) armed = false;
  if (down != lastDown) {
    lastDown = down;
    changedAt = now;
  }
  if (now - changedAt < 20 || down == stableDown) return false;
  stableDown = down;
  if (down) {
    armed = enabled;
    return false;
  }
  const bool click = armed && enabled;
  armed = false;
  return click;
}

int GetNum(void) {
  // DP-666 keypad on a PCA9555: 12 keys on P0..P11. P2 (DX) is handled separately
  // for backspace; P12..P15 are not connected and never count.
  // Not every key line idles high: on some sets half of them idle low and go high
  // while pressed. A key is therefore a line that differs from its rest level. The
  // rest level is learned at the first read and corrected when a line stays away
  // from it for a long time (a key held during boot).
  const uint16_t usable = 0x0FFB;
  static bool firstRead = true;
  static uint16_t restLevel = 0;          // level of each pin with no key pressed
  static uint16_t stuckMask = 0;          // pins ignored until back at rest
  static uint16_t lastActive = 0;         // previous sample, for confirmation
  static uint16_t confirmed = 0;          // last confirmed state, for edge detection
  static unsigned long awaySince[16];     // when each pin left its rest level, 0 = at rest

  Wire.beginTransmission(0x20);
  Wire.write(0x00);
  Wire.endTransmission();
  Wire.requestFrom(0x20, 2);
  if (Wire.available() != 2) {
    while (Wire.available()) Wire.read();
    return -1;
  }
  uint16_t raw = Wire.read() & 0xFF;
  raw |= (Wire.read() & 0xFF) << 8;

  if (firstRead) {
    firstRead = false;
    restLevel = raw;
    return -1;
  }

  unsigned long now = millis();
  if (now == 0) now = 1;
  uint16_t away = raw ^ restLevel;        // pins that differ from their rest level
  for (byte b = 0; b < 16; b++) {
    uint16_t bit = 1 << b;
    if (away & bit) {
      if (awaySince[b] == 0) awaySince[b] = now;
      else if (now - awaySince[b] > 10000) {                 // this is the real rest level after all
        restLevel ^= bit;
        away &= ~bit;
        awaySince[b] = 0;
        stuckMask &= ~bit;
      } else if (now - awaySince[b] > 2000) stuckMask |= bit; // held or stuck: stop counting it
    } else {
      awaySince[b] = 0;
      stuckMask &= ~bit;                                      // back at rest: usable again
    }
  }
  away &= ~stuckMask;

  uint16_t active = away & usable;        // keys pressed right now
  const bool dxClick = DXBackspaceClick(away & 0x0004, DirectFrequencyEntryActive() && !active);

  // Accept a state only when two consecutive samples agree (glitch filter, 25 ms poll).
  if (active != lastActive) {
    lastActive = active;
    return -1;
  }

  // A key counts once, when its line becomes active. A second key pressed while the
  // first is still down counts as well, so quick typing does not lose digits.
  uint16_t newKeys = active & ~confirmed;
  confirmed = active;
  if (newKeys && !(newKeys & (newKeys - 1))) {              // exactly one new key
    byte key = 0;
    while (!(newKeys & (1 << key))) key++;
    keypadtimer = now;
    return numval[key];
  }

  if (dxClick) {
    keypadtimer = now;
    return 127;
  }
  return -1;
}

void ApplyBandMatch(byte b, int freq) {
  if (band != b) {
    finestep = false;
    band = b;
    SelectBand();
  }
  switch (b) {
    case BAND_FM:
      frequency = freq;
      radio.SetFreq(frequency);
      break;
    case BAND_OIRT:
      frequency_OIRT = freq;
      radio.SetFreq(frequency_OIRT);
      break;
    case BAND_LW:
      frequency_AM = freq;
      frequency_LW = freq;
      radio.SetFreqAM(frequency_AM);
      break;
    case BAND_MW:
      frequency_AM = freq;
      frequency_MW = freq;
      radio.SetFreqAM(frequency_AM);
      break;
    case BAND_SW:
      frequency_AM = freq;
      frequency_SW = freq;
      radio.SetFreqAM(frequency_AM);
      break;
#ifdef HAS_AIR_BAND
    case BAND_AIR: {
      byte mode = radio.demodAIR;
      unsigned long fine = AirModeFollow(frequency_AIR * 100L, freq * 100L, true);
      frequency_AM = fine / 100;
      frequency_AIR = frequency_AM;
      if (FineActive()) radio.SetFreqFine(frequency_AIR, fine % 100); else radio.SetFreqAIR(frequency_AIR);
      if (mode != radio.demodAIR) AirModeShow();
      break;
    }
#endif
  }
  radio.clearRDS(fullsearchrds);
  RDSSpyReset();
}
void SetDisplayRotation() {
  byte r = arsdisplay ? (displayflip ? 2 : 0) : (displayflip ? 1 : 3);
  tft.setRotation(r);
#ifndef ATTAKY                                                                                  // The ST7789 table of TFT_eSPI is right for the Attaky panel
  static const uint8_t madctl[4] = {TFT_MAD_MX, TFT_MAD_MV, TFT_MAD_MY, TFT_MAD_MX | TFT_MAD_MY | TFT_MAD_MV};
  tft.writecommand(TFT_MADCTL);
  tft.writedata(madctl[r] | (arsdisplay ? TFT_MAD_RGB : TFT_MAD_BGR));
#endif
}

String UTCoffsetText(long seconds) {
  long minutes = abs(seconds) / 60;
  String text = (seconds < 0 ? "-" : "+") + String(minutes / 60);
  if (minutes % 60) text += ":" + String(minutes % 60);
  return text;
}

#include "src/console_impl.h"
