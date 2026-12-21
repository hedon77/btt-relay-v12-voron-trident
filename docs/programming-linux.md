# Programowanie modułu — Linux

Dotyczy STC15W201S w BIGTREETECH Relay V1.2. Programowanie odbywa się przez
złącze UART modułu (4-pin: `GND`, `TxD`, `RxD`, `+5V`) i **zimny start**
(odłączenie i ponowne podanie zasilania po rozpoczęciu pobierania).

## Wymagania

- Konwerter USB-UART **5 V TTL** (CH340, CP2102, PL2303 itp.),
- pakiety: `sdcc`, `make`, `python3`, `python3-pip`,
- `stcgal` do wgrywania z terminala.

### Instalacja narzędzi (Ubuntu/Debian)

```bash
sudo apt-get update
sudo apt-get install -y sdcc make python3 python3-pip
python3 -m pip install --user --break-system-packages stcgal
```

Upewnij się, że `~/.local/bin` jest w `PATH`:

```bash
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc
```

Dostęp do portu szeregowego: użytkownik musi należeć do grupy `dialout`
(po dodaniu wyloguj się i zaloguj ponownie):

```bash
sudo usermod -aG dialout "$USER"
```

## Połączenie UART

Moduł — konwerter:

| Moduł | Konwerter |
|---|---|
| `GND` | `GND` |
| `RxD` (P3.0) | `TxD` konwertera |
| `TxD` (P3.1) | `RxD` konwertera |
| `+5V` | opcjonalnie zasilanie 5 V (bezpieczniejsze niż 230 V) |

- Poziomy **5 V TTL**; nie podłączaj RS-232 ±12 V.
- Najbezpieczniej odłączyć 230 V i zasilać moduł z 5 V przez złącze UART.
  Przy podłączonym 230 V na płycie jest niebezpieczne napięcie.
- `D2 SS24` chroni przed wstecznym podaniem +5 V na wyjście `U1`.

## Budowanie firmware (opcjonalnie)

Do zwykłego wgrania nie trzeba budować firmware — gotowy plik znajduje się
w repozytorium: `firmware/prebuilt/firmware.ihx`.

Jeśli chcesz zbudować ze źródeł:

```bash
make -C firmware
```

Wynik: `firmware/build/firmware.ihx` (Intel HEX) i `firmware/build/firmware.bin`.

Kod jest ustawiony na **11.0592 MHz** wewnętrznego RC. Tę samą częstotliwość
trzeba ustawić w narzędziu programującym.

## Wgrywanie przez stcgal

1. Podłącz konwerter USB-UART i sprawdź nazwę portu:

```bash
ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null
dmesg | tail -20
```

2. Uruchom programowanie:

```bash
stcgal -P stc15 -p /dev/ttyUSB0 -b 19200 -t 11059 -o reset_pin_enabled=0 \
    firmware/prebuilt/firmware.ihx
```

Gotowy plik `firmware/prebuilt/firmware.ihx` jest w repozytorium — nie trzeba
kompilować firmware. Pliki `firmware/build/...` są tylko dla budowania ze źródeł.
Zalecane `-b 19200`: przy diodzie statusu obciążającej `P3.1/TxD` transmisja
115200 baud może kończyć się błędem `Protocol error: incorrect frame start`.

- `-t 11059` — wewnętrzny RC 11.0592 MHz (w kHz),
- `-o reset_pin_enabled=0` — pin 1 jako **P5.4/I/O** (nie `RST`),
- `-P stc15` — protokół STC15 (można też użyć `-P auto`).

`stcgal` sam wykrywa model MCU. Na testowanej płytce zgłosił **STC15W204S**
(4 KB Flash) zamiast STC15W201S ze schematu — oba są zgodne z tym firmware.

3. Gdy `stcgal` oczekuje na połączenie, wykonaj **zimny start**:
   odłącz zasilanie modułu i podłącz je ponownie.

Po zakończeniu powinien pojawić się komunikat o sukcesie i weryfikacji pamięci.

## Typowe problemy

- `Permission denied: /dev/ttyUSB0` — brak grupy `dialout` lub ponownego logowania.
- `No response` — zły port, zamienione TxD/RxD, brak zimnego startu albo
  konwerter na 3,3 V.
- Brak portu w systemie — sprawdź kabel USB (nie tylko ładowanie) i sterownik
  CH340/CP2102.
- Za szybkie/wolne czasy po wgraniu — sprawdź, czy ustawiono 11.0592 MHz
  (`-t 11059`); przy innym zegarze trzeba zmienić `T0_RELOAD_H/L` w firmware.
- `NO_KLIPPER` po 90 s sygnalizuje brak Klippera (2 krótkie błyski), a po
  1 h automatycznie wyłącza drukarkę; ręcznie można wyłączyć przytrzymaniem
  przycisku 5 s.
