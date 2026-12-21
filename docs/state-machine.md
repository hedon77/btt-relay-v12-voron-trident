# Maszyna stanów i sygnalizacja LED

## Konfiguracja pinów

| Pin | Kierunek | Funkcja |
|---|---|---|
| P5.4 (1) | wejście | Przycisk Power, aktywny wysoki; krótkie naciśnięcie w STANDBY, przytrzymanie ≥5 s wymusza OFF |
| P3.1 (6) | wyjście push-pull | Dioda statusu, aktywna wysoka (TxD obok GND na UART) |
| P5.5 (3) | wyjście | Cewka przekaźnika: 1 = cewka załączona = styki NC otwarte = drukarka OFF; 0 = cewka OFF = NC zamknięte = drukarka ON |
| P3.2 (7) | wejście | Sygnał pracy/wyłączenia z drukarki przez `Q2`, niski = praca |
| P3.3 (8) | wejście | Zwarcie 5 V z komparatora `U3`, aktywne niskie |
| P3.0 (5) | wyjście push-pull | Dioda Klippera (czerwona): 1 = brak sygnału pracy z Klippera, 0 = Klipper podłączony (`WORKING`) |

## Przekaźnik — wykorzystane styki NC

Płytka wykorzystuje **styki NC (normalnie zamknięte)** przekaźnika `REL1`:

- `P5.5 = 1` → `Q1` przewodzi → cewka załączona → **NC otwarte → LOUT OFF**
  (drukarka bez zasilania),
- `P5.5 = 0` → `Q1` zatkany → cewka wyłączona → **NC zamknięte → LOUT ON**
  (drukarka zasilana).

Konsekwencja: w STANDBY cewka jest załączona (P5.5 = 1), a w trakcie pracy
drukarki cewka jest wyłączona (P5.5 = 0). Przy zaniku +5 V na module styki NC
zamykają się (stan fail-safe — drukarka dostaje zasilanie, jeśli włącznik
główny jest załączony).

## Parametry czasowe

- Tick timera: 10 ms (Timer0 lub Timer2, przerwanie).
- Start: 90 s = 9000 ticków.
- Odliczanie wyłączenia: 20 s = 2000 ticków.
- `NO_KLIPPER`: brak sygnału z Klippera po 90 s → sygnalizacja awarii przez 1 h
  (3600 s), potem automatyczne wyłączenie do STANDBY.
- Wymuszone wyłączenie przyciskiem: przytrzymanie **5 s** = 500 ticków.
- Blanking detekcji zwarcia po załączeniu zasilania drukarki: 500 ms.
- Miganie powolne: 1 Hz (500 ms on / 500 ms off).
- Miganie szybkie: 5 Hz (100 ms on / 100 ms off).
- Wzór `NO_KLIPPER`: 2 krótkie błyski (100 ms on / 100 ms off ×2)
  + przerwa ok. 800 ms.
- Wzór awarii zwarcia: bardzo szybkie miganie 10 Hz (50 ms on / 50 ms off).

## Tabela stanów

| Stan | Cewka P5.5 | Styki NC / LOUT | LED P3.1 (status) | LED P3.0 (Klipper, czerwona) | Opis |
|---|---|---|---|---|---|
| `OFF` | — | — | wyłączona | wyłączona | Brak 230 V / brak +5 V |
| `STANDBY` | 1 (cewka ON) | NC otwarte / OFF | świeci ciągle | **świeci** (brak Klippera) | Moduł zasilany, czekanie na przycisk |
| `STARTUP` | 0 (cewka OFF) | NC zamknięte / ON | wolne miganie 1 Hz | **świeci** (czekanie na Klippera) | 90 s na start drukarki |
| `WORKING` | 0 (cewka OFF) | NC zamknięte / ON | wyłączona | **wyłączona** (Klipper podłączony) | Drukarka zgłasza pracę przez P3.2 |
| `SHUTDOWN` | 0 (cewka OFF) | NC zamknięte / ON | szybkie miganie 5 Hz | **wyłączona** (M81) | 20 s odliczania do wyłączenia |
| `NO_KLIPPER` | 0 (cewka OFF) | NC zamknięte / ON | 2 krótkie błyski + przerwa | **świeci** (brak Klippera) | Brak Klippera po 90 s; maks. 1 h |
| `FAULT` | 1 (cewka ON) | NC otwarte / OFF | szybkie miganie 10 Hz | **świeci** (drukarka OFF) | Zwarcie 5 V wykryte przez U3 |

## Przejścia

### OFF → STANDBY
- Pojawia się +5 V (włącznik główny ON).
- `P5.5 = 1` → cewka ON, NC otwarte, LOUT OFF; LED świeci ciągle.

### STANDBY
- `P3.3` ignorowane (przy wyłączonym LOUT 5 V z drukarki nie występuje).
- Krótkie naciśnięcie przycisku P5.4 → `STARTUP`: `P5.5 = 0`, NC zamknięte,
  LOUT ON, start licznika 90 s.

### Przytrzymanie przycisku 5 s (dowolny stan aktywny)
- `STARTUP`, `WORKING`, `SHUTDOWN`, `NO_KLIPPER`: nieprzerwane przytrzymanie
  P5.4 przez 5 s (500 ticków) → natychmiastowe `P5.5 = 1` (cewka ON, NC
  otwarte, LOUT OFF), anulowanie odliczania i powrót do `STANDBY`
  (dioda świeci ciągle).
- Puszczenie przycisku przed 5 s zeruje licznik przytrzymania.
- W stanach aktywnych krótkie naciśnięcie jest ignorowane.
- W `FAULT` przycisk jest ignorowany (wyjście przez power-cycle).

