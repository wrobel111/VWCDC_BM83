# Audi CDC BT HW 0.1

**27.12.2026 • KiCad 9.0.2 • prototyp do weryfikacji**

HW 0.1 to nowe oznaczenie rewizji 3.9.3 w wariancie 85 × 70 mm. Schemat elektryczny, rozmieszczenie elementów i dobór części pozostały bez zmian. Firmware CDC ma osobną numerację i pozostaje w wersji 1.2.

W KiCadzie 9 otwórz [audi-cdc-bt.kicad_pro](audi-cdc-bt.kicad_pro) z katalogu `hardware/`. Zachowaj strukturę podkatalogów. Schemat obejmuje indeks i osiem arkuszy funkcjonalnych A3.

## Wariant dla KiCada 9

Poprawiono zapis symbolu D16 (BAV99) w arkuszu złączy i w bibliotece symboli oraz przekonwertowano PCB i obudowy do formatu wersji 9. Nie zmieniono rewizji elektrycznej. Eksport KiCada 9.0.2 zachowuje wszystkie 192 elementy, 188 sieci i 622 przypisania pinów wersji HW 0.1. Porównano też pozycje, orientację, 656 pól, trzy strefy zakazu oraz obrys płytki.

W tym projekcie tabela `fp-lib-table` kieruje używane nazwy bibliotek do lokalnych podzbiorów. Katalog `Lib9` zawiera 29 obudów, a `AudiCDC.pretty` kolejne cztery. Biblioteki globalne pozostają bez zmian. Modele 3D są opcjonalne i nie wchodzą w skład paczki. Po ewentualnej zmianie liczby warstw sprawdź zasięg stref zakazu U3 i U13.

