# Maszyna stanów i sygnalizacja LED

## Konfiguracja pinów

| Pin | Kierunek | Funkcja |
|---|---|---|
| P5.4 (1) | wejście | Przycisk Power, aktywny wysoki, debounce 20–50 ms |
| P3.0 (5) | wyjście push-pull | Dioda statusu, aktywna wysoka |
| P5.5 (3) | wyjście | Przekaźnik: 1 = przekaźnik załączony |
| P3.2 (7) | wejście | Sygnał pracy/wyłączenia z drukarki przez `Q2` |
| P3.3 (8) | wejście | Zwarcie 5 V z komparatora `U3`, aktywne niskie |
| P3.1 (6) | nieużywany | Utrzymywać nisko / wysoką impedancję |

## Parametry czasowe

- Tick timera: 10 ms (Timer0 lub Timer2, przerwanie).
- Start: 60 s = 6000 ticków.
- Odliczanie wyłączenia: 20 s = 2000 ticków.
- Blanking detekcji zwarcia po załączeniu przekaźnika: 300–500 ms.
- Miganie powolne: 1 Hz (500 ms on / 500 ms off).
- Miganie szybkie: 5 Hz (100 ms on / 100 ms off).
- Wzór awarii: 3 szybkie błyski (100 ms on / 100 ms off) + przerwa 700 ms.

## Tabela stanów

| Stan | Przekaźnik P5.5 | LED P3.0 | Opis |
|---|---|---|---|
| `OFF` | OFF | wyłączona | Brak 230 V / brak +5 V |
| `STANDBY` | OFF | świeci ciągle | Moduł zasilany, czekanie na przycisk |
| `STARTUP` | ON | wolne miganie 1 Hz | 60 s na start drukarki |
| `WORKING` | ON | wyłączona | Drukarka zgłasza pracę przez P3.2 |
| `SHUTDOWN` | ON | szybkie miganie 5 Hz | 20 s odliczania do wyłączenia |
| `FAULT` | OFF | 3 szybkie błyski + przerwa | Zwarcie 5 V wykryte przez U3 |

## Przejścia

### OFF → STANDBY
- Pojawia się +5 V (włącznik główny ON).
- Przekaźnik OFF, LED ciągle.

### STANDBY
- `P3.3` ignorowane (przy wyłączonym przekaźniku 5 V z drukarki nie występuje).
- Naciśnięcie przycisku P5.4 → `STARTUP`: przekaźnik ON, start licznika 60 s.

### STARTUP
- LED wolno miga.
- Przez pierwsze 300–500 ms `P3.3` jest maskowane (blanking).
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
- Działanie: natychmiast `P5.5 = 0`, LED 3 szybkie błyski + przerwa.
- Stan zatrzaśnięty — nie wraca automatycznie do STANDBY.
- Wyjście:
  - zalecane: wyłączenie i ponowne włączenie włącznika głównego,
  - opcjonalnie: długie przytrzymanie przycisku >3 s = próba restartu;
    przekaźnik ON, po blankingu ponowne sprawdzenie `P3.3` — jeśli nadal 0,
    powrót do `FAULT`.

## Polaryzacja P3.2

`Q2` jest tranzystorem NPN i odwraca `PS_ON_IN`. Poziom uznawany za „praca
drukarki” trzeba potwierdzić pomiarem na pinie 7 U2; w firmware wydzielić
parametr/stałą `PRINTER_ON_LEVEL`.

## Uwagi

- Brak zworki `SC_EN` = `P3.3` zawsze wysoki (brak wykrywania zwarcia).
- Nie używać przerwania od `P3.2`/`P3.3` bez filtracji — stosować próbkowanie
  w ticku 10 ms i debounce.
- `delay()` w pętli głównej jest niedozwolony; cała logika nieblokująca.
