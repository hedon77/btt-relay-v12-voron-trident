# Maszyna stanów i sygnalizacja LED

## Konfiguracja pinów

| Pin | Kierunek | Funkcja |
|---|---|---|
| P5.4 (1) | wejście | Przycisk Power, aktywny wysoki; krótkie naciśnięcie w STANDBY, przytrzymanie ≥5 s wymusza OFF |
| P3.0 (5) | wyjście push-pull | Dioda statusu, aktywna wysoka |
| P5.5 (3) | wyjście | Przekaźnik: 1 = przekaźnik załączony |
| P3.2 (7) | wejście | Sygnał pracy/wyłączenia z drukarki przez `Q2` |
| P3.3 (8) | wejście | Zwarcie 5 V z komparatora `U3`, aktywne niskie |
| P3.1 (6) | nieużywany | Utrzymywać nisko / wysoką impedancję |

## Parametry czasowe

- Tick timera: 10 ms (Timer0 lub Timer2, przerwanie).
- Start: 60 s = 6000 ticków.
- Odliczanie wyłączenia: 20 s = 2000 ticków.
- Wymuszone wyłączenie przyciskiem: przytrzymanie **5 s** = 500 ticków.
- Blanking detekcji zwarcia po załączeniu przekaźnika: 500 ms.
- Miganie powolne: 1 Hz (500 ms on / 500 ms off).
- Miganie szybkie: 5 Hz (100 ms on / 100 ms off).
- Wzór awarii: bardzo szybkie miganie 10 Hz (50 ms on / 50 ms off).

## Tabela stanów

| Stan | Przekaźnik P5.5 | LED P3.0 | Opis |
|---|---|---|---|
| `OFF` | OFF | wyłączona | Brak 230 V / brak +5 V |
| `STANDBY` | OFF | świeci ciągle | Moduł zasilany, czekanie na przycisk |
| `STARTUP` | ON | wolne miganie 1 Hz | 60 s na start drukarki |
| `WORKING` | ON | wyłączona | Drukarka zgłasza pracę przez P3.2 |
| `SHUTDOWN` | ON | szybkie miganie 5 Hz | 20 s odliczania do wyłączenia |
| `FAULT` | OFF | szybkie miganie 10 Hz | Zwarcie 5 V wykryte przez U3 |

## Przejścia

### OFF → STANDBY
- Pojawia się +5 V (włącznik główny ON).
- Przekaźnik OFF, LED ciągle.

### STANDBY
- `P3.3` ignorowane (przy wyłączonym przekaźniku 5 V z drukarki nie występuje).
- Krótkie naciśnięcie przycisku P5.4 → `STARTUP`: przekaźnik ON, start licznika 60 s.

### Przytrzymanie przycisku 5 s (dowolny stan aktywny)
- `STARTUP`, `WORKING`, `SHUTDOWN`: nieprzerwane przytrzymanie P5.4 przez
  5 s (500 ticków) → natychmiastowe wyłączenie przekaźnika (`P5.5 = 0`),
  anulowanie odliczania i powrót do `STANDBY` (dioda świeci ciągle).
- Puszczenie przycisku przed 5 s zeruje licznik przytrzymania.
- W stanach aktywnych krótkie naciśnięcie jest ignorowane.
- W `FAULT` przycisk jest ignorowany (wyjście przez power-cycle).

### STARTUP
- LED wolno miga.
- Przez pierwsze 500 ms `P3.3` jest maskowane (blanking).
- Po blankingu: jeśli `P3.3 = 0` → `FAULT` (natychmiast przekaźnik OFF).
- Jeśli `P3.2` zgłosi pracę → `WORKING`.
- Jeśli minie 60 s bez `P3.2` → przekaźnik OFF → `STANDBY`.

### WORKING
- LED wyłączona.
- `P3.3 = 0` → `FAULT` (natychmiast przekaźnik OFF).
- `P3.2` przestaje być aktywne → `SHUTDOWN`, start 20 s.

### SHUTDOWN
- LED szybko miga.
- Jeśli `P3.2` ponownie aktywne → `WORKING` (anulowanie odliczania).
- `P3.3 = 0` → `FAULT` (jeśli w testach 5 V nie zanika naturalnie w trakcie
  wyłączania drukarki; w przeciwnym razie można maskować detekcję w tym stanie).
- Po 20 s → przekaźnik OFF → `STANDBY`.

### FAULT
- Wejście: `P3.3 = 0` przy załączonym przekaźniku (STARTUP po blankingu,
  WORKING, SHUTDOWN).
- Działanie: natychmiast `P5.5 = 0`, LED miga 10 Hz (50 ms on / 50 ms off).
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

| Stan | Manta `PS-ON` | `Q2` | `P3.2` | Relay | LED `P3.0` |
|---|---|---|---|---|---|
| Brak 230 V | brak zasilania | — | — | OFF | wyłączona |
| STANBY | niski / brak | zatkany | wysoki | OFF | świeci ciągle |
| STARTUP 60 s | niski (start Klippera) | zatkany | wysoki | ON | wolne miganie 1 Hz |
| WORKING | wysoki | przewodzi | niski | ON | wyłączona |
| SHUTDOWN 20 s | niski (`M81`) | zatkany | wysoki | ON | szybkie miganie 5 Hz |
| FAULT | — | — | — | OFF | szybkie miganie 10 Hz |

Uwaga: `PS-ON` z Manty jest stałym poziomem logicznym, nie impulsami.
Nie ustawiaj `pwm: True` na pinie używanym jako `PS-ON`.

## Uwagi

- Brak zworki `SC_EN` = `P3.3` zawsze wysoki (brak wykrywania zwarcia).
- Nie używać przerwania od `P3.2`/`P3.3` bez filtracji — stosować próbkowanie
  w ticku 10 ms i debounce.
- `delay()` w pętli głównej jest niedozwolony; cała logika nieblokująca.
