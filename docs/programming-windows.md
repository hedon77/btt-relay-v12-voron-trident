# Programowanie modułu — Windows

Dotyczy STC15W201S w BIGTREETECH Relay V1.2. Najprostsza metoda na Windows
to oficjalny program **STC-ISP** i konwerter USB-UART 5 V TTL.

## Wymagania

- Konwerter USB-UART **5 V TTL** (CH340, CP2102, PL2303 itp.),
- sterownik USB-UART (dla CH340: `CH341SER.EXE`, dla CP2102: Sterownik
  Silicon Labs VCP),
- **STC-ISP** (oficjalna aplikacja STC, działająca na Windows).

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
- Przy podłączonym 230 V płyta jest pod niebezpiecznym napięciem sieciowym.

## Przygotowanie pliku firmware

Gotowy plik do wgrania jest w repozytorium:

```text
firmware/prebuilt/firmware.ihx
```

Nie trzeba instalować SDCC ani kompilować źródeł. Plik można pobrać bezpośrednio
z GitHuba lub z zakładki **Releases**. STC-ISP przyjmuje plik Intel HEX
(`.ihx`) — po wybraniu pliku wyświetli jego rozmiar.

## Kroki w STC-ISP

1. Uruchom **STC-ISP** jako administrator (prawy klik → „Uruchom jako
   administrator”).
2. W polu **MCU Type / Device** wybierz **STC15W201S** (obudowa SOP-8) —
   zgodnie ze schematem. Jeśli płytka ma **STC15W204S** (4 KB Flash, jak na
   testowanym egzemplarzu), wybierz **STC15W204S**. Oba modele są zgodne
   z tym firmware.
3. W polu **COM Port** wybierz port konwertera (np. `COM3`; sprawdź w
   Menedżerze urządzeń → Porty (COM i LPT)).
4. Ustaw minimalną i maksymalną prędkość transmisji (np. 2400 / 115200).
5. Wybierz plik `firmware.ihx` przyciskiem **Open File / Open Program File**.
6. Ustaw **wewnętrzny zegar RC na 11.0592 MHz** (IRC frequency), zgodnie z
   firmware.
7. W opcjach sprzętowych (Hardware Options / Option) ustaw pin 1 jako
   **P5.4 / I/O** — czyli **wyłącz** funkcję `RST` dla pinu 1.
8. Kliknij **Download/Program**.
9. Gdy program poprosi o włączenie zasilania, wykonaj **zimny start**:
   odłącz i ponownie podłącz zasilanie modułu (lub +5 V z konwertera).
10. Poczekaj na komunikat o zakończeniu programowania i weryfikacji.

## Alternatywa: stcgal na Windows

Jeśli masz zainstalowany Python 3, można użyć `stcgal` również na Windows:

```powershell
py -m pip install stcgal
py -m stcgal -P stc15 -p COM3 -b 19200 -t 11059 -o reset_pin_enabled=0 firmware\prebuilt\firmware.ihx
```

Po uruchomieniu polecenia wykonaj zimny start modułu. Zamień `COM3` na
właściwy port z Menedżera urządzeń.

## Typowe problemy

- Brak portu COM — zainstaluj sterownik konwertera i sprawdź kabel USB.
- `No response` — zły port COM, zamienione TxD/RxD, brak zimnego startu lub
  konwerter 3,3 V.
- Brak komunikacji przy podłączonym 230 V — sprawdź połączenia i pamiętaj,
  że przy programowaniu lepiej używać wyłącznie 5 V.
- Złe czasy pracy (90 s / 20 s, miganie) — sprawdź, czy wybrano 11.0592 MHz
  i czy w firmware nie zmieniano `T0_RELOAD_H/L` bez zmiany zegara.
