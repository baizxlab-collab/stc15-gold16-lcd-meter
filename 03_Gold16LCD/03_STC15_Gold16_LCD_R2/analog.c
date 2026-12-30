#include "gold.h"
#ifdef GOLD_TRACE
extern u8 ADC_CS, DAC_CS, MUX_EN, P6, DRDY_N;
extern u8 transfer(u8 out);
#else
#include "stc51.h"
/* Shared Mode 1, idle low, MSB first. GPIO avoids the STC default
 * hardware SPI pin mapping. Only the foreground owns chip selects. */
static u8 transfer(u8 out) {
    u8 i, in = 0;
    for (i=0;i<8;i++) {
        SCK = 1;
        MOSI = (out & 0x80) != 0;
        out <<= 1;
        SCK = 0;
        in = (in << 1) | MISO;
    }
    return in;
}
#endif
static void command(u8 cmd) {
    ADC_CS = 0;
    transfer(cmd);
    ADC_CS = 1;
}
static void dac_reg(u8 reg, u16 data16) {
    DAC_CS = 0;
    transfer(reg);
    transfer(data16 >> 8);
    transfer((u8)data16);
    DAC_CS = 1;
}
void write_dac(u16 val) {
    dac_reg(4,0); /* undivided internal reference, x1 */
    dac_reg(8,val);
}
void adc_off(void) {
    MUX_EN = 0;
    ADC_CS = 0;
    transfer(0x49); /* WREG 2..3 */
    transfer(0x50);
    transfer(0);
    ADC_CS = 1;
    command(0x02); /* POWERDOWN */
}
u8 route(u8 ch, u8 lg, u8 idac) {
    u8 ok;
    u8 a = (ch == DIFF ? 0 : 0xb0) | (lg << 1) | 1;
    u8 c = 0x50 | idac;
    u8 d = idac ? 0x60 : 0;
    MUX_EN = 0;
    P6 = 0xf0 | (ch & 7);
    if (tripped()) return 0;
    if (ch != DIFF) MUX_EN = 1;
    ADC_CS = 0;
    transfer(0x43);
    transfer(a); /* AIN3-AVSS or AIN0-AIN1, PGA bypass */
    transfer(0); /* normal 20 SPS, single shot */
    transfer(c); /* external REF0, simultaneous 50/60 rejection */
    transfer(d); /* IDAC1 -> AIN2 */
    ADC_CS = 1;
#ifndef GOLD_TRACE
    __asm nop __endasm;
#endif
    ADC_CS = 0;
    transfer(0x23);
    ok = transfer(0) == a;
    ok &= transfer(0) == 0;
    ok &= transfer(0) == c;
    ok &= transfer(0) == d;
    ADC_CS = 1;
    return ok && !tripped();
}
void start_adc(void) { command(8); }
u8 ready(void) { return !DRDY_N; }
u32 read24(void) {
    u32 r;
    ADC_CS = 0;
    transfer(0x10);
    r = transfer(0);
    r = (r << 8) | transfer(0);
    r = (r << 8) | transfer(0);
    ADC_CS = 1;
    return r;
}
void analog_init(void) {
    command(6);
    delay_ms(2);
    adc_off();
    write_dac(0);
}
