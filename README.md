# BIGTREETECH Relay V1.2

Dokumentacja sprzętowa i plan modyfikacji firmware dla modułu przekaźnika
BIGTREETECH Relay V1.2 opartego o mikrokontroler STC15W201S.

## Zawartość

- `docs/schemat.jpg` — schemat ideowy modułu (kopia materiału źródłowego).
- `docs/STC15W201S_Features.pdf` — dokumentacja STC15W201S.
- `docs/hardware.md` — opis sprzętu, pinów i połączeń.
- `docs/wiring.md` — sposób podłączenia 230 V, przycisku i diody.
- `docs/state-machine.md` — docelowa logika pracy i dioda statusu.
- `docs/isp.md` — programowanie mikrokontrolera przez UART/ISP.
- `docs/programming-linux.md` — programowanie na Linux (SDCC + stcgal).
- `docs/programming-windows.md` — programowanie na Windows (STC-ISP / stcgal).
- `docs/manta-klipper.md` — konfiguracja Manta M8P, Klipper i Voron Trident.

## Cel modyfikacji

- `P5.4` (pin 1) pełni rolę wejścia przycisku Power (aktywny wysoki).
- `P3.1/TxD` (pin 6) steruje diodą statusu (aktywna wysoka, obok GND na złączu UART).
- `P3.0/RxD` (pin 5) steruje czerwoną diodą Klippera: świeci, gdy brak
  sygnału pracy z Klippera, gaśnie gdy Klipper jest podłączony (`P3.2 = LOW`).
- `P5.5` (pin 3) steruje cewką przekaźnika; styki NC są otwarte przy
  `P5.5 = 1` (drukarka OFF), a zamknięte przy `P5.5 = 0` (drukarka ON).
- `P3.2` (pin 7) odczytuje sygnał pracy/wyłączenia z drukarki (`PS_ON_IN`).
- `P3.3` (pin 8) odczytuje stan zwarcia 5 V z komparatora `U3`.

## Uwagi bezpieczeństwa

Moduł zawiera obwód 230 V AC. Wszelkie prace montażowe, pomiary rezystancji
i podłączanie przewodów wykonuj przy odłączonym zasilaniu sieciowym.

## Licencja

MIT — szczegóły w pliku `LICENSE`.

## Firmware

### Gotowy plik do wgrania (bez kompilowania)

W repozytorium znajdują się gotowe pliki:

- `firmware/prebuilt/firmware.ihx` — Intel HEX do **STC-ISP** lub `stcgal`,
- `firmware/prebuilt/firmware.bin` — wersja binarna,
- `firmware/prebuilt/SHA256SUMS` — sumy kontrolne.

Wystarczy pobrać `firmware.ihx` i wgrać przez UART — nie trzeba instalować
SDCC ani kompilować źródeł. Instrukcje: `docs/programming-linux.md`
i `docs/programming-windows.md`.

### Budowanie ze źródeł (opcjonalnie)

Źródła firmware znajdują się w `firmware/main.c` (SDCC, mcs51).

```bash
make -C firmware
```

Wynik: `firmware/build/firmware.ihx` oraz `firmware/build/firmware.bin`
(691 bajtów kodu — mieści się zarówno w 1 KB Flash STC15W201S, jak i w
wykrytym na testowanej płytce STC15W204S z 4 KB Flash).

Wymagane ustawienie zegara: **11.0592 MHz** (wewnętrzny RC), a pin 1 jako
`P5.4/I/O` (nie `RST`). Szczegóły w `docs/isp.md`.

### Wykryty mikrokontroler na testowanej płytce

Podczas programowania `stcgal` wykrył **STC15W204S** (magic `F514`,
4 KB Flash, 1 KB EEPROM, BSL 7.2.5T) zamiast STC15W201S ze schematu.
Jest to wersja z tej samej rodziny STC15W20xS — firmware działa poprawnie.
Po wgraniu ustawiono `reset_pin_enabled=False` (P5.4 jako I/O).
