# Podłączenie modułu

## 230 V AC

Moduł ma być zasilany z linii **przed przekaźnikiem**, tak aby jego elektronika
działała również w stanie STANBY (przekaźnik wyłączony):

```text
230 V AC → włącznik główny → L i N
L → LIN modułu (oraz styk wspólny przekaźnika)
N → N modułu oraz N drukarki
LOUT modułu → L drukarki (wyjście za stykami przekaźnika)
```

- `U1` jest podłączony do `LIN` i `N`, więc po załączeniu włącznika głównego
  moduł zawsze ma +5 V.
- Przekaźnik `REL1` odcina tylko `LOUT`, czyli zasilanie drukarki.
- Wykorzystane są styki **NC**: `LOUT` jest zasilany, gdy cewka przekaźnika
  jest wyłączona (`P5.5 = 0`), a odcięty, gdy cewka jest załączona
  (`P5.5 = 1`). W STANBY cewka jest załączona.
- Brak 230 V (włącznik główny OFF) = brak +5 V = dioda wyłączona.

## Przycisk Power na P5.4

- Przycisk zwierny między `P5.4` (pin 1 U2) a `+5V`.
- Można wykorzystać istniejące złącze `RST`/`+5V`: pin `RST` to `P5.4`,
  drugi pin to `+5V`.
- `R1 10K` do GND ściąga wejście w spoczynku.
- `C4 100n` między `P5.4` a `+5V` może pozostać jako filtr; firmware wykonuje
  dodatkowy debounce 20–50 ms.
- Przycisk **nie resetuje sprzętowo** MCU — pin 1 musi być ustawiony w STC-ISP
  jako `P5.4/I/O`, a firmware obsługuje naciśnięcie programowo.
- Krótkie naciśnięcie w STANBY załącza przekaźnik; przytrzymanie przycisku
  przez **5 s** w trakcie pracy wymusza natychmiastowe wyłączenie do STANBY.
- Opcjonalnie szeregowo z przyciskiem można dodać 100–330 Ω i ochronę ESD
  przy dłuższym przewodzie.

## Dioda Klippera na P3.0 (czerwona)

- `P3.0/RxD` → `R9 1K` → dioda `OFF` (czerwona) → GND.
- Stan aktywny wysoki: `P3.0 = 1` zapala czerwoną diodę.
- Dioda sygnalizuje **brak połączenia z Klipperem**:
  - `P3.0 = 1` → brak sygnału pracy (`P3.2 = HIGH`) — czerwona świeci,
  - `P3.0 = 0` → Klipper podłączony / praca (`P3.2 = LOW` w `WORKING`) — gaśnie.
- Świeci w stanach: `STANDBY`, `STARTUP`, `NO_KLIPPER`, `FAULT`;
  gaśnie w `WORKING` i `SHUTDOWN` (Klipper był podłączony i zgłosił M81).

## Dioda statusu na P3.1

- `P3.1/TxD` → rezystor `1K` → anoda diody LED → katoda do GND.
- Stan aktywny wysoki: `P3.1 = 1` zapala diodę.
- Na złączu UART `TxD` (P3.1) znajduje się obok `GND`, co ułatwia podłączenie
  diody panelowej.
- W schemacie istnieje już `R10 1K` + dioda `ON` podłączone do `P3.1` — można
  je wykorzystać jako diodę statusu.
- P3.1 skonfigurować jako wyjście push-pull.
- `P3.0/RxD` i dioda `OFF` (czerwona, `R9 1K`) sygnalizują brak połączenia
  z Klipperem: świeci, dopóki nie ma sygnału pracy z Klippera, gaśnie
  w `WORKING`.
- P3.1 jest wspólny z TxD/ISP: podczas programowania dioda może migać. Przy
  długim kablu do panelu warto odłączać panel na czas ISP.

## Zworka SC_EN

- Założona — detekcja zwarcia 5 V aktywna (`P3.3` sterowany przez `U3`).
- Zdjęta — `R11 10K` podciąga `P3.3` do +5 V; wykrywanie zwarcia wyłączone.

## Złącze SC_DET

- `5V_IN` — 5 V z płyty głównej drukarki (do komparatora `U3`).
- `GND` — wspólna masa.

## UART / ISP

Złącze 4-pin: `GND`, `TxD`, `RxD`, `+5V`. Do programowania używaj konwertera
USB-UART z poziomami **5 V TTL** i zimnego startu (power-cycle po kliknięciu
„Download/Program” w STC-ISP).

## Integracja z Manta M8P / Voron Trident

- Manta M8P: `PS-ON` = `PC3`; Manta M4P: `PS-ON` = `PD1`.
- `PS-ON` Manty łączysz z `PS_ON_IN` modułu: `G` → `GND`, `S` → `PS-ON`.
- Sygnał `PS-ON` jest stałym poziomem: HIGH = praca, LOW = żądanie wyłączenia.
- `Q2` odwraca sygnał: `PS-ON = HIGH` → `P3.2 = LOW` = praca drukarki.
- W Klipperze ustaw `pwm: False`, `value: 1`, `shutdown_value: 0`.
- Pełny opis, makra `M80`/`M81` i uwagi o SPI2: `docs/manta-klipper.md`.
