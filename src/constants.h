#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"

#include "radio_types.h"
#include "config.h"
#ifdef ATTAKY
#include "attaky.h"                                                                             // Keys, touch and fuel gauge over I2C
#define VOL_MIN                     ATTAKY_VOL_MIN
#define VOL_MAX                     ATTAKY_VOL_MAX
#else
#define ReadButton(pin)             digitalRead(pin)                                            // Buttons are plain GPIO on the reference hardware
#define VOL_MIN                     -10
#define VOL_MAX                     10
#endif

#define VERSION "v3.0.0"

#define OFF                         0
#define REVERSE                     false

#define ALEFT                       -1
#define ACENTER                     0
#define ARIGHT                      1


#define BAT_LEVEL_EMPTY             2.82
#define BAT_LEVEL_WARN              3
#define BAT_LEVEL_FULL              4
#define BAT_LEVEL_STAGE             4
#define BATTERY_LOW_VALUE           3.0
#define BATTERY_FULL_VALUE          4.2

#define XTAL_0V_ADC                 0
#define XTAL_1V_ADC                 1050
#define XTAL_2V_ADC                 2250
#define XTAL_ADC_TOL                300

#define LANGUAGE_CHS                14

#define FREQ_MW_STEP_9K             9
#define FREQ_MW_STEP_10K            10
#define FREQ_SW_STEP_5K             5
#define FREQ_AIR_STEP               5     // kHz; the channel names of the air band are multiples of this
#define FREQ_AIR_CHANNEL            25
#define FREQ_OIRT_STEP_30K          3
#define FREQ_FM_STEP_50K            5
#define FREQ_FM_STEP_100K           10
#define FREQ_FM_STEP_200K           20

#define FREQ_LW_LOW_EDGE_MIN        5      // the patches widen the AM range of the tuner, specified as 144 - 27000
#define FREQ_LW_HIGH_EDGE_MAX       513
#define FREQ_MW_LOW_EDGE_MIN_9K     522
#define FREQ_MW_LOW_EDGE_MIN_10K    520
#define FREQ_MW_HIGH_EDGE_MAX_9K    1791
#define FREQ_MW_HIGH_EDGE_MAX_10K   1720
#define FREQ_SW_LOW_EDGE_MIN        1700
#define FREQ_SW_HIGH_EDGE_MAX       (FREQ_SW_END)

#define FREQ_AIR_LOW_EDGE_MIN       108000
#define FREQ_AIR_HIGH_EDGE_MAX      327100  // As far as wide FM goes; the tuner counts in 10 kHz here. Above 210.3 MHz it has gaps
#define FREQ_AIR_DEFAULT            121500

#define FREQ_FM_LOW_EDGE_MIN        4600   // in 10 kHz, see FREQ_LW_LOW_EDGE_MIN. Above 210.3 MHz the tuner has gaps
#define FREQ_FM_HIGH_EDGE_MAX       32710
#define FREQ_FM_OIRT_START          6500   // use values of 1/10 * kHz
#define FREQ_FM_OIRT_END            7400   // use values of 1/10 * kHz

#define FM_DEEMPHASIS_50            50
#define FM_DEEMPHASIS_75            75

#define FREQ_SW_END                 32766  // see FREQ_LW_LOW_EDGE_MIN

#define SW_MI_BAND_GAP              0

// EEPROM index defines
#define EE_PRESETS_CNT                99    // When set > 99 change the complete EEPROM adressing!
#define EE_CHECKBYTE_VALUE            20     // 0 ~ 255,add new entry, change for new value
#define EE_PRESETS_FREQUENCY          0     // Default value when memory channel should be skipped!
#define EE_TOTAL_CNT                  2719  // Total occupied eeprom bytes

#define EE_PRESETS_BAND_START         0     // 99 * 1 byte
#define EE_PRESET_BW_START            99    // 99 * 1 byte
#define EE_PRESET_MS_START            198   // 99 * 1 byte
#define EE_PRESETS_FREQUENCY_START    297   // 99 * 4 bytes
#define EE_PRESETS_RDSPI_START        693   // 99 * 5 bytes
#define EE_PRESETS_RDSPS_START        1188  // 99 * 9 bytes

