#include "gold.h"
#include "stc51.h"

/* MRB2801 default module is the resistive XPT2046 version.
 * The controller shares SPI with ADS1220 and DAC80501.  Only the
 * foreground owns the three chip selects, so the touch reader keeps both
 * analog selects inactive while it samples.  These limits are starting
 * values for the common 2.8 inch panel and should be refined with the
 * on-screen calibration points on the assembled module. */
#ifndef TOUCH_X_MIN
#define TOUCH_X_MIN 180u
#endif
#ifndef TOUCH_X_MAX
#define TOUCH_X_MAX 3900u
#endif
#ifndef TOUCH_Y_MIN
#define TOUCH_Y_MIN 180u
#endif
#ifndef TOUCH_Y_MAX
#define TOUCH_Y_MAX 3900u
#endif
/* The MRB2801 is used in landscape (ILI9341 MADCTL 0x28).  In this
 * orientation XPT2046's raw axes are exchanged, with no mirror operation.
 * These switches make a board-specific orientation change a one-line build
 * option after the first real touch test. */
#ifndef TOUCH_SWAP_AXES
#define TOUCH_SWAP_AXES 1
#endif
#ifndef TOUCH_INVERT_X
#define TOUCH_INVERT_X 0
#endif
#ifndef TOUCH_INVERT_Y
#define TOUCH_INVERT_Y 0
#endif

#ifndef GOLD_TOUCH_TRACE
static u8 touch_transfer(u8 out) {
    u8 i, in = 0;
    for (i=0; i<8; ++i) {
        MOSI = (out & 0x80) != 0;
        out <<= 1;
        /* XPT2046 samples DIN on the rising edge and shifts DOUT on the
         * falling edge.  Keep the command bit valid before raising SCK. */
        SCK = 1;
        __asm nop
              nop
              nop
        __endasm;
        SCK = 0;
        __asm nop
              nop
        __endasm;
        in = (in << 1) | MISO;
    }
    return in;
}

static u16 touch_read12(u8 command) {
    u16 v;
    touch_transfer(command);
    v = (u16)touch_transfer(0) << 5;
    v |= touch_transfer(0) >> 3;
    return v & 0x0fffu;
}

#endif

static u16 map_axis(u16 raw, u16 lo, u16 hi, u16 size) {
    u32 span;
    if (raw <= lo) return 0;
    if (raw >= hi) return size-1;
    span = (u32)(raw-lo) * (size-1u);
    return (u16)(span/(u32)(hi-lo));
}

static u8 read_xy(u16 *x, u16 *y) {
    u16 x1, y1, x2, y2;
    u16 sx, sy;
    if (TOUCH_IRQ_N) return 0;
    ADC_CS = 1;
    DAC_CS = 1;
    TOUCH_CS = 0;
    x1 = touch_read12(0xd0); /* X position */
    y1 = touch_read12(0x90); /* Y position */
    x2 = touch_read12(0xd0);
    y2 = touch_read12(0x90);
    TOUCH_CS = 1;
    if (TOUCH_IRQ_N) return 0;
    /* Reject a noisy contact instead of generating a random key event. */
    if ((u16)(x1 > x2 ? x1-x2 : x2-x1) > 180u) return 0;
    if ((u16)(y1 > y2 ? y1-y2 : y2-y1) > 180u) return 0;
    /* Select the source axis before scaling to the 320 x 240 display. */
    x1 = (u16)(((u32)x1+x2)>>1);
    y1 = (u16)(((u32)y1+y2)>>1);
#if TOUCH_SWAP_AXES
    sx = map_axis(y1,TOUCH_Y_MIN,TOUCH_Y_MAX,320u);
    sy = map_axis(x1,TOUCH_X_MIN,TOUCH_X_MAX,240u);
#else
    sx = map_axis(x1,TOUCH_X_MIN,TOUCH_X_MAX,320u);
    sy = map_axis(y1,TOUCH_Y_MIN,TOUCH_Y_MAX,240u);
#endif
#if TOUCH_INVERT_X
    sx = 319u-sx;
#endif
#if TOUCH_INVERT_Y
    sy = 239u-sy;
#endif
    *x=sx; *y=sy;
    return 1;
}

void touch_init(void) {
    TOUCH_CS = 1;
}

/* Four touch buttons occupy the lower part of the landscape LCD.
 * Returning the same event codes as the physical keys keeps the measurement
 * state machine and its safety handling in one place. */
u8 touch_event(u16 now) {
    static u8 down;
    static u16 since;
    u16 x, y;
    u8 event = 0;
    if (!read_xy(&x,&y)) {
        down = 0;
        return 0;
    }
    if (!down) {
        down = 1;
        since = now;
        return 0;
    }
    if (down == 2) return 0;
    if ((u16)(now-since) < 35u) return 0;
    /* One event per press.  A release is required before another event. */
    down = 2;
    if (y < 208u) return 0;
    if (x < 80u) event = FUNC;
    else if (x < 160u) event = RANGE;
    else if (x < 240u) event = HOLD;
    else event = RECORD;
    return event;
}