### STARTUP
- LED wolno miga.
- Przez pierwsze 500 ms `P3.3` jest maskowane (blanking).
- Po blankingu: jeśli `P3.3 = 0` → `FAULT` (`P5.5 = 1`, LOUT OFF).
- Jeśli `P3.2` zgłosi pracę → `WORKING`.
- Jeśli minie 90 s bez `P3.2` → `NO_KLIPPER` (`P5.5 = 0`, LOUT nadal ON,
  sygnalizacja awarii).

### WORKING
- LED wyłączona.
- `P3.3 = 0` → `FAULT` (natychmiast `P5.5 = 1`, LOUT OFF).
- `P3.2` przestaje być aktywne → `SHUTDOWN`, start 20 s.

### SHUTDOWN
- LED szybko miga; `P5.5 = 0`, drukarka nadal zasilana.
- Jeśli `P3.2` ponownie aktywne → `WORKING` (anulowanie odliczania).
- `P3.3 = 0` → `FAULT` (jeśli w testach 5 V nie zanika naturalnie w trakcie
  wyłączania drukarki; w przeciwnym razie można maskować detekcję w tym stanie).
- Po 20 s → `P5.5 = 1` (NC otwarte, LOUT OFF) → `STANDBY`.

### NO_KLIPPER — brak połączenia z Klipperem
- Wejście: `STARTUP` po 90 s bez `P3.2 = LOW`.
- `P5.5 = 0`, NC zamknięte, LOUT ON — drukarka pozostaje zasilana.
- LED P3.1: 2 krótkie błyski (100 ms on / 100 ms off ×2) + przerwa ~800 ms.
- Trwa maksymalnie **1 godzinę** (3600 s):
  - jeśli `P3.2 = LOW` (Klipper wystartuje) → `WORKING`, LED gaśnie,
  - jeśli `P3.3 = 0` (zwarcie 5 V) → `FAULT`, natychmiast `P5.5 = 1`
    (NC otwarte, LOUT OFF), LED 10 Hz,
  - po 1 h → `STANDBY` (`P5.5 = 1`, NC otwarte, LOUT OFF), LED świeci ciągle,
  - przytrzymanie przycisku 5 s → `STANDBY` (natychmiastowe OFF).
- Krótkie naciśnięcie przycisku w `NO_KLIPPER` jest ignorowane.

### FAULT
- Wejście: `P3.3 = 0` przy załączonym LOUT (STARTUP po blankingu,
  WORKING, SHUTDOWN, NO_KLIPPER).
- Działanie: natychmiast `P5.5 = 1` (cewka ON, NC otwarte, LOUT OFF),
  LED miga 10 Hz (50 ms on / 50 ms off).
- Stan zatrzaśnięty — nie wraca automatycznie do STANDBY.
- Wyjście: wyłączenie i ponowne włączenie włącznika głównego (power-cycle).
  Przycisk P5.4 jest w stanie FAULT ignorowany.

## Polaryzacja P3.2

`Q2` jest tranzystorem NPN i odwraca `PS_ON_IN`. Dla płyty Manta M8P/M4P
z Klipperem (`PS-ON`: `value: 1`, `shutdown_value: 0`, `pwm: False`):

- `PS-ON = HIGH` → `Q2` przewodzi → `P3.2 = LOW` = **praca drukarki**,
- `PS-ON = LOW` → `Q2` zatkany → `P3.2 = HIGH` = **żądanie wyłączenia**.

Firmware używa warunków `if (!P3_2)` dla pracy i `if (P3_2)` dla przejścia
do `SHUTDOWN` — są one poprawne dla Manta. Szczegóły: `docs/manta-klipper.md`.

## Stany a Manta M8P / Voron Trident

| Stan | Manta `PS-ON` | `Q2` | `P3.2` | Cewka P5.5 / LOUT | LED `P3.0` czerwona (Klipper) | LED `P3.1` status |
|---|---|---|---|---|---|---|
| Brak 230 V | brak zasilania | — | — | — | wyłączona | wyłączona |
| STANBY | niski / brak | zatkany | wysoki | cewka ON / LOUT OFF | świeci (brak Klippera) | świeci ciągle |
| STARTUP 90 s | niski (start Klippera) | zatkany | wysoki | cewka OFF / LOUT ON | świeci (czekanie) | wolne miganie 1 Hz |
| WORKING | wysoki | przewodzi | niski | cewka OFF / LOUT ON | **gaśnie** (podłączony) | wyłączona |
| SHUTDOWN 20 s | niski (`M81`) | zatkany | wysoki | cewka OFF / LOUT ON | wyłączona (M81) | szybkie miganie 5 Hz |
| NO_KLIPPER (do 1 h) | niski / brak | zatkany | wysoki | cewka OFF / LOUT ON | świeci (brak Klippera) | 2 krótkie błyski + przerwa |
| FAULT | — | — | — | cewka ON / LOUT OFF | świeci | szybkie miganie 10 Hz |

Uwaga: `PS-ON` z Manty jest stałym poziomem logicznym, nie impulsami.
Nie ustawiaj `pwm: True` na pinie używanym jako `PS-ON`.

## Uwagi

- Brak zworki `SC_EN` = `P3.3` zawsze wysoki (brak wykrywania zwarcia).
- Nie używać przerwania od `P3.2`/`P3.3` bez filtracji — stosować próbkowanie
  w ticku 10 ms i debounce.
- `delay()` w pętli głównej jest niedozwolony; cała logika nieblokująca.
