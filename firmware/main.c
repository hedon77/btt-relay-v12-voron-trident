/*
 * BIGTREETECH Relay V1.2 - firmware sterujący
 * MCU: STC15W201S (SOP-8), FOSC = 11.0592 MHz (wewnętrzny RC)
 * Kompilator: SDCC (mcs51)
 *
 * Piny:
 *   P5.4 / pin 1  - przycisk Power (aktywny wysoki, P5.4 jako I/O)
 *   P3.1 / pin 6  - dioda statusu (aktywna wysoka, styki obok GND na UART)
 *   P3.0 / pin 5  - dioda Klippera (czerwona): ON gdy brak sygnału pracy,
 *                   OFF gdy Klipper podłączony (P3.2 = LOW w WORKING)
 *   P5.5 / pin 3  - cewka przekaźnika (aktywny wysoki = cewka załączona,
 *                   styki NC otwarte = drukarka OFF; niski = NC zamknięte = drukarka ON)
 *   P3.2 / pin 7  - sygnał pracy drukarki przez Q2 (niski = praca)
 *   P3.3 / pin 8  - zwarcie 5 V z komparatora U3 (niski = awaria)
 */

#include <8051.h>
#include <stdint.h>

/* Rejestry STC15 */
__sfr __at (0xB1) P3M1;
__sfr __at (0xB2) P3M0;
__sfr __at (0xC9) P5M1;
__sfr __at (0xCA) P5M0;
__sbit __at (0xCC) P5_4;
__sbit __at (0xCD) P5_5;

/* 10 ms @ 11.0592 MHz, timer 12T: 65536 - 11059200/12/100 = 56320 = 0xDC00 */
#define T0_RELOAD_H 0xDC
#define T0_RELOAD_L 0x00

#define T_STARTUP   9000u   /* 90 s */
#define T_SHUTDOWN  2000u   /* 20 s */
#define T_BLANK       50u   /* 0.5 s */
#define T_NO_KLIPPER 3600u  /* 1 h w sekundach */
#define LED_SLOW      50u   /* 500 ms */
#define LED_FAST      10u   /* 100 ms */
#define LED_FAULT      5u   /* 50 ms -> 10 Hz */
#define BTN_DEBOUNCE   3u   /* 30 ms */
#define BTN_POWEROFF 500u   /* 5 s przytrzymania */

#define ST_STANDBY     0u
#define ST_STARTUP     1u
#define ST_WORKING     2u
#define ST_SHUTDOWN    3u
#define ST_NO_KLIPPER  4u
#define ST_FAULT       5u

static volatile __bit tick_flag;
static uint8_t state;
static uint16_t state_timer;
static uint8_t led_ctr;
static uint8_t blank_ctr;
static uint8_t btn_ctr;
static uint16_t btn_hold;
static uint8_t sec_div;
static uint8_t no_phase;

static void enter_state(uint8_t s)
{
    state = s;
    btn_hold = 0;
    switch (s) {
    case ST_STANDBY:
        P5_5 = 1;   /* cewka ON -> NC otwarte -> drukarka OFF */
        P3_0 = 1;   /* brak Klippera -> dioda czerwona ON */
        P3_1 = 1;
        btn_ctr = 0;
        break;
    case ST_STARTUP:
        P5_5 = 0;   /* cewka OFF -> NC zamknięte -> drukarka ON */
        P3_0 = 1;   /* czekanie na Klippera -> czerwona ON */
        P3_1 = 1;
        state_timer = T_STARTUP;
        blank_ctr = T_BLANK;
        led_ctr = LED_SLOW;
        btn_ctr = 0;
        break;
    case ST_WORKING:
        P5_5 = 0;
        P3_0 = 0;   /* Klipper podłączony -> czerwona OFF */
        P3_1 = 0;
        break;
    case ST_SHUTDOWN:
        P5_5 = 0;
        P3_0 = 1;   /* P3.2 = HIGH (M81) -> brak aktywnego sygnału pracy */
        P3_1 = 1;
        state_timer = T_SHUTDOWN;
        led_ctr = LED_FAST;
        break;
    case ST_NO_KLIPPER:
        P5_5 = 0;   /* drukarka nadal zasilana przez 1 h */
        P3_0 = 1;   /* brak Klippera -> czerwona ON */
        P3_1 = 1;
        led_ctr = 10;       /* jednostka 100 ms */
        no_phase = 0;
        state_timer = T_NO_KLIPPER;
        sec_div = 0;
        break;
    case ST_FAULT:
        P5_5 = 1;   /* cewka ON -> NC otwarte -> drukarka OFF */
        P3_0 = 1;   /* drukarka OFF -> brak Klippera -> czerwona ON */
        P3_1 = 1;
        led_ctr = LED_FAULT;
        break;
    }
}

