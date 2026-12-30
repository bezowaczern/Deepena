# Deepena 2.0.0 · Dominika SQ5NO

W **MENU → System → Language: EN** przełączysz język radia na polski. Aby wrócić do angielskiego, wybierz **MENU → System → Język: PL**. Radio zapamiętuje zmianę w NVS. Ustawienie obejmuje też portal konfiguracji Wi-Fi. Długie nazwy stacji i opisy przewijają się w obrębie pola.

W przeglądarce wybierz **English** lub **Polski** na ekranie logowania albo w nagłówku panelu. Przeglądarka zapamiętuje wybór niezależnie od radia. Bez zapisanego wyboru oba interfejsy uruchamiają się po angielsku. Nazwy własne, dane z baz nadawców oraz odebrane wiadomości zachowują oryginalną pisownię.

Wersja dla Deepelec DP-666 oparta na PE5PVB v300 (b44eed0). Zawiera przebudowaną akwizycję próbek i dekodery RTTY oraz PSK31. Wersja 2.0.0 zawiera eksperymentalny odbiór FT8, FT4 i FT2 i wielokanałowy dekoder CW. Identyfikator protokołu XDR pozostaje zgodny z bazą. Znak ~ przed procentem baterii oznacza ostatni zapisany odczyt, a BAT? brak wiarygodnego pomiaru.

## Aktualizacja na Windows, Linux i macOS

