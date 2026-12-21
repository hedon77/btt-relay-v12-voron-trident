# Programowanie STC15W201S (ISP)

## Połączenie

- Złącze `UART` modułu: `GND`, `TxD`, `RxD`, `+5V` (kolejność wg schematu).
- Konwerter USB-UART z poziomami **5 V TTL** (np. CH340/CP2102/PL2303
  zasilany z 5 V); skrzyżowanie linii:
  - `TxD` konwertera → `RxD` modułu (`P3.0`),
  - `RxD` konwertera → `TxD` modułu (`P3.1`),
  - `GND` wspólne.
- Poziomy 3,3 V TTL mogą być zbyt niskie dla MCU zasilanego z 5 V.
- Nie podłączać RS-232 ±12 V bezpośrednio.

## Zasilanie podczas programowania

- Najbezpieczniej odłączyć 230 V i zasilić moduł z +5 V (złącze UART/`+5V`),
  pamiętając że przekaźnik i diody pobierają prąd.
- `D2 SS24` blokuje wsteczne podanie napięcia z +5 V na wyjście `U1`.
- Przy podłączonym 230 V na płycie występuje niebezpieczne napięcie sieciowe.

## Ustawienia STC-ISP

- Wybrać mikrokontroler **STC15W201S** (SOP-8) zgodnie ze schematem albo
  **STC15W204S**, jeśli na płytce wykryto właśnie ten model (testowana płytka
  miała STC15W204S, 4 KB Flash). `stcgal` wykrywa model automatycznie.
- Częstotliwość wewnętrzna wg firmware (np. 11,0592 MHz dla UART lub inna
  zgodna z kodem).
- **P5.4/RST**: wybrać pin 1 jako **P5.4 / I/O** (nie `RST`).
  Fabrycznie STC15W201S ma P5.4 ustawiony jako I/O; jeśli wcześniej był
  ustawiony jako reset, trzeba to zmienić przy kolejnym pobieraniu.
- Programowanie odbywa się przez **zimny start**:
  1. kliknij „Download/Program” w STC-ISP,
  2. odłącz i ponownie podłącz zasilanie modułu.

## Diody na P3.0/P3.1

- `P3.1/TxD` ma już `R10 1K` + diodę `ON` do GND (obok GND na złączu UART)
  i to ona pełni rolę diody statusu — aktywna wysoka.
- `P3.0/RxD` ma `R9 1K` + czerwoną diodę `OFF` do GND — sygnalizuje brak
  połączenia z Klipperem (świeci do momentu uzyskania sygnału pracy,
  gaśnie w `WORKING`).
- Podczas transmisji ISP diody mogą migać — to normalne.
- Obciążenie 1K nie powinno blokować ISP, ale przy problemach odłącz panel
  zewnętrzny lub diodę na czas programowania.
- Nie wymuszaj w firmware jednoczesnego silnego wyjścia na P3.0, gdy podłączony
  jest zewnętrzny konwerter; w trybie ISP user firmware nie działa.

## Gotowy firmware

Gotowy plik do wgrania jest w repozytorium:
`firmware/prebuilt/firmware.ihx` (oraz `firmware.bin` i `SHA256SUMS`).
Nie trzeba instalować SDCC ani kompilować źródeł.

## Budowanie firmware (opcjonalnie)

```bash
sudo apt-get install sdcc
make -C firmware
```

Wynik: `firmware/build/firmware.ihx` (Intel HEX) i `firmware/build/firmware.bin`.

Kod jest kompilowany z `FOSC = 11.0592 MHz`. W STC-ISP należy wybrać taką
samą częstotliwość wewnętrznego RC (11.0592 MHz), inaczej czasy 90 s / 20 s
i miganie będą przesunięte.

## Opisy programowania dla systemów

- Linux (SDCC + stcgal): `docs/programming-linux.md`
- Windows (STC-ISP lub stcgal): `docs/programming-windows.md`

## Wgrywanie przez stcgal (UART)

```bash
python3 -m pip install --user --break-system-packages stcgal
stcgal -P stc15 -p /dev/ttyUSB0 -b 19200 -t 11059 -o reset_pin_enabled=0 \
    firmware/prebuilt/firmware.ihx
```

Dla wersji ze źródeł użyj `firmware/build/firmware.ihx`. Przy problemach z
transmisją 115200 (`Protocol error: incorrect frame start`) użyj `-b 19200`.

Po uruchomieniu `stcgal` wykonaj **zimny start** modułu (odłącz i podłącz
zasilanie). Parametr `reset_pin_enabled=0` ustawia pin 1 jako `P5.4/I/O`.
Jeśli port szeregowy ma inną nazwę, zmień `/dev/ttyUSB0` (sprawdź
`ls /dev/ttyUSB*` lub `dmesg`).

## Powrót do sprzętowego resetu

Jeśli w przyszłości pin 1 ma znów pełnić funkcję `RST`, w STC-ISP należy
wybrać pin 1 jako `RST` (aktywny wysoko). Wtedy złącze `RST`/`+5V` działa jak
wejście resetu, a nie przycisk GPIO.
