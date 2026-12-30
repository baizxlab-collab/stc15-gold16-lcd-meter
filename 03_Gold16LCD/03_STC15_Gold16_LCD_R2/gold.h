#ifndef GOLD16_H
#define GOLD16_H
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef int32_t i32;
typedef uint32_t u32;
enum { DCV, DCI, OHMS, SUPPLY, CAL, MODES };
enum { NORMAL, FF, TIMEOUT, LIVE, OVER, BAD_REF, LINK };
enum { S1_V, S2_R, S3_VOUT, S4_IOUT, S5_DAC, S6_AC, S7_LOW, S8_HIGH, DIFF };
enum { FUNC=1, RANGE=2, HOLD=4, RECORD=8 };
typedef struct {
    u8 mode, range, fault, valid, held, armed, changed, log;
    i32 value, second; /* mV, uA, ohm, or supply pair mV/mA */
} Panel;
extern Panel view;
void meter_init(void);
void meter_poll(u16 now, u8 event);
i32 to_uv(u32 raw, u8 gain_log2);
u8 reverse8(u8 v);
u16 dac_code(u8 range);
/* Board library. Clock is 24 MHz. Times are modulo 65536 ms. */
void board_init(void);
u16 millis(void);
void delay_ms(u16 n);
u8 key_event(u16 now);
u8 tripped(void);
void alarm_on(void);
void stop_output(void);
void analog_init(void);
void adc_off(void);
u8 route(u8 ch, u8 gain_log2, u8 idac);
u16 check_mv(void);
void start_adc(void);
u8 ready(void);
u32 read24(void);
void write_dac(u16 val);
void uart_line(const char *s);
void lcd_init(void);
void lcd_row(u8 row, const char *s, u16 color);
void lcd_button_bar(void);
void touch_init(void);
u8 touch_event(u16 now);
#endif

