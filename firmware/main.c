/*
 * BIGTREETECH Relay V1.2 - firmware sterujący
 * MCU: STC15W201S (SOP-8), FOSC = 11.0592 MHz (wewnętrzny RC)
 * Kompilator: SDCC (mcs51)
 *
 * Piny:
 *   P5.4 / pin 1  - przycisk Power (aktywny wysoki, P5.4 jako I/O)
 *   P3.0 / pin 5  - dioda statusu (aktywna wysoka)
 *   P5.5 / pin 3  - cewka przekaźnika (aktywny wysoki = cewka załączona,
 *                   styki NC otwarte = drukarka OFF; niski = NC zamknięte = drukarka ON)
 *   P3.2 / pin 7  - sygnał pracy drukarki przez Q2 (niski = praca)
 *   P3.3 / pin 8  - zwarcie 5 V z komparatora U3 (niski = awaria)
 *   P3.1 / pin 6  - nieużywany (utrzymywany nisko)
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

#define T_STARTUP   6000u   /* 60 s */
#define T_SHUTDOWN  2000u   /* 20 s */
#define T_BLANK       50u   /* 0.5 s */
#define LED_SLOW      50u   /* 500 ms */
#define LED_FAST      10u   /* 100 ms */
#define LED_FAULT      5u   /* 50 ms -> 10 Hz */
#define BTN_DEBOUNCE   3u   /* 30 ms */
#define BTN_POWEROFF 500u   /* 5 s przytrzymania */

#define ST_STANDBY  0u
#define ST_STARTUP  1u
#define ST_WORKING  2u
#define ST_SHUTDOWN 3u
#define ST_FAULT    4u

static volatile __bit tick_flag;
static uint8_t state;
static uint16_t state_timer;
static uint8_t led_ctr;
static uint8_t blank_ctr;
static uint8_t btn_ctr;
static uint16_t btn_hold;

static void enter_state(uint8_t s)
{
    state = s;
    btn_hold = 0;
    switch (s) {
    case ST_STANDBY:
        P5_5 = 1;   /* cewka ON -> NC otwarte -> drukarka OFF */
        P3_0 = 1;
        btn_ctr = 0;
        break;
    case ST_STARTUP:
        P5_5 = 0;   /* cewka OFF -> NC zamknięte -> drukarka ON */
        P3_0 = 1;
        state_timer = T_STARTUP;
        blank_ctr = T_BLANK;
        led_ctr = LED_SLOW;
        btn_ctr = 0;
        break;
    case ST_WORKING:
        P5_5 = 0;
        P3_0 = 0;
        break;
    case ST_SHUTDOWN:
        P5_5 = 0;
        P3_0 = 1;
        state_timer = T_SHUTDOWN;
        led_ctr = LED_FAST;
        break;
    default: /* ST_FAULT */
        P5_5 = 1;   /* cewka ON -> NC otwarte -> drukarka OFF */
        P3_0 = 1;
        led_ctr = LED_FAULT;
        break;
    }
}

static void on_tick(void)
{
    /* Przytrzymanie P5.4 przez 5 s w stanie aktywnym = wymuszone wyłączenie */
    if (state >= ST_STARTUP && state <= ST_SHUTDOWN) {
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
            P3_0 = !P3_0;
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
            enter_state(ST_STANDBY);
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
            P3_0 = !P3_0;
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

    default: /* ST_FAULT */
        if (--led_ctr == 0) {
            led_ctr = LED_FAULT;
            P3_0 = !P3_0;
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
    /* Dioda LED: P3.0 push-pull, P3.1 nisko (dioda ON wyłączona) */
    P3_0 = 1;
    P3_1 = 0;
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