static void on_tick(void)
{
    /* Przytrzymanie P5.4 przez 5 s w stanie aktywnym = wymuszone wyłączenie */
    if (state >= ST_STARTUP && state <= ST_NO_KLIPPER) {
        if (P5_4) {
            if (++btn_hold >= BTN_POWEROFF) {
                enter_state(ST_STANDBY);
                return;
            }
        } else {
            btn_hold = 0;
        }
    }

    switch (state) {
    case ST_STANDBY:
        if (P5_4) {
            if (++btn_ctr >= BTN_DEBOUNCE)
                enter_state(ST_STARTUP);
        } else {
            btn_ctr = 0;
        }
        break;

    case ST_STARTUP:
        if (--led_ctr == 0) {
            led_ctr = LED_SLOW;
            P3_1 = !P3_1;
        }
        if (blank_ctr) {
            blank_ctr--;
        } else {
            if (!P3_3) {
                enter_state(ST_FAULT);
                break;
            }
            if (!P3_2) {
                enter_state(ST_WORKING);
                break;
            }
        }
        if (--state_timer == 0)
            enter_state(ST_NO_KLIPPER);
        break;

    case ST_WORKING:
        if (!P3_3)
            enter_state(ST_FAULT);
        else if (P3_2)
            enter_state(ST_SHUTDOWN);
        break;

    case ST_SHUTDOWN:
        if (--led_ctr == 0) {
            led_ctr = LED_FAST;
            P3_1 = !P3_1;
        }
        if (!P3_3) {
            enter_state(ST_FAULT);
            break;
        }
        if (!P3_2) {
            enter_state(ST_WORKING);
            break;
        }
        if (--state_timer == 0)
            enter_state(ST_STANDBY);
        break;

    case ST_NO_KLIPPER:
        if (--led_ctr == 0) {
            led_ctr = 10;
            if (++no_phase >= 11)
                no_phase = 0;
            P3_1 = (no_phase == 0 || no_phase == 2);
        }
        if (++sec_div >= 100) {
            sec_div = 0;
            if (--state_timer == 0) {
                enter_state(ST_STANDBY);
                break;
            }
        }
        if (!P3_3) {
            enter_state(ST_FAULT);
            break;
        }
        if (!P3_2) {
            enter_state(ST_WORKING);
            break;
        }
        break;

    default: /* ST_FAULT */
        if (--led_ctr == 0) {
            led_ctr = LED_FAULT;
            P3_1 = !P3_1;
        }
        break;
    }
}

void timer0_isr(void) __interrupt(1)
{
    TH0 = T0_RELOAD_H;
    TL0 = T0_RELOAD_L;
    tick_flag = 1;
}

void main(void)
{
    /* P3.1 dioda statusu push-pull; P3.0 dioda Klippera (czerwona) push-pull */
    P3_0 = 1;
    P3_1 = 1;
    P3_2 = 1;
    P3_3 = 1;
    P5_4 = 1;
    P5_5 = 1;      /* cewka załączona -> NC otwarte -> drukarka OFF */
    P3M1 = 0x0C;   /* P3.3, P3.2 - wejścia wysokiej impedancji */
    P3M0 = 0x03;   /* P3.1, P3.0 - wyjścia push-pull */
    P5M1 = 0x10;   /* P5.4 - wejście wysokiej impedancji */
    P5M0 = 0x20;   /* P5.5 - wyjście push-pull */

    enter_state(ST_STANDBY);
    tick_flag = 0;

    TMOD = 0x01;   /* Timer0, tryb 1 (16-bit) */
    TH0 = T0_RELOAD_H;
    TL0 = T0_RELOAD_L;
    ET0 = 1;
    EA = 1;
    TR0 = 1;

    for (;;) {
        if (tick_flag) {
            tick_flag = 0;
            on_tick();
        }
    }
}