Pobierz [Deepena-2.0.0.zip](https://github.com/bezowaczern/Deepena/releases/download/v2.0.0/Deepena-2.0.0.zip) i rozpakuj całą paczkę. W Windows zainstaluj esptool poleceniem `py -3 -m pip install "esptool>=4,<6"` i uruchom `flash.bat`. W Linuksie użyj `pipx install "esptool>=4,<6"` oraz `bash flash.sh`. Procedura uruchomienia BOOT i wyboru portu jest taka sama jak na Macu.

### macOS

1. Rozpakuj całe wydanie i otwórz Terminal w katalogu zawierającym `flash_mac.sh`. Wymagany jest esptool 4 lub 5. Możesz go zainstalować przez `brew install esptool`.
2. Naładuj radio i zamknij programy używające portu. Podłącz USB, włącz przełącznik główny, przytrzymaj ESP32 BOOT i naciśnij POWER, następnie zwolnij BOOT.
3. Uruchom `bash flash_mac.sh` i wybierz port radia. Zapis rozpocznie się od razu po wyborze portu. Nie odłączaj USB podczas zapisu.
4. Po udanym zapisie wyłącz radio i włącz je bez BOOT. W razie przerwania zapisu ponownie włącz BOOT i powtórz procedurę.

Skrypt jest przeznaczony do aktualizacji DP-666 z partycją aplikacji 0x10000 o rozmiarze 0x3B0000. Wgrywa wyłącznie aplikację przy 921600 baud. Pomija kopię, kontrolę partycji i osobny etap weryfikacji. Esptool może sam sprawdzić dane w ramach zapisu. W repozytorium skrypt korzysta z lokalnej kompilacji .pio/build/dp666, a w wydaniu z dp666/firmware.bin.

## Ekran i sterowanie

Radio uruchamia się w trybie ręcznym. Częstotliwość jest jedną liczbą w MHz, np. **14.07400 MHz**. Ostatnie miejsce odpowiada 10 Hz. Rzeczywisty krok zależy od emisji i pasma. Wskazanie dla AM lotniczego uwzględnia strojenie kanałów 8,33 kHz z rozdzielczością 100 Hz.

Na ekranie głównym gałka stroi radio. Przytrzymaj MODE, aby wejść do menu. W menu obrót przesuwa zaznaczenie, MODE lub kliknięcie gałki zatwierdza wybór, BAND cofa, a BW wraca do odbioru. **MENU → Pomoc** (ang. **Menu → Help**) otwiera cztery strony skrótów. Przewijaj je gałką albo dotknij lewej lub prawej części ekranu. Wybierz **Powrót** lub naciśnij BAND, aby wrócić do pozycji Pomoc w głównym menu. W widmie MODE uruchamia skan, przytrzymanie MODE i zwolnienie dostraja radio, BW zmienia zakres, a BAND wraca.

**System → Sprzęt** pozwala zmienić motyw, obrót o 180°, inwersję kolorów, dotyk, kierunek strojenia, liczbę zboczy na krok, obsługę kliknięcia gałki i kolejność BAND/BW. Przytrzymanie fizycznych BAND i BW przy włączaniu przywraca sterowanie trzema klawiszami bez dotyku i bez kliknięcia gałki. Odczekaj 3 s po zmianie ustawień przed wyłączeniem.

**SQ** domyślnie regulujesz gałką w **Dźwięk → SQ**. Dostępne są wyłączenie, próg od −9 do 89 dBµV i odbiór tylko stereo na FM. Wyłącz Auto SQ, aby użyć potencjometru. **POT 35** oznacza wejście analogowe GPIO35. **A35 B33** wybierz wyłącznie w radiu z enkoderem podłączonym do GPIO35 i GPIO33. Ta opcja wyłącza dotyk, który korzysta z GPIO33. Ponowne włączenie dotyku przywraca regulację SQ z menu. Nie zmieniaj okablowania.

Na V102/V205 filtry NFM mają szerokości 3, 4, 6, 8, 10, 12,5 i 15 kHz. SAM i AM współdzielą ustawienie oraz listę 1,8 / 2 / 2,4 / 3 / 3,5 / 4 / 4,7 / 5,1 / 6 / 7 / 8 / 10 / 12 / 17 kHz.

| Przycisk | Krótko | Przytrzymanie na ekranie głównym |
| --- | --- | --- |
| BAND | Zakresy i skróty pasmowe | Na FM/OIRT po 0,8 s otwiera statystyki RDS. Na pozostałych pasmach działa jak krótkie naciśnięcie. |
| MODE | Wybór emisji poza FM/OIRT | Po 0,8 s otwiera ustawienia, również na FM/OIRT. |
| BW | Wybór filtra, w FT historia SPOTS | Po 0,8 s otwiera listę kroków strojenia. |
| Gałka | MENU | Na FM/OIRT po sekundzie i zwolnieniu zapisuje wpis do dziennika. |

Ekran pozostaje włączony podczas pracy. Jasność zmienisz przez **MENU → System → Light**. Do wyłączania odbiornika służy fizyczny przełącznik.

Po zmianie ustawienia radio pozostaje w otwartym menu. W **MENU → Krok** wybierz odstęp odpowiedni dla emisji. Auto przywraca siatkę kanałową radia. Lista kroków jest też w panelu WWW. Po ustawieniu czasu lub wpisaniu częstotliwości z menu radio wraca do odpowiedniego podmenu. **Back** cofa do poprzedniego poziomu, a **BW** zamyka menu. Po wejściu skrótem **Back** wraca do odbioru.

| Pozycja | Funkcje |
| --- | --- |
| Spectrum, Waterfall, I/Q span | Analizator RF, przełącznik i zakres wodospadu |
| Step, Theme | Krok strojenia i motyw ekranu |
| Tuning | Wpisywanie częstotliwości, krok, VFO A/B, AGC SSB i korekta częstotliwości |
| Memory | Zapisywanie, przywoływanie i edycja stacji |
| Audio | Głośność, wyciszenie, automatyczna blokada szumów i NR |
| Decoders | Ton i wstęga CW, parametry RTTY, znak i lokator FT |
| Broadcast | Region, stereo FM, EiBi + Aoki, obiekty LW/MW i statystyki RDS na FM/OIRT |
| System | Zegar, Wi-Fi i dostęp WWW, jasność, pomiar baterii, sprzęt i język |
| Help | Cztery strony pomocy dostępne bezpośrednio w ustawieniach |

### Powrót po wyłączeniu

Po zmianie częstotliwości, emisji albo NR odczekaj **3 sekundy** przed wyłączeniem radia. Po odcięciu zasilania przyciskiem lub przełącznikiem radio wczyta ostatni utrwalony stan. Wcześniejsze wyłączenie może przywrócić poprzednie ustawienie. Przy pierwszym uruchomieniu wersji 2.0.0 radio korzysta ze starszych ustawień EEPROM, o ile nie ma jeszcze zapisu NVS.

Po ustabilizowaniu strojenia firmware zapisuje w NVS jedną wartość 64-bitową pod kluczem danego pasma. Numer kolejny wskazuje ostatnio używane pasmo. Pozycja zawiera częstotliwość, emisję, poziom NR i sposób strojenia lotniczego AM. Zmiana strojenia nie wymaga przepisywania całego obrazu EEPROM. Sam rozruch, skanowanie i powrót do zapisanego ustawienia przed upływem trzech sekund nie wymuszają zapisu. Klient XDR może po połączeniu wybrać inną częstotliwość.

VFO zapamiętują w RAM częstotliwość, pasmo, emisję, krok i filtr. Pierwsze przełączenie kopiuje bieżące ustawienia.

Na ekranie dotykowym dotknij częstotliwości, aby otworzyć klawiaturę. Na DP-666 wystarczy zacząć wpisywać cyfry na klawiaturze sprzętowej. DX usuwa ostatnią cyfrę. Zatwierdź przez OK lub Enter. Radio uzupełnia końcowe zera osobno dla każdego zakresu. Przy kilku dopasowaniach wybierz numer pozycji lub użyj gałki. Drugie Enter zatwierdza podświetloną pozycję. Radio preferuje bieżące pasmo. Przykładowo `9680` pasuje do 9680 kHz na KF i 96,80 MHz na FM. W panelu WWW wpisuj pełną częstotliwość w kHz. Dotknięcie VFO, emisji, filtra lub kroku pozwala je zmienić. Dotknij miernika, aby otworzyć Audio. Kalibrację dotyku uruchomisz, przytrzymując MODE i BW podczas startu radia.

### Pamięć stacji

Radio i panel WWW współdzielą 99 miejsc w EEPROM. Firmware korzysta z istniejącego układu pamięci PE5PVB. Lista grupuje wpisy według zakresu i sortuje po częstotliwości. Numer przed nazwą pasma wskazuje stałe miejsce w pamięci, więc przy zmianie kolejności pozostaje taki sam.

1. Dostrój radio. W **MENU → Memory** wybierz **+ Save current**. Radio użyje pierwszego wolnego miejsca. Na FM domyślną nazwą jest odebrany PS.
2. Przejdź do stacji gałką lub dotykiem. **Prev** i **Next** przewijają strony. Wybierz **Tune**, aby odtworzyć częstotliwość, filtr, emisję lub ustawienie stereo FM.
3. **Rename** otwiera edytor. Znak `_` wstawia spację, `<` kasuje ostatni znak, **OK** zapisuje nazwę. **Replace** zastępuje wpis bieżącym odbiorem, a **Delete** go usuwa. Obie operacje wymagają potwierdzenia.
4. W panelu WWW skorzystaj z sekcji **Pamięć stacji**. Opcjonalną nazwę wpisz przed dodaniem lub zastąpieniem. Limit dawnego pola PS to 8 bajtów UTF-8. Polskie litery mogą zajmować więcej niż jeden bajt. Przy pełnej pamięci usuń lub zastąp wybrany wpis.

### Zegar i praca w terenie

Na głównym ekranie **UTC** i **LOC** pokazują czas z sekundami. Dotknij zegara lub wejdź w **MENU → System → Clock**. W nagłówku widać ostatnie źródło czasu, np. NTP, RDS, MAN lub RTC. Po uruchomieniu bez poprawnego zegara radio pokazuje kreski do czasu pierwszej synchronizacji.

Dla Polski wybierz **UTC+01:00** i **DST EU**. Przycisk ze strefą przesuwa ustawienie o godzinę. Przyciski **− 15 min** i **+ 15 min** służą do korekty strefy. Zmiana strefy nie przestawia UTC. Dostępne są przesunięcia od UTC−12 do UTC+14, brak zmiany sezonowej, reguły [UE](https://eur-lex.europa.eu/legal-content/EN/TXT/?uri=CELEX%3A32000L0084) i [USA](https://www.nist.gov/pml/time-and-frequency-division/popular-links/daylight-saving-time-dst) oraz **RDS offset**. Ostatni tryb używa przesunięcia z nadajnika bez dodatkowego doliczania czasu letniego. Do pierwszego poprawnego CT korzysta z ustawionej strefy standardowej.

- Przy działającym NTP radio synchronizuje czas przez Wi-Fi. Po utracie połączenia może ponownie skorzystać z RDS.
- Bez Wi-Fi wybierz silną stację FM nadającą CT. Pozostań na niej przez dwie kolejne ramki grupy 4A z tym samym potwierdzonym PI. Może to potrwać około dwóch minut. **Sync RDS** wymusza przyjęcie następnego potwierdzonego CT nawet po synchronizacji ręcznej. Po pojawieniu się RDS jako źródła możesz wrócić na KF.
- Zostaw **CT = UTC** dla standardowego RDS. Zimą 18:20 UTC i przesunięcie +1 dają 19:20 LOC. Jeśli nadajnik błędnie podaje w polu UTC już 19:20 oraz przesunięcie +1, wybierz **CT = local**. Odbiornik odejmie godzinę przed ustawieniem UTC. To ustawienie jest globalne. Przy powrocie do poprawnie nadającej stacji przywróć **CT = UTC**.
- Bez NTP i RDS wybierz **Set UTC**. Wpisz datę UTC jako **YYMMDD**, potwierdź i wpisz godzinę **HHMMSS**. Naciśnij Enter w odpowiedniej sekundzie. Przyciski **− 0.1 s** i **+ 0.1 s** korygują ustawiony zegar. Ręczna zmiana blokuje automatyczną korektę RDS do ponownego wybrania **Sync RDS**, udanej synchronizacji NTP lub restartu.
- Przed pracą z FT8 porównaj UTC z wiarygodnym wzorcem. [RDS CT](https://github.com/windytan/redsea/wiki/Time-and-timestamps) wyznacza początek minuty momentem nadania grupy. Opóźnienia nadajnika i odbiornika wpływają na dokładność.

### Dostępne emisje

| Zakres | Emisje |
| --- | --- |
| FM i OIRT | FM z RDS |
| SW | AM, SAM, USB, LSB, CW, RTTY, PSK31, FT8, FT4, FT2, NFM |
| LW, MW | AM, SAM, USB, LSB, CW, RTTY, PSK31, NFM |
| VHF, w tym AIR i 2 m | AM, SAM, USB, LSB, CW, RTTY, PSK31, FT8, FT4, FT2, NFM, WFM |

LW i MW zapamiętują emisję osobno. Opcje SAM i dekoderów zależą od funkcji wykrytej poprawki tunera. PSK31 na VHF korzysta eksperymentalnie ze wspólnej ścieżki SSB i filtra tonu. Przy przejściu między częścią lotniczą a resztą VHF AM i NFM przełączają się automatycznie. Czułość i dostępność kanałów zależą od toru radiowego. Wybór emisji nie potwierdza poprawnego odbioru na konkretnej częstotliwości.

### Wspólny rozkład EiBi + Aoki

Połącz radio z Wi-Fi, sprawdź datę i UTC oraz wyjdź z trybu FT. Uruchom aktualizację w jednym z dwóch miejsc.

- **Radio** — MENU → Broadcast → **Update EiBi+Aoki**.
- **WWW** — pozostaw radio na ekranie głównym. W panelu wybierz Radiofonia → **Aktualizuj EiBi + Aoki**.

Odbiornik pobiera [EiBi](http://eibispace.de/dx/eibi.txt) przez HTTP i [Aoki NDXC](https://ndxc.info/wordpress/wp-content/uploads/freqdb/sked.csv) przez HTTPS. Przy błędzie HTTPS sprawdź datę i zsynchronizuj UTC z NTP lub RDS. Serwer Aoki wymaga poprawnej daty do weryfikacji certyfikatu. ESP32 scala oba strumienie, sprawdza wynik i zapisuje wspólny rozkład do użytku offline. Przeglądarka po udanej aktualizacji ponownie odczytuje listę. Nie trzeba importować plików ani zakładać konta w serwisach nadawców.

**Nie wyłączaj radia podczas aktualizacji.** W czasie pobierania pozostałe funkcje odbiornika są wstrzymane. Przed zastąpieniem danych firmware sprawdza odpowiedzi obu serwerów, pierwsze rekordy, pamięć RAM i miejsce na rozkład. W partycji SPIFFS o rozmiarze 256 KiB zwykle mieści się jedna pełna lista. Gdy brakuje miejsca na obie kopie, wcześniejszy rozkład zostaje usunięty przed zakończeniem pobierania. W razie przerwania uruchom aktualizację ponownie. Przy komunikacie SPIFFS full sprawdź zajętość pamięci przez dziennik.

W radiu wybierz **Broadcast → Search stations**. Przycisk **Use … kHz** kopiuje bieżącą częstotliwość do pola kHz i przenosi zaznaczenie na **Search**. W panelu WWW po rozwinięciu rozkładu wybierz **Użyj … kHz**. Wyniki odświeżą się od razu. Obie funkcje zaokrąglają częstotliwość do najbliższego kHz i zachowują pozostałe filtry. Działają na LW, MW i KF do 30 MHz. Jeśli lista jest pusta, sprawdź też filtr pasma.

Do wpisania fragmentu nazwy i języka służy klawiatura wielokrotnego naciskania. Godzinę podaj jako HHMM w UTC, datę jako RRMMDD. **Band** przełącza LW, MW i SW, **Day** wybiera dzień, **Clear** usuwa filtry. **Search** wyszukuje fragment nazwy bez rozróżniania wielkości liter, np. **shannon**. Podczas wyszukiwania możesz wrócić przez **Back**. Nagłówek pokazuje numer strony, liczbę stron i liczbę wyników w nawiasie. **Prev** i **Next** przewijają wyniki po pięć na radiu, a w WWW po 20. Indeks wyników jest przechowywany w RAM do wyjścia z listy. E oznacza EiBi, A oznacza Aoki, E+A oznacza zgodne wpisy obu źródeł. Wybranie pozycji stroi radio w AM. Dotyczy to również wyników WWW. Przy emisjach innych niż AM wybierz odpowiedni tryb ręcznie.

W WWW filtry działają łącznie. **Teraz UTC** korzysta z zegara urządzenia z przeglądarką. Dla audycji przez północ sprawdzany jest dzień rozpoczęcia. Data uwzględnia sezon EiBi, dzień tygodnia, daty jednorazowe i wpisy typu 1.Su. Wpisy nieregularne mogą być widoczne codziennie. Aoki podaje niedzielę jako dzień 1, EiBi poniedziałek. Porównanie obejmuje częstotliwość zaokrągloną do kHz, godziny, dni, regułę kalendarzową, kod kraju, nazwę i język. Różne pisownie mogą pozostać osobnymi wierszami.

**LW/MW sites** w radiu i **Obiekty LW/MW** w WWW to dodatkowy katalog bez konta. Obejmuje 316 pozycji z tabel aktywnych nadajników [LW](https://en.wikipedia.org/wiki/List_of_longwave_radio_broadcasters) i [MW w Europie](https://en.wikipedia.org/wiki/List_of_European_medium_wave_transmitters). Autorzy Wikipedii, [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), szczegóły w AM-LICENSE.txt. Katalog działa bez rozkładu. Nie potwierdza bieżącej emisji. W WWW filtry daty lub czasu ukrywają obiekty bez rozkładu, w radiu przycisk obiektów uwzględnia tylko nazwę, język, kHz i pasmo. Dane odtwarza `python3 tools/build_am.py`. MWList nie jest potrzebny.

Na LW, MW i SW ekran główny pokazuje nadawcę, język i godziny UTC, gdy są dostępne. Kilka wyników zmienia się co 4 s. Bez zegara radio pokazuje wszystkie pasujące godziny. Tryby tekstowe mają pierwszeństwo. Nazwa z wykazu obiektów przy braku audycji jest tylko wskazówką.

Dane EiBi udostępnia Eike Bierwirth, a Aoki grupa NDXC. W firmware znajduje się słownik na podstawie [tabeli oznaczeń EiBi](http://eibispace.de/dx/README.TXT), bez rozkładu stacji. Do odtworzenia słownika służy `python3 tools/eibi_languages.py README.TXT > src/eibi_languages.inc`. Przy nieznanym języku pozostaje godzina audycji.

### Częstotliwości skali USB w kHz

| Pasmo | FT8 | FT4 | FT2 |
|---|---:|---:|---:|
| 160 m | 1840 | 1843 | 1839 |
| 80 m | 3573 | 3575 | 3577 † |
| 60 m | 5357 | 5360 | 5357 † |
| 40 m | 7074 | 7047,5 | 7052 |
| 30 m | 10136 | 10140 | 10144 |
| 20 m | 14074 | 14080 | 14084 |
| 17 m | 18100 | 18104 | 18108 |
| 15 m | 21074 | 21140 | 21144 |
| 12 m | 24915 | 24919 | 24923 |
| 10 m | 28074 | 28180 | 28184 |
| 2 m | 144174 | 144150 | 144170 † |

† Robocze wartości odbiorcze Deepeny. [Wykaz 4X4XM](https://www.qsl.net/4x4xm/HF-Ham-Bands/Digital-Ham-Communication-Frequencies.htm) nie podaje kanałów FT2 dla tych trzech pasm. Poza tabelą i zakresem odbiornika zmiana emisji zachowuje dotychczasowe strojenie.

### Odbiór RTTY i PSK31

Wybierz emisję w **MODE**. W **Decoders** ustaw RTTY 45,45 Bd i 170 Hz, 50 Bd i 450 Hz lub 75 Bd i 170 Hz. Jeśli tony mark i space są zamienione, wybierz **RTTY reverse**. Po zmianie formatu dekoder odrzuca starą ramkę. Przy zbyt małej liczbie wiarygodnych próbek pomija znak. PSK31 obsługuje BPSK31 i koryguje odstrojenie oraz położenie okna symbolu.

W panelu WWW sekcja emisji cyfrowych pokazuje tekst oraz liczbę par I/Q na sekundę, błędy odczytu I²C i utracone próbki po przepełnieniu kolejki. Liczniki dotyczą bieżącego strojenia. S/s oznacza odczyty z tunera. Dla CW, PSK i RTTY każdy odczyt obejmuje dwie składowe I/Q pobierane kolejno pod wspólną blokadą magistrali. FT używa pojedynczych próbek detektora SSB. Kolejka mieści 512 próbek. Rzeczywista szybkość zależy od obciążenia I²C.

### Odbiór FT8, FT4 i FT2

W **MODE → FT** wybierz jedną emisję. W WWW użyj pola **Emisja**. Wybór zostaje zapisany razem ze stacją. Każdy spot przechowuje tryb odbioru. Poszczególne sloty są liczone od początku minuty UTC.

| Tryb | Slot | Długość ramki | Próby dekodowania od początku slotu |
|---|---:|---:|---:|
| FT8 | 15 s | 12,64 s | 12–15 s |
| FT4 | 7,5 s | 5,04 s | 5,04–7,5 s |
| FT2 | 3,75 s | 2,52 s | 2,52–3,75 s |

[FT4](https://wsjtx.github.io/wsjtx/guide-full.html) i [FT2](https://www.ft2.it/manual/decodium4_manual_en.html) wykorzystują 105 symboli. FT2 jest szczególnie wrażliwy na nieregularne próbkowanie. Do testów w eterze należy porównać zegar i DT z programem referencyjnym.

1. Sprawdź UTC. W terenie najpierw zsynchronizuj czas na FM przez **Clock → Sync RDS**, następnie wróć na KF lub 2 m. Z dostępem do sieci korzystaj z NTP. Korekta UTC przekraczająca 100 ms przerywa bieżącą ramkę.
2. Na wybranym paśmie zmień emisję przez **MODE → FT** lub panel WWW. Radio dostroi się według tabeli. Możesz potem dostroić je ręcznie. Ponowny wybór aktywnej emisji, pamięci i zamiana VFO zachowują własne częstotliwości. Radio ustawia nominalne 3 kHz. Dla FT8 dekodowanie rusza po 12 s od początku każdego slotu UTC, czyli w sekundach 12, 27, 42 i 57. Przez ostatnie 3 s radio nadal zbiera próbki i sprawdza następne sygnały. Pierwsza próba korzysta z dostępnych symboli, a kolejne uwzględniają końcówkę ramki. Na granicy slotu kończą się próby dla poprzedniego przedziału. Odbiór działa bez własnego znaku i bez sieci.
3. **BW / SPOTS** otwiera 128 ostatnich wiadomości w RAM. Najnowsza jest na dole. Przejście na inne pasmo, np. z 80 m na 40 m, czyści historię i znaczniki. Przewijaj gałką lub strzałkami. Zielony oznacza CQ, żółty RRR lub RR73, błękitny 73. Kolejno widać UTC początku ramki, szacowany SNR w dB, DT w sekundach, częstotliwość audio, dane geograficzne i skalę w MHz. Przypisanie DXCC według prefiksu może być niejednoznaczne.
4. W panelu WWW otwórz zakładkę **FT**. Zapisz lokator Maidenhead (4 lub 6 znaków), aby obliczać odległość i azymut. Mapa wskazuje środki pól podanych w odebranych ramkach. Po jej otwarciu przeglądarka pobiera widoczne kafelki bezpośrednio z [OpenStreetMap](https://operations.osmfoundation.org/policies/tiles/). Radio ich nie pobiera ani nie zapisuje. Bez internetu historia pozostaje dostępna.
5. Opcjonalnie wpisz znak i lokator, zaznacz wysyłkę i zapisz. [PSK Reporter](https://pskreporter.info/pskdev.html) otrzyma także Twoje dane odbiorcze. Ustawienia są trwałe. Odznaczenie wysyłki i zapis kasuje kolejkę. Radio grupuje nowe ramki z jawnym znakiem i lokatorem nadawcy, do 32 różnych znaków, co najmniej 5 minut odstępu między paczkami UDP. Spot zawiera częstotliwość skali powiększoną o ton oraz UTC. UDP nie potwierdza przyjęcia danych. Szacowany SNR nie jest wysyłany.

W wersji 0.5.5 zmniejszono przerwy między odczytami FT i usunięto powtórne blokowanie I²C. Błędy wydłużają przerwę do 32 taktów systemowych. W WWW przy stanie FT widzisz prędkość z ostatniego slotu, liczbę błędów I²C i utraconych próbek bufora od uruchomienia danego odbioru. Odczyt wymaga 99 taktów magistrali. Przy 400 kHz teoretyczny pułap wynosi 4040 odczytów/s, przed narzutem sterownika. Nie ma trybu 9600 odczytów/s. Test komputerowy przy 9600 próbkach/s sprawdza sam algorytm.

Od wersji 0.5.4 odbiornik FT szuka dominującego tonu i dopasowuje jego amplitudę oraz fazę w krótkich odcinkach. Drugie widmo liczy po odjęciu dopasowanego sygnału, zachowując pierwotny szczyt do dekodowania. Jeśli zabraknie RAM na dodatkowe bufory, działa analiza jednoprzebiegowa. Dla dominującego sygnału SNR jest szacowany z mediany stosunku mocy dopasowania do pozostałej energii. Inne silne stacje mogą zaniżyć wynik.

W teście komputerowym `tools/test_range.cpp` przy około 1600 odczytach/s oba komunikaty z tonami bazowymi 625 i 1750 Hz udało się odczytać przy +20 i −12 dB dla FT8, +20 i −6 dB dla FT4 oraz +20 i 0 dB dla FT2. To przykłady dla syntetycznego szumu, bez pomiaru czułości sprzętu. Przy +20 i −20 dB w tym samym teście radio symulowane przy 1600 odczytach/s gubiło słabszą wiadomość. W porównaniu na 24 nagraniach FT8 z nieregularnym wyborem próbek uzyskano 79 odczytów wobec 60 w 0.5.3, w tym 58 wspólnych.

TEF6686 V102/V205 udostępnia chwilową próbkę detektora bez kolejki FIFO. ESP32 zapisuje w RAM nieregularne odczyty I²C ze znacznikiem czasu i analizuje widmo do 3000 Hz. Odczyty nie wystarczają do odtworzenia ciągłego PCM. Widok SPOTS pokazuje rzeczywistą liczbę odczytów na sekundę z ostatniej ramki. Przy komunikacie **low RAM** wyłącz Wi-Fi i ponów próbę. SNR odnosi moc toru dekodowanego do sąsiednich tonów w przeliczeniu na 2500 Hz. Kwantyzacja, silne stacje i brakujące próbki ograniczają dokładność. DT jest liczony względem 0,5 s od początku slotu. Krok wynosi 80 ms dla FT8, 24 ms dla FT4 i 12 ms dla FT2. Wskazania nie są skalibrowane względem WSJT-X.

#### Znak, lokator i mapa

**MENU → Decoders → Call / Grid** otwiera edytor wielokrotnego naciskania. Naciśnij 2 raz dla A, dwa razy dla B, trzy dla C, cztery dla cyfry 2. Kolejne znaki z tego samego klawisza rozdziel przerwą 0,85 s. Klawisz 1 daje też ukośnik. W lokatorze po dwóch literach klawisze wpisują od razu cyfry. DX kasuje znak, Enter lub OK zapisuje. Sam lokator wystarcza do wyznaczania odległości i azymutu. Wyczyszczenie znaku lub lokatora wyłącza wysyłkę. Jeśli raportowanie jest aktywne, zmiana profilu dotyczy także przyszłych raportów.

W WWW przeciągnij mapę, kliknij nowy środek lub użyj kółka myszy nad punktem zainteresowania. Przycisk **Mój lokator** centruje mapę na odbiorniku. Odległość i kierunek liczone są między środkami pól. Dla ramek bez lokatora radio może wykorzystać wcześniejszy lokator tego samego znaku z historii pasma.

Dekoder FT8 przeszukuje widmo co 3,125 Hz. Oznaczenie **FT8 L** informuje o oszczędnym wariancie widma (2 zamiast 3 bitów). Pomiar SNR uwzględnia rzeczywistą liczbę próbek na symbol i zakłada szum w paśmie 3 kHz. Przy silnych stacjach i małej liczbie próbek jest przybliżony.

### CW i selektywność

Po zmianie częstotliwości dekoder przez 70 ms szacuje poziom szumu w każdym kanale. Dopiero impulsy o dostatecznej długości i utrzymującej się przewadze nad szumem wpływają na rozpoznawanie znaków i ocenę tempa. Może to pominąć słabą, krótką kropkę, zwłaszcza tuż po dostrojeniu.

W **CW → BW** opcja **0.2** używa wąskiego toru poprawki TEF. **0.5 DSP** uruchamia pięć równoległych kanałów wokół tonu CW, co 100 Hz od −200 do +200 Hz. Drugi wiersz przełącza pary kanałów co 3 s. Każdy kanał osobno śledzi poziom, szum i długość znaków. Jest to zakres analizy dekodera. W głośniku pracują filtr pośredniej częstotliwości 1,8 kHz i ograniczenie góry audio do tonu CW + 250 Hz. Dokładnej szerokości 500 Hz w głośniku nie potwierdzono.

Dla USB/LSB zmieniono położenie pośredniej częstotliwości i połączono filtry pośredniej z ograniczeniem audio. Wartości są nominalne. Do weryfikacji użyj tego samego sygnału przy 3710 i 3714 kHz na LSB, porównaj 2,7 i 3 kHz przy stałym wzmocnieniu. Przesterowanie oraz emisje nadajnika wewnątrz odbieranego pasma mogą pozostać słyszalne.

W zakresie 144–146 MHz w trybie USB 2.0.0 utrzymuje środek filtra około 1,5 kHz powyżej wskazania z odchyleniem do 50 Hz. Wykorzystuje krok 100 Hz poprawki VHF. Zmiana ma ograniczyć ton powtarzający się co 1 kHz. Wymaga sprawdzenia na odbiorniku, np. przy powolnym przestrajaniu 144,298–144,302 MHz. Dekodery zachowują własne przesunięcia.

### Redukcja szumów

Wybierz **MENU → Audio → NR** lub użyj pola przy głośności w WWW. Kolejne naciśnięcia na radiu przełączają poziomy od 1 do 9 i wracają do OFF. Przy aktualizacji z 0.9.1 stare ustawienia 1, 2 i 3 przechodzą odpowiednio na 3, 6 i 9, zachowując dotychczasowe tłumienie. Zmiana działa od razu. Wybranie emisji **WFM** na VHF omija NR i zachowuje poziom na powrót do innych emisji.

Na AM, SAM, USB i LSB algorytm steruje głośnością i filtrem wysokich tonów TEF6686. Maksymalne tłumienie w przerwach mowy wynosi kolejno 2, 4, 6, 7, 9, 10, 12, 14 i 15 dB. Na USB i LSB filtr ogranicza wysokie tony także przy silnej stacji. Przy przestrajaniu SSB zachowuje stan, dopóki pomiary się nie ustabilizują. W trybach FM/OIRT i NFM algorytm korzysta z pomiaru stosunku nośnej do szumu. W CW, RTTY, PSK31 i FT redukcja dotyczy głośności odsłuchu. Nie nakłada dodatkowego filtra na próbki dekodera.

### Kalibracja częstotliwości

Wybierz **Menu → Strojenie → Korekta Hz**. Korekta detektora działa w SAM, USB, LSB, CW, PSK, RTTY i FT. Dodatnia wartość przesuwa odbiór w górę bez zmiany wskazania VFO. Oddzielne wartości dotyczą LW/MW/KF oraz AIR/VHF. Wybierz pasmo przed wejściem do menu. Zakres wynosi ±1000 Hz, kroki 1, 10 i 100 Hz. **Zapisz... → Potwierdź** stosuje i utrwala zmianę. Powrót z edytora porzuca zmianę. Aby usunąć korektę, zapisz 0 Hz.

### Wodospad I/Q

![Odbiór SAM na 15,350 MHz z wodospadem pod wskaźnikiem sygnału](screens/dp666-waterfall.png)

*Podgląd ekranu z kodu firmware. Wodospad wykorzystuje siedem powtarzanych bloków I/Q zarejestrowanych na DP-666.*

1. Na LW, MW lub KF wybierz SAM i ustaw przyciskiem BW filtr 6 kHz.
2. Wybierz **MENU → Zakres I/Q → AUTO**, następnie **MENU → Wodospad**, jeśli jest wyłączony. Wróć do odbioru.
3. Na V102 zakres obrazu wynosi 17 kHz, czyli około ±8,5 kHz od środka detektora. Zmiana BW na 4, 6 lub 10 kHz ustawia granicę pasma audio odpowiednio na 2, 3 lub 5 kHz. Przy BW 17 kHz dodatkowy filtr FIR jest pomijany.
4. W panelu WWW otwórz **FT → I/Q**. Jeśli widzisz **Read only**, zamknij menu radia, zatrzymaj skanowanie i rozłącz aktywne sterowanie XDR. Po zmianie szerokości poczekaj na odświeżenie liczników.

Dotknij obszaru między wskaźnikiem sygnału a dolnymi przyciskami, aby pokazać lub ukryć wodospad. Podczas strojenia zachowuje 47 wierszy historii względem bieżącego w chwili pomiaru VFO. Statystyki znajdziesz w panelu WWW.

#### Eksperymentalny bufor DSP V102

W panelu **FT → I/Q** sprawdź, czy pojawia się **DSP IQ 17000 Hz** i czy liczba wierszy na sekundę jest dodatnia. Przycisk **DSP · 152 I/Q** pobiera pojedynczy blok do CSV. Skrypt `python3 tools/check_iq.py deepena-dsp152.csv` sprawdza poprawność danych i szacuje położenie dominującego sygnału.

Wspólny patch V102 poza VHF używa pamięci MPX i RDS2, nieużywanej w tym trybie. Kod przechwytuje w detektorze fazę i amplitudę. Przed pełnym blokiem kontroluje zapis dwóch par, położenie wskaźnika i nienaruszone słowo za próbnym zapisem. Po zebraniu 152 par zatrzymuje zapis. Program sprawdza też słowo ochronne za całym blokiem. ESP32 pobiera dane w 76 transakcjach po cztery słowa. Każdy blok tworzy jeden wiersz. Pomiędzy blokami są przerwy.

Przyjęte tempo wewnątrz bloku to 40 625 albo około 42 188 par/s zależnie od oscylatora. Czasy w CSV są obliczone. Wartość **avg** opisuje efektywne tempo odbioru z przerwami. Blok obejmuje 3,60–3,74 ms. Odstęp częstotliwości wynikający z czasu obserwacji maleje z 317–330 do 267–278 Hz. Okno Hanna poszerza piki. Wyświetlacz nadal ma 128 kolumn. Dłuższy odczyt może zmniejszyć liczbę wierszy na sekundę.

W SAM, USB i LSB AUTO ustawia filtr pośredniej częstotliwości na 17 kHz. Ręczne 6, 10 i 17 kHz poszerzają filtr tylko w razie potrzeby. Gdy filtr jest poszerzony, osobny 36-punktowy filtr FIR przetwarza dźwięk po demodulacji. Dla SAM częstotliwość graniczna wynosi połowę BW, a dla USB i LSB odpowiada wybranej szerokości. Przy SAM 6 kHz i AUTO panel WWW powinien pokazać **DSP IQ 17000 Hz** oraz **FIR 3000 Hz**. Znacznik potwierdza przejście przez końcówkę kodu filtra. Charakterystykę dźwięku trzeba sprawdzić na wyjściu odbiornika. **FIR FAIL** oznacza, że program zlecił powrót do normalnego filtra po nieudanej weryfikacji. W razie problemów z dźwiękiem wyłącz wodospad. Silna sąsiednia stacja może wpływać na automatykę wzmocnienia, a w SSB może pogorszyć się tłumienie drugiej wstęgi. Aby wrócić do zwykłej selektywności, wyłącz wodospad lub ustaw zakres do 3 kHz. Przy BW 17 kHz obraz nie będzie szerszy od filtra. Widoczne pasmo użyteczne i aliasing sprawdź na odbiorniku.

Przy wyborze do 3 kHz i wąskim SAM lub SSB pozostaje dotychczasowy tor pojedynczych odczytów. W razie powtarzanych błędów **DSP fallback** oznacza powrót do prostszego toru. Wyłącz i ponownie włącz wodospad, aby ponowić próbę. W razie problemów z dźwiękiem lub zawieszania tunera wróć do poprzedniego obrazu 1.1.0 DSP128.

#### Pojedyncze odczyty I²C na V205, VHF i przy zbliżeniu

AUTO wykorzystuje tempo wolniejszego z dwóch okien, zostawia po 40 Hz zapasu na brzegach i zaokrągla zakres w dół co 20 Hz. Może przekroczyć 3 kHz. Faktyczna szerokość sygnału zależy też od filtra tunera. Ręczny limit od 500 do 3000 Hz co 500 Hz obowiązuje do wyłączenia radia. Środek detektora oznaczono dłuższą kreską. Może być przesunięty względem VFO. Gdy próbkowanie zwalnia, radio zawęża obraz. Poszerza go po 12 kolejnych szybszych oknach. Zmiana skali czyści historię.

Na V205 i VHF odczyt na żywo pobiera sześć bajtów obejmujących fazę, amplitudę i znacznik I/Q. Po błędzie transmisji lub znacznika następne okna używają ośmiu bajtów do restartu. Na V102 poza VHF pojedyncze odczyty korzystają z ośmiu bajtów i kopii ostatniej pary w pamięci DSP.

Przy I/Q dwa bufory po 128 par amplitudy i fazy pozwalają nakładać w czasie odczyt i obliczenia. Magistrala I²C pracuje z zegarem 1 MHz tylko podczas odczytu. Co drugie okno ma dodatkowe 14 µs między parami. Program oblicza widma z oknem Hanna na podstawie czasów transakcji. Porównuje świeże okna, gdy różnica tempa wynosi co najmniej 95 par/s. Tłumi składowe niespójne między widmami. Czerwony znacznik wskazuje podejrzenie zawinięcia silnej nośnej. Szybkie zaniki też mogą osłabiać obraz. Nie da się wykluczyć wszystkich aliasów, szczególnie gdy sygnały się nakładają.

WWW podaje tempo obu okien w parach/s, liczbę wierszy na sekundę (fps), efektywne tempo z przerwami (avg), maksymalny odstęp w ostatnim oknie (dt), błędy odczytu (I2C), odrzucone okna (drop), błędy odstępów (gap), tempa (rate), brak zmienności (flat), przekroczenia czasu (timeout), oczekiwanie na parę (wait) i podejrzenia aliasingu na liczbę porównań. Po przerwie pomiar ponawia się automatycznie. Po błędzie przywracania magistrali lub powtarzanych błędach odczytu wyłącz i włącz wodospad, aby ponowić próbę.

Test na radiu wykonaj na stabilnej nośnej w USB z filtrem 3 kHz. Sprawdź zmianę położenia prążka po przestrojeniu o 1 kHz, następnie działanie gałki, klawiatury, WWW, zmianę emisji i powrót z FM. Przy ocenie stabilności obserwuj przez kilka minut liczniki **drop**, **I2C** i **avg**. Brak ostrzeżeń nie wyklucza aliasingu.

### Test IQ

Eksperyment dla V102 i V205 w lokalnym wydaniu 2.0.0. Nie wymaga modyfikacji radia. Wykorzystuje dodatkowe instrukcje w procedurze odczytu FA81 wariantu DSP dla demodulatorów. W FM i przy odbiorze stereo polarnego pozostaje standardowa obsługa MPX i RDS2.

1. Wybierz na KF stabilną nośną, np. silną rozgłośnię AM. Ustaw USB około 1 kHz poniżej jej częstotliwości. Pozostań na ekranie odbioru. Na czas pierwszej próby wyłącz wodospad i odłącz klientów XDR.
2. W przeglądarce otwórz **FT → I/Q → I²C 400 kHz**. Przy powodzeniu zapisz CSV. Powtórz po przestrojeniu o dokładnie 100 Hz w obrębie tego samego filtra. Dla porównania możesz wykonać trzeci pomiar z dala od nośnej.
3. Opcjonalnie powtórz przy **I²C 1 MHz**. To eksperymentalna prędkość magistrali tylko na czas pomiaru. Jeśli pojawią się błędy I²C, wróć do 400 kHz. W razie błędu przywracania FA81 uruchom radio ponownie.
4. Uruchom `python3 tools/check_iq.py deepena-iq.csv` z katalogu paczki. Skrypt sprawdza czasy i przeliczenie, podaje średnią częstość odczytów, rozrzut odstępów i najsilniejszą składową w badanym zakresie. Jej położenie może być zniekształcone przez aliasing. Częstotliwość detektora obejmuje przesunięcie toru SSB. Zmiana VFO może zmieniać tylko cyfrową korekcję częstotliwości, bez przestrojenia syntezy tunera.

Każdy wiersz zawiera częstotliwość radia w Hz, czas środka transakcji I²C względem pierwszej próbki w µs, dwa oryginalne słowa detektora oraz I i Q obliczone przy założeniu 65536 jednostek na obrót i liniowej amplitudy. Dane są pobierane w jednym wywołaniu procedury DSP. Nie ma gwarancji jednoczesności ani ciągłości. Nie są to dane wprost z przetwornika ADC. S/s oznacza tempo odpowiedzi tunera, nie zegar DSP.

Warunkiem eksportu jest zgodność sygnatury, kontrolnego odczytu oscylatora i co najmniej czterech z ośmiu podwójnych odczytów amplitudy. Komunikaty FA81 marker, reference lub amplitude mismatch oznaczają odrzucenie eksperymentalnej odpowiedzi. Zapisz treść błędu i prędkość magistrali. Próbki nie są kierowane do dekoderów ani do wodospadu. Poprzednią kompilację 1.1.0 można przywrócić jej własnym instalatorem.

### Widmo RF i wodospad

**MENU → Widmo** uruchamia pomiar 151 punktów. Skanowanie zajmuje tuner, wycisza dźwięk i wstrzymuje dekodowanie. Może to spowodować utratę ramki FT. Zatrzymanie lub anulowanie pomiaru przywraca odbiór. Nagłówek pokazuje częstotliwość i poziom pod kursorem oraz czas ostatniego przebiegu w ms. Podczas przesuwania zakresu radio zachowuje wspólne punkty i mierzy brakujące. Aby odświeżyć cały wykres, wybierz Skanuj.

| Sterowanie | Działanie |
| --- | --- |
| BAND lub Powrót | Zakończ skanowanie i wyjdź |
| MODE lub Skanuj / Stop | Włącz albo zatrzymaj pomiar |
| BW lub Zakres | Zmień odstęp pomiarów wokół kursora |
| Przytrzymanie BW lub dotknięcie nagłówka | Wskaż najsilniejszy zmierzony punkt |
| Obrót gałki lub dotknięcie wykresu | Przesuń kursor |
| Obrót poza krawędź lub dotknięcie końca skali | Przesuń zakres o 50 punktów w granicach pasma |
| Przytrzymanie MODE, kliknięcie gałki lub Dostrój | Przejdź do częstotliwości kursora |

Odstępy zależą od emisji i dostępnego zakresu. Rozdzielczość RF ogranicza filtr tunera. Pomiar co 1 kHz nie oznacza selektywności 1 kHz.

Wodospad korzysta wyłącznie z I/Q. Analizator RF działa oddzielnie. W FT8, FT4, FT2, AM, NFM i WFM wodospad jest ukryty. Najnowszy wiersz pojawia się u góry. Kolory pokazują poziom względny.

- **IQ wąskie** na V102/V205 w CW, RTTY, PSK31 i szerszym SAM bez bufora DSP. Na ekranie odbioru widać wąski wycinek wokół tonu detektora lub nośnej SAM. To przefiltrowane pary I/Q z układu TEF. Odczyty mają znaczniki czasu, a przed FFT 128 próbek jest interpolowanych do równego odstępu i ważonych oknem Hanna. Typowy zakres wykresu wynosi ±200 Hz. Parametry akwizycji sprawdzisz w panelu WWW. Nie jest to gwarantowana zdolność rozdzielenia dwóch stacji.

### Bateria i TEF

Po inicjalizacji tunera i ekranu radio mierzy baterię przed połączeniem z Wi-Fi. Pomija pierwszą próbkę po konfiguracji ADC. Przy starcie radio porównuje maksymalnie cztery odczyty co 250 ms. Kończy serię, gdy dwa kolejne poprawne wyniki różnią się o mniej niż 12 mV. Przy braku poprawnych próbek ponawia odczyt po 40 ms. Jeśli nadal brakuje napięcia po starcie, radio podejmuje jeszcze dwa pomiary co 3 sekundy. Zwykły odstęp między pomiarami wynosi 60 sekund. Jeśli trwa aktualizacja rozkładu, pomiar następuje po jej zakończeniu. Ekran główny pokazuje procent i napięcie. Panel WWW podaje także wiek odczytu. Procent jest szacunkiem dla pojedynczego ogniwa Li-ion (3,0–4,2 V). Przy 10% lub mniej liczba na ekranie jest czerwona. Wartość zależy od stanu ogniwa, obciążenia i kalibracji dzielnika.

Radio bierze medianę z maksymalnie dziewięciu poprawnych próbek, wygładza zmiany i ogranicza skoki procentów w górę. Przez pierwsze trzy minuty po rozruchu wzrost o co najmniej 20 mV lub zaległość co najmniej 5 punktów procentowych przy rosnącym napięciu powoduje bezpośrednią korektę wskazania. Taka korekta nie włącza symbolu ładowania. **+** sygnalizuje wzrost wygładzonego napięcia o co najmniej 8 mV w ciągu minuty. Może to być efekt ładowania lub zmniejszenia obciążenia. Radio nie ma tu osobnego sygnału z ładowarki.

DP-666 używa GPIO13 (ADC2). [Sterownik Wi-Fi klasycznego ESP32](https://docs.espressif.com/projects/esp-idf/en/release-v4.4/esp32/api-reference/peripherals/adc.html) blokuje pomiary nawet przy uśpionym modemie. Gdy Wi-Fi jest włączone, radio co minutę zatrzymuje je, odczekuje 5 ms, mierzy napięcie i ponownie uruchamia sieć. **Przerwa w łączności może potrwać kilka sekund i zrywa aktywne sesje TCP.** Panel WWW ponawia odczyt automatycznie. XDRGTK lub fm-dx-webserver może wymagać ponownego połączenia. Jeśli Wi-Fi było wyłączone, pozostaje wyłączone.

**MENU → System → BAT (Wi-Fi pause)** wymusza pomiar od razu i rozpoczyna nową minutę. **~** oznacza nieudany odczyt lub poprzedni pomiar starszy niż 70 sekund. **BAT?** oznacza brak wiarygodnego pomiaru od startu.

Po dziesięciu kolejnych nieudanych odczytach statusu przez I²C pojawi się **TEF offline**. Zdarzenie i powrót komunikacji trafiają do diagnostyki. Sam błąd komunikacji nie określa przyczyny. Porównaj zachowanie przy naładowanym akumulatorze i podczas normalnej pracy na baterii.

### PI, PTY i częstotliwości AF

Obok nazwy stacji znajduje się czterocyfrowy szesnastkowy kod PI. Do potwierdzenia kodu i przy braku synchronizacji widnieje `PI ----`. Kod `0000` jest prawidłowy.

Na FM i OIRT obok PI widać krótki opis PTY. Przy braku danych pojawia się `--`. Głośność sprawdzisz w **MENU → Audio**. Cyfry i napisy na ekranie używają wygładzonych krojów DejaVu.

### Region i strojenie

Wybierz **MENU → Broadcast → Region** lub zmień region w panelu WWW. Po aktualizacji z 0.4.0 radio przejmuje poprzedni wybór PTY. Profil jest zapamiętywany po wyłączeniu radia.

| Profil | Programy | Deemfaza FM | Domyślny krok LW/MW |
| --- | --- | --- | --- |
| EU | RDS | 50 µs | 9 kHz |
| US | RBDS | 75 µs | 10 kHz |

Na KF domyślny krok AM wynosi 5 kHz. Profile wpływają również na obsługę kanałów lotniczych 8,33 kHz, które są dostępne w EU. Wartość Dev pokazuje zmierzoną dewiację szczytową oraz przyjęte odniesienie w kHz. Dla FM w EU i US odniesienie wynosi 75 kHz, a dla OIRT w EU przyjęto 50 kHz. Odbiornik nie zmienia dewiacji nadajnika. Zobacz [ITU-R BS.450-3](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.450-3-200111-S%21%21PDF-E.pdf).

**BAND** grupuje zakresy, skróty KF i VHF. FM/OIRT to jedna pozycja. Strojenie jest ciągłe w zakresie **64,000–108,000 MHz**, także między 74 a 87,5 MHz. W OIRT domyślny krok wynosi 30 kHz. Krok 1 kHz działa w całym zakresie. Zachowano osobne identyfikatory dla XDR. Na FM/OIRT krótkie naciśnięcie MODE jest nieaktywne. W BW pozycja Auto, o ile występuje, poprzedza filtry ułożone od najwęższego. Na FM/OIRT w trybie automatycznym nawias pokazuje bieżącą szerokość odczytaną z tunera, np. **Auto (114 kHz)**. W menu BW i panelu WWW jednostka jest w nagłówku. Do pierwszego poprawnego odczytu widnieje samo Auto.

### RadioText i statystyki

Krótki tekst pozostaje nieruchomy. Dłuższy zaczyna się przesuwać po 1,8 s i zatrzymuje na końcu na 1,6 s. Zmiana komunikatu lub flagi A/B rozpoczyna wyświetlanie od początku. Dopisywanie kolejnych fragmentów trwającego długiego komunikatu nie przerywa przewijania.

Dotknij PI lub PTY albo wybierz **MENU → Broadcast → RDS stats**. Strony zmienisz gałką lub strzałkami. Kliknięcie gałki lub Back zamyka widok.

| Strona | Zawartość |
| --- | --- |
| 1 | Synchronizacja, PI, PS, licznik Rx, PTY i PTYN, RadioText, flagi, ECC, LIC, AID, CT, PIN, długi PS, dane RBDS, RT+, eRT oraz dewiacja, zależnie od dostępności danych |
| 2 | Wszystkie odebrane częstotliwości alternatywne AF w MHz, do 50 pozycji, rosnąco, bez duplikatów i częstotliwości bieżącej |
| 3 | Widmo MPX 0–75 kHz, skala względna −70 do 0 dBFS, znaczniki 19, 38 i 57 kHz |
| 4–7 | Liczniki grup 0A–15B po osiem na stronę |

Lista AF zawiera dane z grup 0A. Radio nie sprawdza odbioru na tych częstotliwościach. `No AF` oznacza pustą listę. Dekoder pomija identyczne kolejne grupy. Zmiana częstotliwości zeruje statystyki. W panelu WWW rozwiń **Zaawansowany RDS**, aby zobaczyć pełny opis PTY, AF, MPX i liczniki grup.

### Zmiany względem 0.2.0

Usunięto klasyczny interfejs, dawne menu zaawansowane, gry, edytor motywów, animację startową, prezentacje slajdów, dawny widok EiBi i klasyczne ekrany pamięci i skanowania. Skanowanie sterowane przez XDR ma osobną obsługę. Wersja jest przeznaczona dla DP-666. Pliki 0.2.0 pozostają osobnym wydaniem.


## Sterowanie w przeglądarce

Włącz Wi-Fi. W **MENU → System → Wi-Fi / WWW** odczytaj IP i początkowy PIN, zamknij menu i otwórz w tej samej sieci `http://ADRES_IP_RADIA/`. Wpisz PIN lub zapisane hasło w formularzu Deepeny. Nazwa użytkownika **deepena** jest uzupełniana automatycznie. Dopóki nie ustawisz stałego hasła, PIN zmienia się przy restarcie.

Przycisk **Wyloguj** kończy sesję. Radio obsługuje cztery sesje przeglądarkowe, każda wygasa po 30 minutach bez żądań. Otwarty panel regularnie odświeża stan odbiornika. Restart radia i zmiana hasła kończą wszystkie sesje.

W sekcji **Hasło panelu WWW** wpisz dwa razy nowe hasło (8–63 drukowalne znaki ASCII) i wybierz **Zapisz hasło**. Zaloguj się ponownie. Hasło pozostaje w NVS po restarcie i dotyczy także diagnostyki, dziennika oraz eksportu CSV. Aby wrócić do nowego losowego PIN-u, na radiu wybierz **MENU → System → Wi-Fi / WWW → Usuń hasło → Przywróć**. Profile sieci pozostaną zapisane.

Użyj osobnego hasła do odbiornika. Panel działa po HTTP. Formularz zmiany hasła przesyła je bez szyfrowania, a pamięć NVS przechowuje je w postaci jawnej. Ustawiaj hasło w zaufanej sieci lokalnej i nie wystawiaj radia do internetu.

Strojenie, przełączanie VFO i głośność są nad zakładkami. **Pamięć** obsługuje stacje, **FT** zawiera spoty, mapę i profil, **Radiofonia** grupuje region i RDS, a **System** zawiera zegar, hasło i skróty. Przy otwarciu strony w trybie FT od razu pojawia się historia odbioru.

Panel działa z ESP32 bez zewnętrznego serwera. Dostępne są strojenie w kHz, krok w obie strony, skróty pasmowe, emisja, filtr, VFO, głośność i wyciszenie. Dźwięk jest odtwarzany przez odbiornik. Panel wyświetla poziom sygnału, RDS lub odebrany tekst dekodera. Stan jest odświeżany co 1,5 s. Podczas obsługi menu na radiu, pracy XDR lub skanowania panel działa w trybie podglądu. Konfiguracja Wi-Fi chwilowo wyłącza dostęp przez sieć domową.

Na FM/OIRT rozwiń **Zaawansowany RDS**. Zakładki odpowiadają siedmiu stronom w radiu. Widok **Stacja** pokazuje także teksty RT+, eRT, flagi, godzinę CT i dewiację. PIN programu pochodzi z RDS. Strona AF zawiera częstotliwości w MHz. Następna strona pokazuje widmo MPX obliczane z 512 próbek tunera na żądanie. Ostatnie cztery strony pokazują po osiem liczników grup. Poziom MPX w dBFS nie jest pomiarem dewiacji w kHz.

### Skróty klawiaturowe w przeglądarce

| Klawisze | Działanie |
| --- | --- |
| ← / → | Strojenie o jeden krok |
| ↑ / ↓ | Głośność o 1 dB |
| M / S / V | Wyciszenie, zmiana kroku, przełączenie VFO |
| F | Zaznaczenie częstotliwości w polu kHz. Enter zatwierdza wpis. |
| B / D / W | Przejście do wyboru pasma, emisji lub filtra |
| R | Otwarcie lub zamknięcie widoku RDS |
| `[` / `]` | Poprzednia lub następna strona otwartego widoku RDS |
| ? | Pokazanie lub ukrycie listy skrótów |
| Esc | Opuszczenie pola lub listy wyboru |

Podczas edycji pola i wyboru z listy skróty sterujące są nieaktywne. W trybie podglądu możesz nadal przeglądać dane RDS.

Dziennik znajduje się pod /logbook, eksport pod /downloadCSV, a diagnostyka pod /debug. Panel i jego API wymagają uwierzytelnienia. GET /api/state zwraca stan i token sesji, POST /api/control przyjmuje pola formularza action, value oraz token. Odpowiedź 409 oznacza niedostępne polecenie lub zajęte radio.

## Profile Wi-Fi

1. Wybierz **MENU → System → Wi-Fi / WWW → Konfiguruj**. Na ekranie pojawi się nazwa Deepena-… i jednorazowe ośmiocyfrowe hasło punktu dostępowego.
2. Połącz telefon lub komputer z tą siecią. Otwórz http://192.168.4.1/wifi i wybierz sieć 2,4 GHz z listy albo wpisz SSID ręcznie. Domyślnie używaj DHCP. Każdy profil może mieć własne ustawienia IPv4.
3. **Zapisz bez łączenia** zapisuje profil bez sprawdzania hasła. Możesz wprowadzić kolejne sieci podczas tej samej sesji. Zwykły przycisk połączenia testuje sieć i kończy konfigurację po sukcesie. MODE zamyka portal. Sprawdź, czy Wi-Fi jest aktywne, i zamknij menu.
4. Zapis tego samego SSID aktualizuje profil i przenosi go na początek. **Forget** usuwa profil z listy Deepeny. Przy pięciu wpisach trzeba zwolnić miejsce. Po restarcie pierwszeństwo ma ostatnio zapisany profil. Po utracie połączenia radio zaczyna od ostatnio działającego profilu. Próba trwa do 10 sekund. Po całej rundzie radio czeka 30 sekund.
5. Przy pierwszym uruchomieniu Wi-Fi firmware próbuje zaimportować dotychczasową sieć ze sterownika ESP32. Profile są przechowywane lokalnie w NVS. Stare dane sterownika mogą pozostać we flash. Traktuj kopie pamięci jako poufne.

## Diagnostyka

Użyj zapisanego hasła WWW lub odczytaj PIN panelu w **MENU → System → Wi-Fi / WWW**. PIN różni się od hasła punktu konfiguracji. W tej samej sieci otwórz w przeglądarce adres IP radia z końcówką /debug, np. http://tef.local/debug przy działającym mDNS. Jeśli otworzy się formularz logowania, zaloguj się i wybierz **Diagnostyka** w stopce.

Panel odświeża dane co 2,5 sekundy. **Pause** zatrzymuje widok, **Download report** pobiera aktualny raport. Dostępny jest również /debug/report. Raport zawiera 24 ostatnie zdarzenia z RAM, stan pamięci, przyczynę restartu, czas działania, RSSI, numer profilu, NTP, pasmo, częstotliwość, emisję, sygnał i XDR. Po restarcie historia znika. Po utracie sieci raport będzie dostępny po ponownym połączeniu, być może pod nowym adresem IP.

Panel diagnostyczny jest tylko do odczytu. Korzysta z sesji panelu WWW. Połączenie HTTP nie jest szyfrowane. Korzystaj z zaufanej sieci lokalnej. Nie wystawiaj portu 80 do Internetu. Pozostałe strony PE5PVB zachowują własne zasady dostępu.

## XDR-GTK i FM-DX Webserver

Ustaw adres IP radia i port TCP 7373. Klucz **Klucz XDRGTK** konfiguruje się w portalu **System → Wi-Fi / WWW → Konfiguruj**. Hasło panelu WWW jest osobne. Logowanie XDR wybiera FM i automatyczną szerokość. Wymuszony pomiar baterii co minutę nadal przerywa sesję TCP. Po utracie połączenia klient musi połączyć się ponownie.

Testy zgodności XDR wykorzystują parser z [XDR-GTK 1.2](https://github.com/kkonradpl/xdr-gtk/tree/3d5885bd7f875c4764385b67639e7b05b8e150f7) oraz moduły datahandler i receiver z [FM-DX Webserver 1.4.2](https://github.com/NoobishSVK/fm-dx-webserver/tree/26ca0d2391d272a218c517b6fcf999776d06c672). Test działa lokalnie z GLib, pkg-config, Node i zależnością @barteqcz/rdsparser 0.1.3. Podaj ścieżki do obu repozytoriów w poleceniu `python3 tools/test_clients.py /ścieżka/xdr-gtk /ścieżka/fm-dx-webserver`. Test tworzy przykładowe ramki, sprawdza ich interpretację i izolację wejść USB oraz TCP. Opcjonalny trzeci argument wskazuje zapis odpowiedzi z 88 MHz, PI 34DD. Program pomija interfejs GTK, serwer WWW i sieciowe wyszukiwanie nadajników.

Na poprzednim firmware sprawdzono na DP-666 logowanie TCP i zmianę częstotliwości na 88 MHz. Oba parsery poprawnie odczytały zapis z radia, w tym 58 grup RDS. Po instalacji 2.0.0 trzeba jeszcze powtórzyć test na urządzeniu, sprawdzić USB, skanowanie, zmianę filtrów i ponowne połączenie po pomiarze baterii.

## Budowanie i testy

Z katalogu repozytorium wykonaj poniższe polecenia.

```sh
pio run -e dp666
c++ -std=c++11 -fsanitize=address,undefined tools/test_profiles.cpp -o /tmp/deepena-profiles
/tmp/deepena-profiles
c++ -std=c++11 -fsanitize=address,undefined tools/test_dial.cpp -o /tmp/deepena-dial
/tmp/deepena-dial
c++ -std=c++11 -fsanitize=address,undefined tools/test_stations_clock.cpp -o /tmp/deepena-stations-clock
/tmp/deepena-stations-clock
c++ -std=c++11 -fsanitize=address,undefined tools/test_dsp.cpp -o /tmp/deepena-dsp
/tmp/deepena-dsp
c++ -std=c++11 -fsanitize=address,undefined tools/test_text_dsp.cpp -o /tmp/deepena-text
/tmp/deepena-text
node tools/test_guide.js
for test in resume nr spectrum sweep waterfall iq_probe iq_water iq_dsp audio102; do
  c++ -std=c++14 -fsanitize=address,undefined "tools/test_$test.cpp" -o "/tmp/deepena-$test" && "/tmp/deepena-$test"
done
sh tools/test_ft.sh
node tools/test_dashboard.js
node tools/test_control.js
bash tools/test_flash_mac.sh
```

Plik .pio/build/dp666/firmware.bin zawiera wyłącznie aplikację dla partycji app pod adresem 0x10000. Nie wgrywaj pliku aplikacji pod adres 0x0.

Na fizycznym radiu trzeba jeszcze sprawdzić start z poprzednimi ustawieniami, wygląd i obsługę ekranu, strojenie z przeglądarki i zgodność odczytów, odbiór emisji na LW, MW, KF i VHF, synchronizację PI i zmianę liczników RDS, migrację sieci, przełączanie dwóch punktów dostępowych, zapis po restarcie, PIN, raport przy aktywnym odbiorze, stan baterii oraz połączenia XDRGTK i FM-DX-Webserver.

## Źródła i licencje FT

* [kgoba/ft8_lib](https://github.com/kgoba/ft8_lib/tree/9fec6ca39886edbf96f4f5e71edc76da5074e871/ft8), MIT, included under src/ftx with its license. Local changes limit the synchronization search to complete frames, guard zero variance and invalid messages, remove an unused large decoder and move single-instance LDPC scratch space off the loop stack.
* [Big CTY](https://www.country-files.com/big-cty/), Jim Reisert AD1C, wydanie 24 grudnia 2026. Licencja w docs/DXCC-LICENSE. Generator `python3 tools/dxcc.py bigcty.zip > src/dxcc.inc` łączy cty.csv i cty.dat według numerów ADIF. Zawiera 340 jednostek, 6334 prefiksy oraz 23551 wyjątków. Najpierw sprawdzany jest cały znak, następnie najdłuższy pasujący prefiks. Zakres niemiecki uzupełniono o DI. Baza nie rozstrzyga dat historycznych, znaków haszowanych ani wszystkich nietypowych przypadków pracy przenośnej.
* New firmware code follows the project's GPL-3.0-or-later license.
