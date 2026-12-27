# ESP32 • aktywacja trybu OTA w HW 0.1

## Zakres

OtaTrigger.h to niezależny moduł C++11 przekazujący jednorazowe żądanie uruchomienia trybu serwisowego. Detektor działa niezależnie od [programu CDC](../src/main.cpp). Obsługa instalowania aktualizacji pozostaje do napisania. Testy wykonano na komputerze. Integracja z radiem Concert i próby z ESP32 pozostają do wykonania.

## Wywołania

- Utwórz jedną instancję OtaTrigger w zadaniu aplikacji. Przekazuj czas w milisekundach jako uint32_t. Przetwarzaj zdarzenia w kolejności ich wystąpienia w jednym zadaniu.
- Po wybraniu CDC wywołuj selectDisc(now, number) wyłącznie dla nowego naciśnięcia przycisku wyboru płyty. Przekazuj 1–6, po usunięciu powtórzeń protokołu. Nie przekazuj ramek statusu ani automatycznych zmian płyty. Po wyjściu z CDC, innej komendzie użytkownika lub utracie sesji wywołaj cancelRadio(). Detektor zwraca Request::Radio po CD6 → CD1 → CD6 → CD1 → CD6, gdy od pierwszego do ostatniego naciśnięcia upłynęło najwyżej 5000 ms. Zweryfikuj w logach, czy Concert wysyła wszystkie pięć komend.
- Po normalnym uruchomieniu programu ustaw GPIO0 jako wejście. Co około 10 ms wywołuj pollButton(millis(), digitalRead(0) == LOW). Detektor wymaga stabilnego zwolnienia po starcie, filtruje drgania przez 30 ms i zwraca Request::Button po przytrzymaniu przez 5000 ms. Kolejne żądanie wymaga zwolnienia. SW2 wciśnięty już przy resecie służy do bootloadera UART.
- Wynik Request::None oznacza brak żądania. Pozostałe wartości skieruj do tej samej procedury otwarcia trybu serwisowego. Ignoruj ponowne żądania w aktywnym trybie. Przed resetem odczekaj do zwolnienia SW2.

## Docelowa obsługa przez aplikację CDC

Wi-Fi domyślnie wyłączone. Po żądaniu uruchom lokalny punkt dostępowy Audi-CDC-Service z indywidualnym hasłem WPA2 i panelem pod 192.168.4.1. Po pięciu minutach bez rozpoczęcia aktualizacji wyłącz punkt dostępowy. Samo żądanie nie upoważnia do instalacji obrazu. Wymagaj uwierzytelnienia i sprawdzaj podpis oraz zgodność obrazu. Na 8 MB przewidź otadata i dwie partycje aplikacji. Włącz rollback i zatwierdź nowy obraz dopiero po autoteście.

Przed rozpoczęciem wymagaj stabilnego ACC i zasilania głównego. Podczas zapisu utrzymuj GPIO12 w stanie wysokim. Zablokuj zwykły limit wyłączenia z AccTimer do zakończenia lub bezpiecznego przerwania zapisu. Sprawdź ACC na GPIO32 przed restartem. Gdy ACC zaniknie, pomiń restart programowy, zakończ zapis i zamknij system. Następne włączenie ACC uruchomi wybrany obraz. Q6 nie utrzyma zasilania w resecie przy braku ACC ani po utracie stałego 12 V.

## Testy na komputerze

W katalogu firmware/OTA uruchom

```sh
g++ -std=c++11 -Wall -Wextra -Werror test_trigger.cpp -o test_trigger
./test_trigger
```

Zestaw sprawdza poprawne i błędne kolejności, 5000 i 5001 ms, zmianę trybu, drgania styków, trzymanie przy starcie, pojedynczą aktywację i przepełnienie licznika. Testy nie sprawdzają działania sieci Wi-Fi ani zapisu pamięci flash.
