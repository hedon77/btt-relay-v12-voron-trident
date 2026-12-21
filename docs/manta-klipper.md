# Integracja z Manta M8P i Voron Trident

Dotyczy płyt BIGTREETECH Manta z Klipperem, w szczególności **Manta M8P**
(Voron Trident). Dla Manta M4P pin `PS-ON` to zwykle `PD1`; dla M8P `PC3`.

## Połączenie Manta ↔ Relay V1.2

| Manta | Relay V1.2 | Opis |
|---|---|---|
| `PS-ON` (M8P: `PC3`) | `PS_ON_IN` – `S` | sygnał pracy/wyłączenia |
| `GND` | `PS_ON_IN` – `G` | wspólna masa |

`PS_ON_IN` trafia przez `R4 100` na bazę `Q2` (NPN), który odwraca sygnał.
Dlatego poziom na `P3.2` jest przeciwny do poziomu na `PS-ON` Manty.

## Konfiguracja Klippera

```ini
[output_pin ps_on_pin]
pin: PC3
value: 1
shutdown_value: 0
pwm: False
```

- `pwm: False` — wyjście cyfrowe, **bez impulsów/PWM**.
- `value: 1` — po wczytaniu konfiguracji Klipper ustawia stały stan wysoki.
- `shutdown_value: 0` — przy shutdown Klippera pin przechodzi w stan niski.

Makra:

```ini
[gcode_macro M80]
gcode:
    SET_PIN PIN=ps_on_pin VALUE=1

[gcode_macro M81]
gcode:
    SET_PIN PIN=ps_on_pin VALUE=0
```

W makrze końca druku (`PRINT_END`) dodaj `M81` po wyłączeniu grzałek
i wentylatorów, np.:

```gcode
TURN_OFF_HEATERS
M106 S0
...
M81
```

Uwaga: na Manta M8P `PC3` może współdzielić SPI2 (zależnie od wersji płyty).
Jeśli używasz akcelerometru na SPI2, zamiast `PC3` można użyć wolnego pinu
wentylatora (np. `PE5`) skonfigurowanego jako zwykłe wyjście cyfrowe
(`pwm: False`, `value: 1`, `shutdown_value: 0`) i podłączyć go do
`PS_ON_IN`. Nie używaj wtedy trybu PWM wentylatora.

## Mapowanie stanów

| Stan | Manta `PS-ON` | `Q2` | `P3.2` | Cewka P5.5 / styki NC & LOUT | LED `P3.0` czerwona (Klipper) | LED `P3.1` status |
|---|---|---|---|---|---|---|
| Brak 230 V | brak zasilania | — | — | — | wyłączona | wyłączona |
| STANBY | niski / brak | zatkany | wysoki | cewka ON / NC otwarte / LOUT OFF | świeci | świeci ciągle |
| STARTUP 90 s | niski (Klipper startuje) | zatkany | wysoki | cewka OFF / NC zamknięte / LOUT ON | świeci | wolne miganie 1 Hz |
| WORKING | **wysoki** | przewodzi | **niski** | cewka OFF / NC zamknięte / LOUT ON | **gaśnie** | wyłączona |
| SHUTDOWN 20 s | **niski** (`M81`/`SET_PIN 0`) | zatkany | **wysoki** | cewka OFF / NC zamknięte / LOUT ON | wyłączona | szybkie miganie 5 Hz |
| NO_KLIPPER (do 1 h) | niski / brak | zatkany | wysoki | cewka OFF / NC zamknięte / LOUT ON | świeci | 2 krótkie błyski + przerwa |
| FAULT (zwarcie 5 V) | — | — | — | cewka ON / NC otwarte / LOUT OFF | świeci | szybkie miganie 10 Hz |

Podsumowanie polaryzacji:

- Manta `PS-ON = HIGH` → `Q2` przewodzi → `P3.2 = LOW` → **praca drukarki**.
- Manta `PS-ON = LOW` → `Q2` zatkany → `P3.2 = HIGH` (przez `R2 4K7`) →
  **żądanie wyłączenia**, start 20 s odliczania.

W firmware `firmware/main.c` odpowiadają za to warunki `if (!P3_2)`
(praca) oraz `if (P3_2)` (przejście do SHUTDOWN) — są zgodne z Manta.

## Przebieg dla Voron Trident

1. Włącznik główny ON → moduł w STANBY (cewka załączona, NC otwarte),
   dioda `P3.1` świeci ciągle, a czerwona dioda `P3.0` sygnalizuje brak
   połączenia z Klipperem (świeci).
2. Przycisk Power (`P5.4`) → cewka wyłączona, NC zamyka LOUT, Manta dostaje
   zasilanie, start 90 s.
3. Klipper startuje i ustawia `PC3 = HIGH` → `P3.2 = LOW` → WORKING, dioda OFF.
   Jeśli po 90 s brak `P3.2` → `NO_KLIPPER`: dioda sygnalizuje awarię
   (2 krótkie błyski + przerwa), drukarka nadal zasilana, maks. 1 h; potem
   automatyczny powrót do STANBY (`LOUT OFF`).
4. Koniec druku `M81` / `SET_PIN ... VALUE=0` → `P3.2 = HIGH` → 20 s
   szybkiego migania; po 20 s cewka ON (NC otwarte, LOUT OFF), powrót do STANBY.
5. Ręczne wyłączenie awaryjne: przytrzymanie przycisku na module przez 5 s
   w stanie STARTUP/WORKING/SHUTDOWN/NO_KLIPPER → natychmiast cewka ON
   (NC otwarte, LOUT OFF) i powrót do STANBY.

## Czas startu i Klipper

- Standardowy start w firmware to 90 s (`T_STARTUP = 9000u`).
- Po 90 s bez `PS_ON` moduł przechodzi w `NO_KLIPPER` (sygnalizacja awarii,
  drukarka nadal zasilana) i wyłącza ją automatycznie dopiero po 1 godzinie
  (`T_NO_KLIPPER = 3600u` sekund) lub po przytrzymaniu przycisku 5 s.
- Jeśli Manta z CB1/CM4 startuje dłużej niż 90 s, można zwiększyć `T_STARTUP`
  w `firmware/main.c`, np. do `12000u` (120 s).
- Można też ustawić `PC3` wysoko już w firmware MCU Manty (opcja
  „GPIO pins to set at micro-controller startup”), ale tylko jeśli nie
  koliduje to z używanym SPI2.

## Zasilanie 230 V w Voron Trident

```text
230 V → włącznik główny → L i N
L → LIN modułu (i styk wspólny przekaźnika)
N → N modułu i N zasilacza/urządzeń
LOUT → zasilanie 24 V PSU (i ewentualnie strona pierwotna SSR stołu)
```

- Grzałka stołu musi być przełączana przez **SSR**, nie przez styki małego
  przekaźnika `REL1`.
- Styki `SRD-05VDC-SL-C` mają nominalnie 10 A / 250 VAC; nie przekraczaj
  dopuszczalnego prądu i zachowaj ostrożność przy 230 V.
