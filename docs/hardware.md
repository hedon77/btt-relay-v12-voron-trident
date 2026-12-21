# Opis sprzętu

Materiał źródłowy: `docs/schemat.jpg` (schemat ideowy BIGTREETECH Relay V1.2)
oraz `docs/STC15W201S_Features.pdf`.

## Mikrokontroler U2 — STC15W201S (SOP-8)

| Pin | Nazwa | Połączenie w schemacie | Rola w projekcie |
|---:|---|---|---|
| 1 | P5.4/RST/MCLKO | `R1 10K` do GND, `C4 100n` do +5V, złącze `RST`/`+5V` | Wejście przycisku Power (aktywny wysoki); wymaga opcji **I/O** w STC-ISP |
| 2 | VCC | +5V, `C3 1uF`, `C4 100n` | Zasilanie MCU |
| 3 | P5.5 | przez sieć do `R3 100` → baza `Q1` | Sterowanie przekaźnikiem (aktywny wysoki) |
| 4 | GND | GND | Masa |
| 5 | P3.0/RxD | `R9 1K` → dioda `OFF` (czerwona) → GND; złącze UART | Dioda Klippera: 1 = brak Klippera, 0 = Klipper pracuje |
| 6 | P3.1/TxD | `R10 1K` → dioda `ON` → GND; złącze UART | Dioda statusu (aktywna wysoka) |
| 7 | P3.2/INT0 | kolektor `Q2`, `R2 4K7` do +5V | Wejście sygnału pracy/wyłączenia z `PS_ON_IN` (przez `Q2`) |
| 8 | P3.3/INT1 | `R11 10K` do +5V, górny pin `SC_EN` | Wejście wykrywania zwarcia 5 V (aktywne niskie) |

## Zasilanie

- `AC220V` — złącze `LIN`, `N`, `LOUT`.
- `U1 PB5N-2025` — przetwornica AC/DC; wejścia `AC` zasilane z `LIN` i `N`
  **przed stykami przekaźnika**, więc moduł ma +5 V zawsze, gdy włącznik
  główny jest załączony.
- Wyjście `+Vo` → `D2 SS24` → szyna `+5V`; `-Vo` → `GND`.
- `D1` — dioda ochronna (symbol Zenera/TVS, brak typu na schemacie) między
  `+Vo` a `-Vo/GND`.
- Filtracja: `C1 1uF`, `C2 100n`, `C7 100n` (przy `U3`), `C3 1uF` i `C4 100n`
  (przy `U2`), `C6 100n` (przy złączu UART).
- `D2` w szeregu z `+5V` powoduje spadek napięcia na szynie zasilania MCU
  (zależny od prądu).

## Przekaźnik i sterowanie

- `REL1 SRD-05VDC-SL-C` — cewka 5 V; wykorzystane są **styki NC**:
  `LOUT` jest połączony z `LIN`, gdy cewka jest wyłączona (NC zamknięte),
  a odłączony, gdy cewka jest załączona (NC otwarte).
- `Q1 S8050 (J3Y)` — NPN, emiter do GND, kolektor steruje cewką przekaźnika.
- `R3 100` — rezystor szeregowy bazy `Q1` (z `P5.5`).
- `R2 4K7` — ściąganie bazy `Q1` do GND.
- `D3` — dioda zwrotna na cewce przekaźnika (brak typu na schemacie).
- Logika: `P5.5 = 1` → `Q1` przewodzi → cewka ON → NC otwarte → drukarka OFF;
  `P5.5 = 0` → cewka OFF → NC zamknięte → drukarka ON.

## Tor wejściowy PS_ON_IN i PS_DET

- `PS_ON_IN` — złącze `G`/`S`; `G` do GND, `S` przez `R4 100` do bazy `Q2`.
- `Q2 S8050 (J3Y)` — NPN; emiter do GND, kolektor do `P3.2` z podciąganiem
  `R2 4K7` do +5V. `Q2` odwraca polaryzację sygnału z `PS_ON_IN`.
- `R6 NC`, `R7 NC` — nieobsadzone rezystory konfiguracyjne bazy `Q2`.
- `PS_DET` — złącze `G`/`S`; `G` do GND, `S` do +5V (wyjście informacji o
  obecności napięcia sieciowego dla płyty głównej drukarki).

