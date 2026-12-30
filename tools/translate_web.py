"""Generate the English flash page without allocating a second page on ESP32 RAM."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1] / 'src'
pairs = """Zakres I/Q|I/Q span
Wodospad I/Q|I/Q waterfall
Wyłącz wodospad|Turn waterfall off
Włącz wodospad I/Q|Turn I/Q waterfall on
USB / LSB · 256 odczytów I²C. DSP V102 · 152 par w USB, LSB lub SAM. Czasy DSP są nominalne. AUTO do 17 kHz. FIR podaje granicę pasma audio. FIR FAIL oznacza powrót do zwykłego filtra.|USB / LSB · 256 I²C reads. V102 DSP · 152 pairs in USB, LSB or SAM. DSP timestamps are nominal. AUTO up to 17 kHz. FIR shows the audio cutoff. FIR FAIL restores the normal IF.
Pobierz CSV|Download CSV
Brak połączenia Wi-Fi|Wi-Fi offline
Niepełne dane EiBi|Incomplete EiBi data
Niepełne dane Aoki|Incomplete Aoki data
Błąd zmiany nazwy pliku|Could not rename the file
Błąd łączenia danych|Could not merge data
Odbiornik|Receiver
Łączenie…|Connecting…
Wyloguj|Sign out
Krok w dół|Step down
Krok w górę|Step up
Zmień krok|Change step
Krok|Step
kHz, np. 14074|kHz, e.g. 14074
Częstotliwość w kHz|Frequency in kHz
Dostrój|Tune
Pasmo|Band
Emisja|Mode
Filtr|Filter
Skróty pasmowe|Band shortcuts
Głośność radia|Radio volume
Wycisz|Mute
Panele odbiornika|Receiver panels
Pamięć|Memory
Radiofonia|Broadcast
Pamięć stacji|Station memory
Nazwa · do 8 bajtów UTF-8|Name · up to 8 UTF-8 bytes
Automatycznie z PS|Use PS automatically
Zapisz odbieraną stację|Save current station
Pasmo · MHz · emisja · nazwa|Band · MHz · mode · name
Przywołaj|Recall
Zmień nazwę|Rename
Zastąp bieżącą|Replace with current
Usuń|Delete
Odbiór FT8 / FT4 / FT2|FT8 / FT4 / FT2 reception
Mapa stacji|Station map
Mój lokator|My grid
Przeciągnij mapę lub kliknij nowy środek. Kółko przybliża pod kursorem.|Drag the map or click to recenter. Scroll to zoom at the pointer.
Moja stacja i PSK Reporter|My station and PSK Reporter
Lokator wystarczy do obliczenia odległości i azymutu.|Only the grid is needed to calculate distance and bearing.
Znak|Call sign
Lokator|Grid
Wyślij nowe spoty, mój znak i lokator do PSK Reporter|Send new spots, my call sign and grid to PSK Reporter
Zapisz|Save
Aktualizuj EiBi + Aoki|Update EiBi + Aoki
Radio pobiera oba rozkłady przez Wi-Fi. Aktualizacja zastępuje obecną listę. Nie wyłączaj radia podczas zapisu.|The radio downloads both schedules over Wi-Fi and replaces the current list. Keep the radio on while saving.
Rozkład EiBi + Aoki · nadajniki LW/MW|EiBi + Aoki schedule · LW/MW transmitters
Użyj częstotliwości radia|Use radio frequency
Teraz UTC|Now (UTC)
Wyczyść filtry|Clear filters
Otwórz rozkład, by pobrać dane z odbiornika.|Open the schedule to load data from the radio.
Nadawca lub obiekt|Broadcaster or site
Język lub kod EiBi|Language or EiBi code
Częstotliwość|Frequency
Wszystkie|All
Godzina UTC|UTC time
Data UTC|UTC date
Dzień UTC|UTC day
Dowolny|Any
Poniedziałek|Monday
Wtorek|Tuesday
Środa|Wednesday
Czwartek|Thursday
Piątek|Friday
Sobota|Saturday
Niedziela|Sunday
Źródło|Source
Obiekty LW/MW|LW/MW sites
Poprzednie|Previous
Następne|Next
Wykaz obiektów bez godzin emisji zniknie po ustawieniu filtrów czasu. Dane z tabel aktywnych nadajników, autorzy Wikipedii|Time filters hide sites without a schedule. Active transmitter data by Wikipedia contributors
Wybierz FM/OIRT, aby wyświetlić dane RDS.|Select FM/OIRT to view RDS data.
Zaawansowany RDS|Advanced RDS
Strony RDS|RDS pages
Stacja|Station
Widmo MPX od 0 do 75 kHz, skala od −70 do 0 dBFS|MPX spectrum from 0 to 75 kHz, scale from −70 to 0 dBFS
Ustawienia zegara|Clock settings
Strefa standardowa|Standard time zone
Czas letni|Daylight saving time
Czas nadawany w RDS|Time carried by RDS
Synchronizuj z następną ramką CT|Sync with next CT frame
Hasło panelu WWW|Web panel password
HTTP nie szyfruje formularza. Użyj zaufanej sieci i osobnego hasła do radia. Reset w MENU → System → Wi-Fi / WWW.|HTTP does not encrypt this form. Use a trusted network and a unique password. Reset under MENU → System → Wi-Fi / WWW.
Nowe hasło (8–63 znaki ASCII)|New password (8–63 ASCII characters)
Powtórz hasło|Repeat password
Zapisz hasło|Save password
Skróty klawiszowe|Keyboard shortcuts
strojenie|tuning
głośność|volume
wyciszenie|mute
częstotliwość|frequency
 krok ·| step ·
 pasmo ·| band ·
 emisja ·| mode ·
 filtr<br>| filter<br>
