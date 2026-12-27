#pragma once
// Strings used by the setup portal and logbook.
const char* textUI(uint16_t number) {
  bool pl=number<300?!Deepena::webEnglish():UI::polish;
  if(pl) switch(number) {
    case 286: return "Dziennik odbioru";
    case 287: return "Pobierz dziennik";
    case 288: return "Dziennik jest pusty";
    case 289: return "Na dół";
    case 299: return "Dziennik ma ponad 130 wpisów. Pobierz plik CSV, aby zobaczyć wszystkie.";
    case 301: return "Połącz radio z siecią Wi-Fi, aby korzystać z funkcji zdalnych.";
    case 302: return "Konfiguruj Wi-Fi";
    case 303: return "Sieć ukryta";
    case 304: return "Nazwa sieci Wi-Fi";
    case 305: return "Wpisz SSID lub wybierz sieć";
    case 306: return "Hasło";
    case 307: return "Wpisz hasło";
    case 308: return "Zapisz i połącz";
    case 309: return "Szukaj ponownie";
    case 310: return "Łączenie z siecią";
    case 311: return "Połączono z siecią";
    case 312: return "Możesz zamknąć tę stronę.";
    case 313: return "Nie udało się połączyć z siecią";
    case 314: return "Spróbuj ponownie";
    case 315: return "Opcje";
    case 316: return "Wybierz Wi-Fi";
    case 317: return "Nie znaleziono sieci. Odśwież stronę.";
    case 318: return "Zapisano dane sieci";
    case 323: return "DHCP";
    case 324: return "Adres IP";
    case 325: return "Maska podsieci";
    case 326: return "Brama";
  }
  switch(number) {
    case 286: return "Your logbook";
    case 287: return "Download logbook";
    case 288: return "Logbook is empty";
    case 289: return "Go to bottom";
    case 299: return "The logbook contains over 130 entries, which the viewer cannot process. Please download the CSV file to process it.";
    case 301: return "Connect this device to a WiFi network to enable remote features.";
    case 302: return "Configure WiFi";
    case 303: return "Hidden network";
    case 304: return "WiFi Network Name";
    case 305: return "Enter SSID or tap a network above";
    case 306: return "Password";
    case 307: return "Enter password";
    case 308: return "Save and Connect";
    case 309: return "Scan again";
    case 310: return "Connecting to";
    case 311: return "Connected to";
    case 312: return "You may now close this page.";
    case 313: return "Could not connect to";
    case 314: return "Click here to try again";
    case 315: return "Options";
    case 316: return "Select WiFi";
    case 317: return "No networks found. Refresh to scan again.";
    case 318: return "Credentials Saved";
    case 323: return "DHCP";
    case 324: return "IP address";
    case 325: return "Subnet mask";
    case 326: return "Gateway";
    default: return "";
  }
}
