# VWCDC_BM83

Emulator zmieniarki CD dla radia Audi Concert. ESP32 wymienia z radiem ramki CDC. Projekt płytki przewiduje moduł Bluetooth Microchip BM83, tor mikrofonowy, wyjścia audio i interfejs CAN.

[**Schemat PDF**](docs/Audi-CDC-BT-HW-0.1-schemat.pdf) · [**Plan PCB i wydruk 1∶1**](docs/Audi-CDC-BT-HW-0.1-PCB-85x70.pdf) · [**BOM**](manufacturing/BOM/Audi-CDC-BT-HW-0.1-BOM.xlsx) · [**GPIO**](docs/GPIO-HW-0.1-0603.csv) · [**Złącza**](docs/Zlacza-HW-0.1-0603.csv)

## Stan projektu

| Część | Wersja | Stan |
|---|---|---|
| [Elektronika](hardware/) | HW 0.1 | KiCad 9, 85 × 70 mm, cztery warstwy, 192 elementy. Rozmieszczenie przed trasowaniem. |
| [Firmware CDC](firmware/src/main.cpp) | FW 1.2 | Obsługa protokołu zmieniarki na ESP32. Integracja z BM83, CAN i zasilaniem płytki pozostaje do wykonania. |
| [Podtrzymanie zasilania](firmware/PowerHold/) i [wyzwalanie OTA](firmware/OTA/) | Próby | Osobny szkic i testy. Detektor OTA rozpoznaje żądanie aktualizacji. Serwer aktualizacji pozostaje do napisania. |

**Płytka nie jest gotowa do produkcji.** Zostało 440 połączeń do poprowadzenia, wylewki i weryfikacja mechaniczna. [Raporty ERC i DRC](docs/checks/) dotyczą etapu rozmieszczenia. [Pliki BOM i SMT](manufacturing/BOM/) służą do planowania montażu.

## Otwieranie projektu

Pobierz całe repozytorium i otwórz [hardware/audi-cdc-bt.kicad_pro](hardware/audi-cdc-bt.kicad_pro) w KiCadzie 9. Zachowaj podkatalogi bibliotek. [Opis sprzętu](hardware/README.md) zawiera ustawienia zworek, procedury serwisowe i zmiany w wiązce. W rewizji HW 0.1 sygnał TEL-MUTE jest na X1.15.

## Budowanie firmware

W PlatformIO otwórz katalog `firmware/` lub główny katalog repozytorium. Obie konfiguracje korzystają z [tych samych ustawień](firmware/platformio.ini).

```sh
pio run -e az-delivery-devkit-v4
```

Kod CDC 1.2 korzysta ze sterownika `driver/rmt.h`. Dlatego konfiguracja przypina platformę `espressif32@6.12.0`. Przed przejściem na Arduino-ESP32 4 trzeba dostosować odbiór ramek RMT.

Profil AZ-Delivery zakłada 4 MB flash. W projekcie PCB przewidziano ESP32-WROOM-32E-N8 z 8 MB. Przed integracją OTA trzeba dobrać układ partycji. Przed uruchomieniem programu na własnej PCB trzeba dostosować konfigurację SPI, sterowanie BM83 i podtrzymanie zasilania. W szczególności sprawdź GPIO19 (BM_RESET) i GPIO5 (SEL_CDC_N) używane przez projekt sprzętu. [Pomiary CDC](docs/measurements/) zapisano w formacie sesji sigrok.

### Testy na komputerze

W katalogu głównym repozytorium uruchom oba testy kompilatorem zgodnym z C++11.

```sh
cd firmware
g++ -std=c++11 -Wall -Wextra -Werror test.cpp -o test_timer
./test_timer
g++ -std=c++11 -Wall -Wextra -Werror OTA/test_trigger.cpp -o OTA/test_trigger
./OTA/test_trigger
```

## Pochodzenie i licencja

Firmware rozwija projekt [VWCDC Daniela Kerna](https://github.com/NullString1/VWCDC). Adaptację dla tego repozytorium prowadzi [wrobel111](https://github.com/wrobel111). Wcześniejsze implementacje protokołu obejmują [vwcdavr](https://github.com/tomaskovacik/vwcdavr) i [VAG CDC Faker](https://schuett.io/2013/09/avr-raspberry-pi-vw-beta-vag-cdc-faker/).

[Licencja projektu GPL-3.0](LICENSE) · [Licencja bibliotek KiCad](hardware/Lib9/LICENSE.txt) · [Zgłoszenia](https://github.com/wrobel111/VWCDC_BM83/issues)