Źródłem standardowych obudów i bazy U3 są [biblioteki KiCad](https://gitlab.com/kicad/libraries/kicad-footprints) autorstwa KiCad Community. Kopie dostosowano do KiCada 9, usunięto powtórzone oznaczenia i dostosowano strefy modułów do czterech warstw. Obowiązuje licencja CC BY-SA 4.0 z wyjątkiem KiCad opisanym w `Lib9/LICENSE.txt`.

## Wariant PCB 85 × 70 mm • 26.12.2026

Zachowano schemat, obudowy, obrót elementów, przypisania sieci, reguły projektu, BOM i oprogramowanie. Nowe rozmieszczenie ma 5950 mm² powierzchni laminatu zamiast 9000 mm². Obrys zmniejszono o 15 mm na szerokość i 20 mm na wysokość. Pozostawiono cztery warstwy i montaż od góry.

- Z 182 obudów usunięto powtórzony tekst odwołujący się do oznaczenia elementu. Każda z 192 pozycji ma jedno widoczne oznaczenie. Dla J1, J2, J4 oraz JP6–JP8 jest ono na F.Silkscreen. Pozostałe 186 opisów jest na F.Fab. Przy ponownym wczytaniu obudów ze standardowych bibliotek sprawdź, czy pola tekstowe nie wróciły.
- Anteny wystają poza górę laminatu. Uwzględnij ok. 10 mm dodatkowej wysokości dla modułów oraz zapas na obudowę, przewody, zatrzaski i dostęp serwisowy. Przed trasowaniem sprawdź dopasowanie mechaniczne. Wydruk 1 do 1 jest na stronie 2 planu.
- Współrzędne punktów odniesienia X1 i X2 względem lewego górnego rogu to (52,0 mm, 60,4 mm) i (14,0 mm, 60,4 mm). Utrzymano 38 mm między osiami padów nr 1. JP6–JP8 pozostają w jednym rzędzie. Granica domen na rysunku jest przy x = 42 mm.
- DRC sprawdza rozmieszczenie przy oryginalnych regułach projektu. Nie potwierdza jeszcze możliwości poprowadzenia wszystkich ścieżek. Zostało 440 połączeń, następnie wylewki i końcowa weryfikacja. Płytka nie jest gotowa do produkcji.

## Zmiany od 3.9.2

- Usunięto J3 i pięć zwór mechanicznych. JP7 BAT łączy wyjście U12 z BAT_IN układu U13. JP8 ISO EN zwiera EN2 układu U10 z AGND_ISO. R79 ma 10 kΩ, 0603, C25804. Ta zmiana dodaje jeden element SMT bez nowego kodu.
- **Po montażu zewrzyj JP7 cyną.** JP6 i JP8 pozostaw otwarte do normalnej pracy. Wszystkie trzy pola na surowym laminacie są otwarte, bez mostka miedzianego i bez pasty.
- Zasilony U10 przy zwartej JP8 zwalnia linie RX_BM, MFB i sterowanie resetem przez Q4. Przewody powrotne TX_BM i TX_IND pozostają połączone. Zachowano R70 i R76. Wyłączenie EN2 nie chroni wejść niezasilonych izolatorów.
- J2 ma cztery pola SMD 3,1 × 1,7 mm co 2,54 mm na wierzchu płytki, bez otworów i pasty. Od anten w dół są kolejno 4 AGND_ISO, 3 D+, 2 D− i 1 +5 V. Numeracja odpowiada 3.9.2. D13 i C64 pozostały na miejscu. Przewód wymaga odciążenia mechanicznego.
- Zachowano J1 i J4 po trzy piny, SW1–SW3, X1, X2 i przypisania GPIO. JP2 pozostaje w pozycji 1–2. R47 i R56 pozostają 0 Ω, UNI-ROYAL 0603WAF0000T5E, C21189. Oba warianty toru mikrofonowego zachowano razem z R61 i C61. Domyślne ustawienie OEM to JP3 zwarta, JP4 na 1–2, JP5 otwarta. Dla elektretu otwórz JP3, ustaw JP4 na 2–3 i zamknij JP5. Nie zwieraj jednocześnie JP3 i JP5.

## Ustawienia BM83

| Tryb | JP6 TEST | JP7 BAT | JP8 ISO EN | Interfejs |
|---|---|---|---|---|
| Praca | otwarta | zwarta cyną | otwarta | ESP32 przez izolatory |
| USB DFU | otwarta | otwarta | zwarta | J2 do PC, isUpdate USB HID |
| UART Test | zwarta | otwarta | zwarta | J4 do adaptera 3,3 V, zasilanie ADAP_IN przez J2, SW3, isUpdate COM |

1. Ustaw zworki wyłącznie po odłączeniu wszystkich źródeł zasilania i przewodów serwisowych. Do prób użyj zasilacza na stole. Sprawdź omomierzem brak zwarcia JP7 przed podaniem napięcia na J2.
2. Utrzymuj 12 V na X1.16 i aktywne ACC na X1.14 względem X1.8. Potwierdź +3V3_BT oraz +5V_ISO względem AGND_ISO i niski stan U10.10. Nie uruchamiaj BM83 z samego USB przy wyłączonej płytce.
3. Dla USB podłącz J2 do komputera. Dla UART podaj 5 V na J2.1 względem J2.4, podłącz adapter do J4, po czym naciśnij i zwolnij SW3. Nie kieruj 5 V na J4 ani na BAT_IN. USB HID wymaga zgodnego firmware w module.
4. Odłącz adapter UART, następnie USB i zasilanie J2 przed wyłączeniem 12 V i ACC. Przywróć ustawienia pracy z radiem przy wyłączonym zasilaniu. Na prototypie sprawdź start z ADAP_IN, zachowanie MFB, RST_N oraz stan TX_IND. Sprawdź kolejność zasilania i wyłączania oscyloskopem.

## ESP32 i OTA

Po wybraniu CDC przewidziano sekwencję CD6 → CD1 → CD6 → CD1 → CD6 w ciągu 5 s. Serwisowo przytrzymaj SW2 przez 5 s po starcie aplikacji. Zworki BM83 pozostają w pozycji pracy. Detektor i warunki integracji znajdują się w [firmware/OTA](../firmware/OTA/). Połączenie tego modułu z aplikacją CDC i obsługa aktualizacji pozostają do wykonania. Szkic PowerHold służy wyłącznie do oddzielnych prób zasilania.

## Złącza UART w wersji HW 0.1

J1 i J4 to pionowe listwy 1×3 o rastrze 2,54 mm. Patrząc od strony elementów, z antenami u góry, pin 1 jest na górze i ma kwadratowe pole. Użyj trzech sąsiednich styków adaptera GZU V2.2 lub HW-597 i przewodu 1 do 1. Kierunki RX i TX na laminacie opisują płytkę.

| Adapter | Pin PCB | J1 po lewej | J4 po prawej |
|---|---|---|---|
| TXD | 1 RX | PROG_RX, GPIO3 | RX_BM, U13.29 |
| RXD | 2 TX | PROG_TX, GPIO1 | TX_BM, U13.30 |
| GND | 3 G | GND | AGND_ISO |

- Zostaw 5V, VCC i 3V3 adaptera poza przewodem. Sprawdź poziom TXD względem GND w spoczynku przed podłączeniem. Oczekiwane jest ok. 3,3 V. Przy 5 V nie podłączaj.
- Zasil płytkę osobno. Na J1 nie ma już +3V3, EN ani IO0. Przy programowaniu ESP32 utrzymaj aktywne zasilanie przez cały reset i zapis. Przytrzymaj BOOT (SW2), naciśnij i zwolnij RESET (SW1), następnie zwolnij BOOT.
- J4.3 to AGND_ISO. Połączenie TX_IND z U11.11 pozostaje stałe. Przed serwisem BM83 zastosuj ustawienia z tabeli powyżej.
- Podłączaj jeden port naraz. Wspólna masa USB komputera może połączyć GND i AGND_ISO przy równoczesnym podłączeniu J1 oraz J2 lub J4.

## Zmiana wiązki względem 3.9

Po odłączeniu zasilania przenieś kontakt TEL-MUTE z pozycji 11 do wolnej pozycji 15 we wtyku X1. Styk 11 pozostaw pusty. Nie mostkuj obu pinów. Posługuj się numerami gniazd na obudowie wtyku. Rysunek PCB przedstawia widok od góry płytki. Przed podłączeniem sprawdź ciągłość przewodu do wejścia wyciszenia radia i upewnij się, że nie ma zwarcia z sąsiednimi stykami 14 (IGN) i 16 (+12 V).

| Styk | 3.9 | HW 0.1 |
|---|---|---|
| X1.7 | NC | NC |
| X1.11 | RADIO_TEL_MUTE | NC |
| X1.15 | NC | RADIO_TEL_MUTE |

U3 GPIO27, Q3, D10 i polaryzacja sterowania pozostają bez zmian. Przesunięto D10 w pobliże X1.15. Przy wiązce z wersji 3.3 sprawdź szczególnie X1.15, na którym dawniej był REM-C. Przenieś ten sygnał na X2.4 zgodnie z opisem na końcu.

### Sprawdzenie przejścia do Q3

W wariancie 85 × 70 mm D10 leży obok X1.15. Sprawdź trasę do Q3 i krótki powrót D10.2 do GND przy trasowaniu. Wyniki prób z poprzednim rozmieszczeniem nie dotyczą tego obrysu.

## Co zawiera projekt

| Plik | Zakres |
|---|---|
| [audi-cdc-bt.kicad_sch](audi-cdc-bt.kicad_sch) | Schemat główny z ośmioma arkuszami funkcjonalnymi |
| [audi-cdc-bt.kicad_pcb](audi-cdc-bt.kicad_pcb) | Edytowalne rozmieszczenie wszystkich 192 pozycji z przypisanymi sieciami. Brak tras i wylewek |
| [Audi-CDC-BT-HW-0.1-schemat.pdf](../docs/Audi-CDC-BT-HW-0.1-schemat.pdf) | Wydruk schematu |
| [Audi-CDC-BT-HW-0.1-PCB-85x70.pdf](../docs/Audi-CDC-BT-HW-0.1-PCB-85x70.pdf) | Mapa, założenia mechaniczne i wydruk pól 1 do 1 oraz skrót serwisu i OTA na stronie 3 |
| [Audi-CDC-BT-HW-0.1-BOM.xlsx](../manufacturing/BOM/Audi-CDC-BT-HW-0.1-BOM.xlsx) | Zestawienie SMT z linkami do katalogu, pozostałe pozycje i pełny wykaz |
| [BOM-HW-0.1-0603.csv](../manufacturing/BOM/BOM-HW-0.1-0603.csv) | Wszystkie oznaczenia, wartości, kody i sposób montażu |
| [JLCPCB-HW-0.1-SMT.csv](../manufacturing/BOM/JLCPCB-HW-0.1-SMT.csv) | 48 kodów dla JLCPCB, 165 elementów na płytkę |
| [Poza-JLCPCB-HW-0.1.csv](../manufacturing/BOM/Poza-JLCPCB-HW-0.1.csv) | Montaż własny, C51, DNP, pola i zworki |
| [GPIO-HW-0.1-0603.csv](../docs/GPIO-HW-0.1-0603.csv), [Zlacza-HW-0.1-0603.csv](../docs/Zlacza-HW-0.1-0603.csv) | GPIO bez zmian. Nowe pola J2 i usunięcie złącza J3 względem 3.9.2 |
| [Kontrola-sieci-HW-0.1.csv](../docs/checks/Kontrola-sieci-HW-0.1.csv) | Wyniki porównania pinów każdej sieci z przewidzianymi zmianami względem 3.9.2 |
| [ERC-HW-0.1.txt](../docs/checks/ERC-HW-0.1.txt), [DRC-rozmieszczenie-HW-0.1.json](../docs/checks/DRC-rozmieszczenie-HW-0.1.json) | Wyniki KiCad, w tym wykaz pozostałych połączeń |
| [firmware](../firmware/) | Test podtrzymania zasilania i detektor żądań OTA z testami. Zasady integracji opisano w [instrukcji OTA](../firmware/OTA/README.md) |

## Rozwiązania zachowane z 3.9

- U4 SN74AHCT541PWR w TSSOP-20 zastępuje dwa bufory. U6 i C17 usunięto. U4F zawiera zasilanie i ma C14 przy pinie 20. U4G pokazuje wspólne sterowanie oraz wolne kanały. Piny 1, 19, 7, 8, 9 i 10 do GND. Wyjścia 11–13 bez połączenia. U5, U7 i U8 pozostają.
- U10 i U11 to ISO7241CDWR, EN1 obu układów oraz EN2 układu U11 są połączone z lokalnymi szynami. EN2 układu U10 ma podciągnięcie przez R79 i zworkę JP8 do AGND_ISO. U10 pracuje między +3V3 i +3V3_BT, U11 między +3V3 i +5V_ISO.
- U12 to AP2112K-3.3TRG1 jak U2. Usunięto C34, pin 4 NC. U12 zachowuje osobną masę AGND_ISO. C35 ma 10 µF.
- U1 ma R4 = 47 kΩ i R5 = 10 kΩ równolegle z R77 = 18 kΩ. Przy VREF = 0,6 V wyjście wynosi nominalnie 4,987 V. R77 jest nową pozycją przy U1. Nie należy do obwodu REM-C z dawnych wersji.
- U9 LM317LBDR2G ma R29 = 200 Ω równolegle z R78 = 2,2 kΩ od OUT do ADJ. R30 = 1 kΩ od ADJ do AGND_ISO. Przy 1,25 V i 50 µA wychodzi około 8,118 V. R51 i R71 pozostają w wykonaniu 0,25 W.
- L1 Sunltech SLO0630H6R8MTT, 6,8 µH. Własny footprint z dwoma polami 1,95 × 3,00 mm i odstępem 3,60 mm. FB1 Sunlord GZ2012D601TF, 600 Ω przy 100 MHz, 0805.
- D5–D10 to jednokierunkowe CBI ESD3Z6V0 w SOD-323. Pin 1 na sygnale, 2 do GND. D2 pozostaje SMBJ24CA, D11 PESD1CAN. D13 USBLC6-2SC6 ma D− na 1 i 6, D+ na 3 i 4, AGND_ISO na 2 i USB_VBUS na 5. Pary padów o tej samej nazwie sieci prowadź przelotowo od J2 do U13.
- Pozostają ESP32-WROOM-32E-N8, Q2–Q6 BSS138, U8 TJA1055T z zapasu oraz uproszczone wejście REM-C z U7, bez Q7.

| Kanał U4 | Wejście → wyjście | Funkcja |
|---|---|---|
| A | 2 → 18 | Zegar CDC przez R13 |
| B | 3 → 17 | Dane CDC przez R14 |
| C | 4 → 16 | CAN STB |
| D | 5 → 15 | CAN EN |
| E | 6 → 14 | TWAI TX do TXD transceivera |

## Kondensatory

Wartości zakupowe z napięciem znamionowym są w BOM. Oznaczenie na schemacie może pokazywać samą pojemność lub minimalne napięcie. Wszystkie montowane MLCC klasy II są X7R. Zachowano kondensatory C0G i folię w torze mikrofonowym.

| Oznaczenia | Dobór |
|---|---|
| C9, C11, C35, C47, C54, C57, C63 | 10 µF, 6,3 V X7R 0603, C3039698 |
| C3, C26, C27, C28, C29, C44–C46 | 10 µF, 50 V X7R 1206, C89632. C26 powiększono z 0603 |
| C6, C7 | 22 µF, 10 V X7R 1206, C87996 |
| C25 | 1 µF, 50 V X7R 0603 zamiast 330 nF, C90540 |
| C24, C58 | 4,7 µF, 16 V X7R 0603, C389010 |
| C39, C42, C53 | 330 pF, 330 pF i 150 pF, C0G |
| C1, C49 | 47 µF, 35 V, ten sam elektrolit C2163644 |
| C51 | 100 nF MKS, przewidziano 1210. Wymaga konkretnego modelu i sprawdzenia wymiarów |

## PCB i montaż

Wymiary 85 × 70 mm i cztery warstwy to propozycja przed ustaleniem obudowy. Wszystkie elementy umieszczono od góry. Umowne rozdzielenie mas na warstwie rysunkowej wyznacza oś między stroną cyfrową i audio. Nie stanowi fizycznego wycięcia ani deklaracji izolacji bezpieczeństwa. TEL-MUTE na X1.15 znajduje się po stronie cyfrowej przy D10. Nie rozciągaj wspólnych pól miedzi pod barierą. Sprawdź przebieg obu powrotów przy X1, szczególnie R47 i R46.

Anteny wystają poza laminat o ok. 6,3 mm i 9,7 mm. Pozostaw miejsce na wolną przestrzeń wokół anten. Zachowano strefy zabronione modułów. Dla U3 użyto lokalnej kopii RF_Module ESP32-WROOM-32D z przesuniętym znacznikiem pinu 1. Geometria pól pozostała taka sama. Minimalny otwór projektu 0,20 mm odpowiada otworom termicznym pola 39. Przed zamówieniem potwierdź technologię otworów i montaż pól spodnich obu modułów. Nominały umieszczono w BOM, oznaczenia PCB na F.Fab. Złącza serwisowe i JP6–JP8 mają nadruk. Mocowanie, obudowa i pozostałe opisy produkcyjne pozostają do ustalenia.

Do wyceny Economic PCBA służy wyłącznie CSV SMT. Klasy 21 Basic i 27 Extended wynikają z dotychczasowego audytu. Nie jest to rezerwacja części ani wycena. Na każdą płytkę poza tym wykazem pozostaje 12 elementów montowanych samodzielnie oraz wymagany C51. Nie zamawiaj U8 ponownie. C48 i R50 nie obsadzać. Zworki i punkty pomiarowe to pola PCB. Wyklucz z danych montażowych i szablonu pasty odpowiednie pozycje montowane osobno. Przed produkcją zweryfikuj dopasowanie kodów, rotacje i dopuszczenie do Economic PCBA w konfiguratorze.

## Wynik kontroli i dalsze próby

- ERC w KiCadzie 9.0.2 na ustawieniach projektu dał 0 błędów i 0 ostrzeżeń. Porównano 188 sieci i 622 piny z oczekiwaną listą zmian względem 3.9.2. U3 zachowuje przypisanie GPIO.
- Kontrola PCB wykazała 0 rozbieżności względem schematu i 0 pozostałych naruszeń geometrii na tym etapie. Do poprowadzenia pozostaje 440 połączeń według DRC. Nie generowano plików produkcyjnych ani CPL.
- Przed trasowaniem sprawdź obudowę, punkty mocowania i kierunek wtyków. Przy doborze stosu warstw ustal geometrię pary USB. Zapewnij krótkie powroty przy U1 i chłodzenie U17. Po trasowaniu powtórz DRC i kontrolę produkcyjną.
- Na prototypie sprawdź pobór prądu z PS1, napięcie przed U9, temperatury U9, U12 i U17 oraz minimum 3,2 V na C63 w pracy. Sprawdź wyjścia izolatorów przy braku jednej szyny, stany CAN przy resecie, napięcie X2.3, tętnienia i rozruch przy obciążeniu Wi-Fi. Zweryfikuj napięcia na MLCC 6,3 V również w trybie serwisowym. Sprawdź odporność wejścia zasilania na przepięcia przed pracą w samochodzie.
- Zachowaj obsługę PWR_HOLD w czasie OTA. Na czas resetu GPIO12 zwalnia podtrzymanie. Sprawdź zachowanie po zaniku ACC oraz ponownym włączeniu. Szkic PowerHold służy do prób tego obwodu.

**Wiązka starszych wersji.** X2.4 jest wyjściem REMC_OUT. Przy wiązce z wersji 3.3 odłącz dawną masę X2.4 przed podłączeniem. X2.3 jest wejściem, X1.7 i X1.11 są wolne. Masa zasilania jest na X1.8. Sprawdź ciągłość przy odłączonym zasilaniu. Serwis BM83 wykonuj na stole z podtrzymanym zasilaniem 12 V oraz ACC.

## Dokumentacja

- [Microchip BM83 EVB, rozdział 5](https://www.microchip.com/content/dam/mchp/documents/WSG/ProductDocuments/UserGuides/BM83-Bluetooth-Audio-Development-Board-User-Guide-DS50002902B.pdf), [Espressif OTA](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/ota.html)

- [TI SN74AHCT541](https://www.ti.com/lit/ds/symlink/sn74ahct541.pdf), [ISO7241C](https://www.ti.com/lit/ds/symlink/iso7241c.pdf), [LMR51430](https://www.ti.com/lit/ds/symlink/lmr51430.pdf)
- [Diodes AP2112](https://www.diodes.com/assets/Datasheets/AP2112.pdf), [onsemi LM317L](https://www.onsemi.com/pdf/datasheet/lm317l-d.pdf), [ST USBLC6-2](https://www.st.com/resource/en/datasheet/usblc6-2.pdf)
- [Sunltech SLO0630H Rev.03, strona 1](https://jlcpcb.com/api/file/downloadByFileSystemAccessId/8588886483486838784)
- [Microchip BM83](https://onlinedocs.microchip.com/oxy/GUID-414904F5-364E-4377-B959-9226AD29D6A9-en-US-8/GUID-495EA464-310A-41EC-A892-5E46727B10FC.html), [Espressif ESP32-WROOM-32E](https://documentation.espressif.com/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.pdf)
- [Możliwości produkcyjne JLCPCB](https://jlcpcb.com/capabilities/Capab)

Baza projektu wrobel111 na GPL-3.0 według metryki v2. Elementy bibliotek KiCad i pochodne zachowują zasady [licencji bibliotek KiCad](https://www.kicad.org/libraries/license/).