#define EE_UINT16_FREQUENCY_FM        2079
#define EE_BYTE_VOLSET                2083
#define EE_BYTE_STEREO                2084
#define EE_BYTE_BANDFM                2085
#define EE_BYTE_BANDAM                2086
#define EE_UINT16_CONVERTERSET        2087
#define EE_UINT16_FMLOWEDGESET        2091
#define EE_UINT16_FMHIGHEDGESET       2095
#define EE_BYTE_CONTRASTSET           2099
#define EE_BYTE_STEREOLEVEL           2100
#define EE_BYTE_HIGHCUTLEVEL          2101
#define EE_BYTE_HIGHCUTOFFSET         2102
#define EE_BYTE_LEVELOFFSET           2103
#define EE_BYTE_RTBUFFER              2104
#define EE_BYTE_SORTAF                2105
#define EE_BYTE_STATIONLISTID         2106
#define EE_BYTE_EDGEBEEP              2107  // audiofeedback: 0 off, 1 on, 2 on + morse (was the band edge beep)
#define EE_BYTE_SOFTMUTEAM            2108
#define EE_BYTE_SOFTMUTEFM            2109
#define EE_UINT16_FREQUENCY_AM        2110
#define EE_BYTE_LANGUAGE              2114
#define EE_BYTE_SHOWRDSERRORS         2115
#define EE_BYTE_TEF                   2116
#define EE_BYTE_DISPLAYFLIP           2117
#define EE_BYTE_ROTARYMODE            2118
#define EE_BYTE_STEPSIZE              2119
#define EE_BYTE_TUNEMODE              2120
#define EE_BYTE_OPTENC                2121
#define EE_BYTE_CHECKBYTE             2122
#define EE_BYTE_IMSSET                2123
#define EE_BYTE_EQSET                 2124
#define EE_BYTE_BAND                  2125
#define EE_BYTE_LOWLEVELSET           2126
#define EE_BYTE_BWSET_FM              2127
#define EE_BYTE_BWSET_AM              2128
#define EE_BYTE_BANDAUTOSW            2129
#define EE_BYTE_MEMORYPOS             2130
#define EE_BYTE_REGION                2131
#define EE_BYTE_RDS_UNDERSCORE        2132
#define EE_BYTE_USBMODE               2133
#define EE_BYTE_WIFI                  2134
#define EE_BYTE_SUBNETCLIENT          2135
#define EE_BYTE_SHOWSWMIBAND          2136
#define EE_BYTE_RDS_FILTER            2137
#define EE_BYTE_RDS_PIERRORS          2138
#define EE_BYTE_USESQUELCH            2139
#define EE_BYTE_SHOWMODULATION        2140
#define EE_BYTE_AM_NB                 2141
#define EE_BYTE_FM_NB                 2142
#define EE_BYTE_AUDIOMODE             2143
#define EE_BYTE_TOUCH_ROTATING        2144
#define EE_BYTE_HARDWARE_MODEL        2145
#define EE_BYTE_POWEROPTIONS          2146
#define EE_BYTE_FMDEFAULTSTEPSIZE     2148
#define EE_BYTE_SCREENSAVERSET        2149
#define EE_BYTE_UNIT                  2150
#define EE_BYTE_AF                    2151
#define EE_BYTE_BATTERY_OPTIONS       2152
#define EE_BYTE_AM_CO_DECT            2153
#define EE_BYTE_AM_CO_DECT_COUNT      2154
#define EE_BYTE_AM_RF_GAIN            2155
#define EE_BYTE_FM_DEEMPHASIS         2156
#define EE_UINT16_FREQUENCY_LW        2157
#define EE_UINT16_FREQUENCY_MW        2161
#define EE_UINT16_FREQUENCY_SW        2165
#define EE_UINT16_LOWEDGEOIRTSET      2169   // Not used; the OIRT edges are fixed. Kept so the EEPROM layout stays the same
#define EE_UINT16_HIGHEDGEOIRTSET     2173   // Not used
#define EE_INT16_AMLEVELOFFSET        2177
#define EE_UINT16_FREQUENCY_OIRT      2181
#define EE_STRING_XDRGTK_KEY          2185  // 11 byte
#define EE_BYTE_FASTPS                2196
#define EE_BYTE_TOT                   2197
#define EE_BYTE_MWREGION              2198
#define EE_BYTE_SPISPEED              2199
#define EE_BYTE_AMSCANSENS            2200
#define EE_BYTE_FMSCANSENS            2201
#define EE_BYTE_SKIN                  2203
#define EE_BYTE_XDRGTKMUTE            2204
#define EE_BYTE_FMAGC                 2205
#define EE_BYTE_AMAGC                 2206
#define EE_BYTE_FMSI                  2207
#define EE_BYTE_SCANSTART             2208
#define EE_BYTE_SCANSTOP              2209
#define EE_BYTE_SCANHOLD              2210
#define EE_BYTE_SCANMEM               2211
#define EE_BYTE_SCANCANCEL            2212
#define EE_BYTE_SCANMUTE              2213
#define EE_BYTE_AUTOSQUELCH           2214
#define EE_BYTE_LONGBANDPRESS         2215
#define EE_BYTE_SHOWCLOCK             2216
#define EE_BYTE_SHOWLONGPS            2217
#define EE_UINT16_MEMSTARTFREQ        2218
#define EE_UINT16_MEMSTOPFREQ         2222
#define EE_BYTE_MEMSTARTPOS           2226
#define EE_BYTE_MEMSTOPPOS            2227
#define EE_BYTE_MEMPIONLY             2228
#define EE_BYTE_MEMDOUBLEPI           2229
#define EE_STRING_RABBITEARSUSER      2230
#define EE_STRING_RABBITEARSPASSWORD  2241
#define EE_BYTE_WAITONLYONSIGNAL      2253
#define EE_UINT16_CALTOUCH1           2254
#define EE_UINT16_CALTOUCH2           2258
#define EE_UINT16_CALTOUCH3           2262
#define EE_UINT16_CALTOUCH4           2266
#define EE_UINT16_CALTOUCH5           2270
#define EE_BYTE_INVERTDISPLAY         2274
#define EE_BYTE_NTPOFFSET             2275
#define EE_BYTE_AUTOLOG               2276
#define EE_BYTE_AUTODST               2277
#define EE_BYTE_CLOCKAMPM             2278
#define EE_UINT16_LOGCOUNTER          2279
#define EE_UINT16_PICTLOCK            2283
#define EE_BYTE_WIFI_STATICIP         2287
#define EE_UINT16_WIFI_IP             2288
#define EE_UINT16_WIFI_GATEWAY        2292
#define EE_UINT16_WIFI_SUBNET         2296
#define EE_BYTE_ARS_DISPLAY           2301
#define EE_BYTE_NTPOFFSET_MIN         2302
#define EE_BYTE_PISQUELCH             2431
#define EE_BYTE_EONTA                 2432
#define EE_BYTE_FIXEDSQUELCH          2433
#define EE_BYTE_SQUELCHLEVEL          2434
// The air band is stored behind everything else, so nothing moves in radios that are already in use
#define EE_BYTE_AIRSTEPSIZE           2496
#define EE_UINT16_FREQUENCY_AIR       2497  // 4 bytes
#define EE_BYTE_BWSET_AIR             2501
#define EE_BYTE_AMDEMOD               2502
#define EE_BYTE_AIRDEMOD              2503
#define EE_BYTE_BWSET_NFM             2504
#define EE_BYTE_BWSET_SSB             2505
#define EE_BYTE_BWSET_CW              2506
#define EE_PRESET_DEMOD_START         2507  // 99 * 1 byte, the mode + 1 of a memory on SW and VHF, 0 for none
#define EE_PRESET_FINE_START          2606  // 99 * 1 byte, the part below 1 kHz in 10 Hz
#define EE_BYTE_CWPITCH               2705  // In 10 Hz
#define EE_BYTE_CWREVERSE             2706
#define EE_BYTE_RTTYREVERSE           2707
#define BW_PLACES 4                         // LW, MW, SW, VHF
#define BW_KINDS 4                          // AM, SSB, CW and RTTY, NFM
#define EE_BYTE_BWSET_LW              2708  // The filter per band; SW keeps the bytes above, VHF AM has BWSET_AIR
#define EE_BYTE_BWSET_MW              2709
#define EE_BYTE_BWSET_AIR_SSB         2710
#define EE_BYTE_BWSET_AIR_CW          2711
#define EE_BYTE_BWSET_AIR_NFM         2712
#define EE_BYTE_LMDEMOD                2713  // LW mode
#define EE_BYTE_MWDEMOD                2714  // MW mode
#define EE_BYTE_AGC_FAST              2715  // The gain control of SSB, CW and RTTY
#define EE_BYTE_SAM_SIDE              2716  // 0 both sidebands, 1 upper, 2 lower
#define EE_BYTE_NR                    2717
#define EE_BYTE_RTTY_MODE             2718  // 0 45.45 Bd / 170 Hz, 1 50 Bd / 450 Hz, 2 75 Bd / 170 Hz

