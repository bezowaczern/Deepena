#pragma once
// Included in Console. All controls remain reachable with three keys and a dial.
static uint16_t bg,panel,ink,teal;
static void palette() {
  struct Colors { uint16_t base,tile,text,accent; };
  static const Colors themes[]={
    {0x1083,0x2146,0xff9b,0x3efa}, {0xffff,0xe73d,0x1083,0x032e},
    {0,0x1082,0xffff,0x37fc}, {0xffff,0x5e7f,0x1829,0x890d}
  };
  auto c=themes[Physical::cfg.theme];
  bg=c.base;panel=c.tile;ink=c.text;teal=c.accent;
}
static String sqText() {
  if(localAutoSQ) return "SQ Auto";
  int n=Physical::level();
  if(!n) return tr("SQ off","SQ wył.");
  if(n==100) return "SQ Stereo";
  return String("SQ ")+(n-10)+" dBµV";
}
static void adjustSQ(int delta) {
  auto &c=Physical::cfg;
  if(c.source==Physical::Pot) return;
  if(localAutoSQ) {
    localAutoSQ=false;
    EEPROM.writeByte(EE_BYTE_AUTOSQUELCH,0);
    EEPROM.commit();
  }
  int n=constrain(int(c.level)+delta,0,100);
  if(n!=c.level) {c.level=n;Physical::mark();}
  notice=sqText(); noticeAt=millis();
}
static String hardwareLabel(int i) {
  auto &c=Physical::cfg;
  switch(i) {
    case 0: {
      const char *names[]={tr("Dark","Ciemny"),tr("Light","Jasny"),"AMOLED","Trans"};
      return String(tr("Theme: ","Motyw: "))+names[c.theme];
    }
    case 1:return c.touch?tr("Touch on","Dotyk wł."):tr("Touch off","Dotyk wył.");
    case 2:return c.flip?tr("Flip 180°","Obrót 180°"):tr("Flip 0°","Obrót 0°");
    case 3:return c.invert?tr("Colors B","Kolory B"):tr("Colors A","Kolory A");
    case 4:return c.direction?tr("Dial reversed","Gałka odwrotnie"):tr("Dial normal","Gałka zwykle");
    case 5:return c.optical?tr("2 edges/click","2 zbocza/krok"):tr("4 edges/click","4 zbocza/krok");
    case 6:return c.swap?"BW MODE BAND":"BAND MODE BW";
    case 7:return c.knob?tr("Dial key on","Klik gałki wł."):tr("Dial key off","Klik gałki wył.");
    case 8:return c.source==Physical::Menu?"SQ: Menu":c.source==Physical::Pot?"SQ: POT 35":"SQ: A35 B33";
    default:return c.reverse?tr("SQ reversed","SQ odwrotnie"):tr("SQ normal","SQ zwykle");
  }
}
static void hardwareChange(int i) {
  auto &c=Physical::cfg;
  switch(i) {
    case 0:c.theme=(c.theme+1)%4;palette();break;
    case 1:
      c.touch^=1;
      if(c.touch && c.source==Physical::Encoder) c.source=Physical::Menu;
      Physical::inputs();break;
    case 2:
      c.flip^=1;displayflip=c.flip;SetDisplayRotation();
      TouchCalData[4]^=6;tft.setTouch(TouchCalData);break;
    case 3:c.invert^=1;invertdisplay=c.invert;tft.invertDisplay(!invertdisplay);break;
    case 4:c.direction^=1;rotarymode=c.direction;break;
    case 5:c.optical^=1;optenc=c.optical;break;
    case 6:c.swap^=1;break;
    case 7:c.knob^=1;break;
    case 8:
      c.source=(c.source+1)%3;
      if(c.source==Physical::Encoder) c.touch=0;
      Physical::inputs();break;
    case 9:c.reverse^=1;break;
  }
  Physical::mark();repaint=true;
}
static void logStation() {
  byte result=addRowToCSV();
  notice=result==0 ? tr("Saved to logbook","Zapisano w dzienniku") : result==1 ? tr("Log write failed","Błąd zapisu dziennika") : tr("Logbook full","Dziennik pełny");
  noticeAt=millis();repaint=true;
}
static String helpLine(int row) {
  const char *bandKey=Physical::cfg.swap?"BW":"BAND",*bwKey=Physical::cfg.swap?"BAND":"BW";
  switch(focus*5+row) {
    case 0:return tr("Turn dial to tune","Obróć gałkę, aby stroić");
    case 1:return String(bandKey)+tr("  Band / hold for FM RDS","  Pasmo / przytrzymaj: RDS");
    case 2:return tr("MODE  Mode / hold for menu","MODE  Emisja / przytrzymaj: menu");
    case 3:return String(bwKey)+tr("  Filter / hold for step","  Filtr / przytrzymaj: krok");
    case 4:return tr("Tuning: frequency and VFO","Strojenie: częstotliwość i VFO");
    case 5:return tr("Menus: turn dial to move","Menu: obracaj gałkę");
    case 6:return tr("MODE  Select / confirm","MODE  Wybierz / zatwierdź");
    case 7:return String(bandKey)+tr("  Back","  Powrót");
    case 8:return String(bwKey)+tr("  Home","  Ekran główny");
    case 9:return tr("Use the dial to select digits","Gałką wybieraj cyfry");
    case 10:return tr("System > Hardware","System > Sprzęt");
    case 11:return tr("SQ: Menu, POT or encoder","SQ: menu, potencjometr lub enkoder");
    case 12:return tr("A35 B33 disables touch","A35 B33 wyłącza dotyk");
    case 13:return tr("Audio > SQ: turn, MODE to exit","Dźwięk > SQ: obrót, MODE kończy");
    case 14:return tr("Allow 3 s to save settings","Odczekaj 3 s na zapis ustawień");
    case 15:return tr("Spectrum: turn to move cursor","Widmo: obrót przesuwa kursor");
    case 16:return tr("MODE scan / hold to tune","MODE skan / przytrzymaj: dostrój");
    case 17:return String(bwKey)+tr("  Span / hold for peak","  Zakres / przytrzymaj: szczyt");
    case 18:return tr("RDS / FT: turn to scroll","RDS / FT: obróć, aby przewinąć");
    default:return tr("System > Wi-Fi / WWW: IP, PIN","System > Wi-Fi / WWW: IP, PIN");
  }
}