## Komparator U3 — LMV358I

- Kanał 1:
  - pin 8 `V+` — +5V (z `C7 100n`),
  - pin 4 `GND`,
  - pin 3 `+IN` — `5V_IN` ze złącza `SC_DET`,
  - pin 2 `-IN` — punkt środkowy dzielnika: `R12 200` od +5V, `R13 100K`
    do GND (próg około 0,998 × VCC),
  - pin 1 `OUT` — dolny pin złącza `SC_EN`.
- Drugi kanał komparatora nie jest używany w torze detekcji zwarcia.
- Zworka/zwora na `SC_EN` łączy wyjście komparatora z `P3.3` (linia z `R11 10K`
  podciąganym do +5V).
- Gdy 5 V z płyty drukarki jest obecne i większe od progu, `P3.3` jest wysoki.
  Przy zwarciu lub braku 5 V wyjście komparatora zwiera linię do stanu niskiego.
- **Uwaga:** przy wyłączonym przekaźniku 5 V z drukarki nie występuje, więc
  `P3.3 = 0` jest wtedy stanem normalnym. Zwarcie wykrywaj tylko przy
  załączonym przekaźniku, po początkowym czasie blankingu.

## Złącze UART

Czteropinowe złącze `UART` (od lewej na schemacie):

1. `GND`
2. `TxD` (P3.1)
3. `RxD` (P3.0)
4. `+5V`

Służy do programowania ISP oraz komunikacji szeregowej. `P3.0` i `P3.1` są
współdzielone z diodami LED.

## Złącza i wyprowadzenia

- `SC_EN` — zworka zezwalająca na detekcję zwarcia (połączenie `P3.3` z
  wyjściem komparatora `U3`).
- `SC_DET` — wejście `5V_IN` z płyty drukarki oraz `GND`.
- `RST` — złącze `RST` i `+5V`; po zmianie na GPIO służy jako wejście przycisku.
- `PS_DET`, `PS_ON_IN`, `UART`, `AC220V`.

## Integracja z Manta M8P / Voron Trident

- `P3.2` (pin 7) odczytuje `PS_ON_IN` przez `Q2` (NPN, odwraca).
- Dla Manta M8P/M4P z Klipperem `PS_ON` jest aktywny wysoko
  (`value: 1`, `shutdown_value: 0`, `pwm: False`), więc:
  - `PS-ON = HIGH` → `Q2` przewodzi → `P3.2 = LOW` = praca drukarki,
  - `PS-ON = LOW` → `Q2` zatkany → `P3.2 = HIGH` = żądanie wyłączenia.
- Manta M8P: pin `PC3`; Manta M4P: pin `PD1`. Pełny opis:
  `docs/manta-klipper.md`.

## Wykryty egzemplarz MCU

Schemat ideowy podaje `STC15W201S`, ale podczas programowania `stcgal`
wykrył na testowanej płytce:

- **STC15W204S** (magic `F514`),
- Flash: **4 KB**, EEPROM: **1 KB**,
- BSL: **7.2.5T**,
- wewnętrzny RC ~11.0592 MHz (zmierzony ~11.045 MHz, odchyłka ~0.1%),
- opcje po wgraniu: `reset_pin_enabled=False` (pin 1 jako P5.4/I/O),
  `clock_source=internal`, `watchdog_por_enabled=False`,
  `low_voltage_reset=True`.

STC15W204S jest zgodny programowo z STC15W201S; firmware 691 B mieści się
w obu wersjach. W STC-ISP przy ręcznym wyborze warto wybrać model zgodny
z rzeczywistym chipem (`STC15W204S`), a `stcgal` wykrywa go automatycznie.

## Wykryte nieścisłości na schemacie

- Oznaczenie **`C4`** występuje dwukrotnie: `C4 100n` w obwodzie resetu/RST
  oraz `C4 100n` przy zasilaniu `U2`.
- Oznaczenie **`R2 4K7`** występuje dwukrotnie: ściąganie bazy `Q1` oraz
  podciąganie kolektora `Q2`.
- `D1` i `D3` nie mają podanego typu/parametrów.
- Brakuje oznaczeń `C5` i `R5` — prawdopodobnie zmiana numeracji przy
  edycji schematu.