#define FM_FILTERS 21
static const uint16_t FMWidths[FM_FILTERS + 1] = {0, 56, 64, 72, 84, 97, 114, 133, 151, 168, 184, 200, 217, 236, 254, 287, 311, 48, 42, 36, 32, 28};   // kHz of an FM filter (BWset); the last five are own filters
static const char* DemodNames[] = {"AM", "USB", "LSB", "NFM", "CW", "RTTY", "SAM", "WFM", "PSK31", "FT8", "FT4", "FT2"};   // In the order of DEMOD_AM and on
static const char* BWButtonLabelsSSB[] = {"1.5", "2.1", "2.7", "4"};                 // kHz
static const char* BWButtonLabelsCW[] = {"0.2", "1.5", "2.1", "2.7"};                // 200 Hz is the filter of the patch

// Memory channel database
typedef struct {
  byte          bw;
  byte          band;
  bool          ms;
  byte          demod;          // SW and VHF, 255 for none
  byte          fine;           // SSB and NFM: 10 Hz below the kHz
  unsigned int  frequency;
  char          RDSPI[5];
  char          RDSPS[9];
} mem;

enum SCAN_CANCEL {
  SCAN_CANCEL = OFF, CORRECTPI, SIGNAL
};


enum RADIO_TUNE_MODE {
  TUNE_MAN, TUNE_AUTO, TUNE_MEM, TUNE_MI_BAND
};

