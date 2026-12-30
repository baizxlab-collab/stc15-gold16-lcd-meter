#include "gold.h"
#include "stc51.h"
static volatile __data u16 clock_ms;
static volatile __bit ff_latch;
static __bit alarm;
void tick_isr(void) __interrupt(1) {
    ++clock_ms;
    if (!FF_N) {
        PSU_STOP = 1;
        MUX_EN = 0;
        ff_latch = 1;
    }
    if (alarm) BUZ = ((clock_ms & 0x300u) == 0);
}
u16 millis(void) {
    u16 t;
    EA = 0;
    t = clock_ms;
    EA = 1;
    return t;
}
void delay_ms(u16 n) {
    u16 t = millis();
    while ((u16)(millis()-t) < n) {}
}
void stop_output(void) { PSU_STOP = 1; }
u8 tripped(void) { return ff_latch || !FF_N; }
void alarm_on(void) { LED_N = 0; alarm = 1; }
u8 key_event(u16 now) {
    static u8 last, stable;
    static u16 since;
    u8 mask = (P6 >> 4) ^ 15;
    if (mask != last) { since = now; last = mask; }
    if (mask != stable && (u16)(now-since) >= 25) {
        stable = mask;
        if (!(mask & (mask-1))) return mask;
    }
    return 0;
}
u16 check_mv(void) {
    u8 i;
    u16 total = 0, start;
    for (i=0; i<9; ++i) {
        start = millis();
        ADC_CONTR = 0x89; /* ADC1, slow conversion, Vcc reference */
        __asm nop
              nop
              nop
              nop
        __endasm;
        while (!(ADC_CONTR & 0x10)) {
            if ((u16)(millis()-start) > 2 || tripped()) return 65535u;
        }
        if (i) total += ((u16)ADC_RES << 2) | (ADC_RESL & 3);
    }
    return (u16)(((u32)total * 3300UL + 4092UL) / 8184UL);
}
void uart_line(const char *s) {
    u16 t;
    char c;
    do {
        c = *s++;
        TI = 0;
        SBUF = c ? c : 10;
        t = millis();
        while (!TI) if ((u16)(millis()-t) > 4) return;
    } while (c);
}
void board_init(void) {
    EA = 0;
    PSU_STOP = 1;
    P6 = 0xf0; P5 = 0x1d;
    ADC_CS = DAC_CS = TOUCH_CS = 1;
    SCK = MOSI = 0;
    P7 = 0xff;  /* AC MUX address 111 */
    P0M1 = P2M1 = 0; P0M0 = P2M0 = 0xff;
    P1M1 = 0x13; P1M0 = 0x2c; P1ASF = 3;
    P3M1 = 0x3d; P3M0 = 0xc2;
    P4M1 = 2; P4M0 = 0x61;
    P5M1 = 0; P5M0 = 0x2f;
    P6M1 = 0xf0; P6M0 = 0x0f;
    /* Leave unused P7.0..3 high impedance. P7.4 is LCD RST. */
    P7M1 = 0x0f; P7M0 = 0xf0;
    /* Drive U14.23 before the first timer, SPI or display wait. */
    BL = 1;
    ADC_CONTR = 0x81;
    TMOD = 0; /* STC15 T0, 16-bit autoreload, 1T */
    AUXR = 0x85;
    TL0 = 0x40; TH0 = 0xa2; /* 65536 - 24000 */
    SCON = 0x40;
    T2L = 0x8f; T2H = 0xfd; /* 24MHz / (4 * 625) = 9600 */
    AUXR |= 0x10;
    ET0 = 1; TR0 = 1; EA = 1;
    delay_ms(60);
}