strony RDS|RDS pages
pomoc|help
wyjście z pola|leave field
Dziennik|Logbook
Diagnostyka|Diagnostics
Synchronizacja|Synchronized
Brak synchronizacji|No sync
Długi PS|Long PS
Flagi|Flags
PIN programu|Programme PIN
Znak stacji|Station call sign
'Stan'|'State'
Dewiacja / odniesienie|Deviation / reference
Deemfaza|De-emphasis
Częstotliwości AF w MHz|AF frequencies in MHz
Brak częstotliwości AF|No AF frequencies
Brak próbek MPX|No MPX samples
Oczekiwanie na próbki…|Waiting for samples…
Wyłączony|Off
Europa|Europe
Przesunięcie z RDS|RDS offset
Lokalny (błędna ramka CT)|Local (incorrect CT frame)
Stałe hasło jest aktywne.|Saved password active.
Logowanie kodem PIN z radia.|Sign in with the PIN on your radio.
Zapisano|Saved
Sprawdź znak i lokator|Check your call sign and grid
Oczekiwanie na tekst…|Waiting for text…
Wybierz FT8, FT4 lub FT2 w polu Emisja|Select FT8, FT4 or FT2 under Mode
SNR i DT szacowane|Estimated SNR and DT
napięcie rośnie|voltage rising
ostatni odczyt|last reading
pomiar|reading
s temu|s ago
Brak pomiaru baterii|No battery reading
TEF offline · sprawdź baterię|TEF offline · check battery
Tylko podgląd|Read only
Połączono|Connected
Dostrój LW/MW/KF|Tune to LW/MW/SW
Użyj |Use 
wył.|off
Wył.|Off
Włącz dźwięk|Unmute
Wybierz pasmo|Select a band
Sprawdź zakres, aktywne pasma i tryb odbiornika.|Check frequency range, enabled bands and receiver mode.
Brak połączenia|Disconnected
Nazwa stacji (do 8 bajtów UTF-8)|Station name (up to 8 UTF-8 bytes)
Nazwa przekracza 8 bajtów.|Name exceeds 8 bytes.
Usunąć |Delete 
Zastąpić |Replace 
Gotowe|Done
Nie udało się. Sprawdź listę i stan radia.|Failed. Check the list and radio status.
Wpisz dwukrotnie takie samo hasło ASCII (8–63 znaki).|Enter the same ASCII password twice (8–63 characters).
Zapisano. Zaloguj się ponownie jako deepena.|Saved. Sign in again as deepena.
Nie zapisano hasła.|Password not saved.
'Pn','Wt','Śr','Cz','Pt','So','Nd'|'Mon','Tue','Wed','Thu','Fri','Sat','Sun'
Niepoprawny tekst w rozkładzie|Invalid schedule text
Niepoprawny rozkład|Invalid schedule
wyników · strona|results · page
wybierz stację, aby dostroić AM|select a station to tune in AM
codziennie|daily
Odczytuję rozkład…|Loading schedule…
 audycji| broadcasts
Wybierz Aktualizuj EiBi + Aoki|Select Update EiBi + Aoki
 obiektów LW/MW| LW/MW sites
Odśwież oba rozkłady, aby uwzględnić wyjątki dat.|Refresh both schedules to include date exceptions.
Błąd odczytu. Wczytaj dane ponownie.|Read failed. Reload the data.
Wyjdź z FT i wróć na ekran główny odbiornika.|Exit FT and return to the radio home screen.
Łączenie z EiBi i Aoki…|Connecting to EiBi and Aoki…
Sprawdź połączenie i odśwież stronę.|Check your connection and reload the page.
Zsynchronizuj zegar przez NTP lub RDS.|Sync the clock via NTP or RDS.
Nie udało się połączyć z Aoki. Sprawdź datę i UTC.|Cannot connect to Aoki. Check the date and UTC.
Za mało wolnej pamięci RAM.|Not enough free RAM.
Za mało miejsca w pamięci radia.|Not enough storage on the radio.
Niepełna odpowiedź radia.|Incomplete reply from radio.
Zapisano oba rozkłady.|Both schedules saved.
Błąd aktualizacji|Update failed"""
translations=dict(line.split('|',1) for line in pairs.splitlines())
translations.update({'lang="pl"':'lang="en"', '/?lang=en">English':'/?lang=pl">Polski','controlPage[]':'controlPageEN[]'})
pattern=re.compile('|'.join(map(re.escape,sorted(translations,key=len,reverse=True))))
page=pattern.sub(lambda m:translations[m[0]],(root/'control_page.h').read_text())
(root/'control_en.h').write_text('// Generated by tools/translate_web.py\n'+page)