enum RADIO_POWER_MODE {
  LCD_OFF, LCD_BRIGHTNESS_1_PERCENT, LCD_BRIGHTNESS_A_QUARTER, LCD_BRIGHTNESS_HALF, RADIO_POWER_MODE_CNT
};

enum RADIO_HARDWARE_MODEL {
  BASE_ILI9341 = 0, PORTABLE_ILI9341, PORTABLE_TOUCH_ILI9341,
  RADIO_HARDWARE_CNT
};

enum RADIO_BATTERY_SELECTION {
  BATTERY_NONE = 0, BATTERY_VALUE, BATTERY_PERCENT,
  RADIO_BATTERY_CNT
};

enum RADIO_FM_DEEMPHASIS {
  DEEMPHASIS_NONE = 0, DEEMPHASIS_50, DEEMPHASIS_75,
  DEEMPHASIS_COUNT
};

enum SPI_SPEED_ENUM {
  SPI_SPEED_DEFAULT = 0, SPI_SPEED_10M, SPI_SPEED_20M, SPI_SPEED_30M, SPI_SPEED_40M, SPI_SPEED_50M, SPI_SPEED_60M, SPI_SPEED_AUTO,   // 7 = automatic (dynamic) speed
  SPI_SPEED_COUNT
};

enum RADIO_MEM_POS_STATUS {
  MEM_DARK, MEM_NORMAL, MEM_EXIST
};


#pragma GCC diagnostic pop
