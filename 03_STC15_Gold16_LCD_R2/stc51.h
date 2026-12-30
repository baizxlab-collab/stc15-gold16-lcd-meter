#ifndef STC51_H
#define STC51_H
/* STC15W4K56S4 LQFP64S. SDCC MCS-51 SFR declarations. */
#define REG(name,addr) __sfr __at(addr) name
#define PIN(name,addr) __sbit __at(addr) name
REG(P0,0x80); REG(P1,0x90); REG(P2,0xa0); REG(P3,0xb0);
REG(P4,0xc0); REG(P5,0xc8); REG(P6,0xe8); REG(P7,0xf8);
REG(P0M1,0x93); REG(P0M0,0x94); REG(P1M1,0x91); REG(P1M0,0x92);
REG(P2M1,0x95); REG(P2M0,0x96); REG(P3M1,0xb1); REG(P3M0,0xb2);
REG(P4M1,0xb3); REG(P4M0,0xb4); REG(P5M1,0xc9); REG(P5M0,0xca);
REG(P6M1,0xcb); REG(P6M0,0xcc); REG(P7M1,0xe1); REG(P7M0,0xe2);
REG(TMOD,0x89); REG(TL0,0x8a); REG(TH0,0x8c); REG(AUXR,0x8e);
REG(T2L,0xd7); REG(T2H,0xd6); REG(SCON,0x98); REG(SBUF,0x99);
REG(P1ASF,0x9d); REG(ADC_CONTR,0xbc); REG(ADC_RES,0xbd); REG(ADC_RESL,0xbe);
PIN(EA,0xaf); PIN(ET0,0xa9); PIN(TR0,0x8c); PIN(TI,0x99);
PIN(ADC_CS,0x92); PIN(MOSI,0x93); PIN(MISO,0x94); PIN(SCK,0x95);
PIN(DRDY_N,0xb3); PIN(TOUCH_CS,0xb6); PIN(PSU_STOP,0xb7);
PIN(TOUCH_IRQ_N,0xb2);
PIN(FREQ_IN1,0xb4); PIN(FREQ_IN2,0xb5);
PIN(DAC_CS,0xc0); PIN(FF_N,0xc1); PIN(WR_N,0xc5); PIN(RD_N,0xc6);
PIN(LED_N,0xc8); PIN(BL,0xc9); PIN(RS,0xca); PIN(LCD_CS,0xcb);
PIN(BUZ,0xcd); PIN(MUX_EN,0xeb); PIN(LCD_RST,0xfc);
PIN(AC_MUX_A0,0xfd); PIN(AC_MUX_A1,0xfe); PIN(AC_MUX_A2,0xff);
void tick_isr(void) __interrupt(1);
#endif
