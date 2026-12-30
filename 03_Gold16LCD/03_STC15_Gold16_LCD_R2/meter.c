#include "gold.h"
/* Set from a measured shorted-input baseline before bench qualification. */
#ifndef CHECK_ZERO_MV
#define CHECK_ZERO_MV 1201
#endif
enum { IDLE, SETTLE, CONVERT };
enum { FIRST, SUBJECT, LOW_END, HIGH_END, AMPS };
Panel view;
static u8 state, step, gain, discard, wait_ms;
static u16 when;
static i32 subject, low, out_mv;

static void safe(void) {
    stop_output();
    adc_off();
    write_dac(0);
    state = IDLE;
    view.armed = 0;
}
static void trip(u8 why) {
    safe();
    view.valid = view.held = view.log = 0;
    view.fault = why;
    view.changed = 1;
    alarm_on();
}
static void select_input(u16 now, u8 channel, u8 log2gain, u8 source) {
    gain = log2gain;
    if (tripped()) { trip(FF); return; }
    if (!route(channel, gain, source)) { trip(LINK); return; }
    discard = 1;
    wait_ms = (view.mode == OHMS && step == FIRST) ? 25 : 5;
    when = now;
    state = SETTLE;
}
static void begin_cycle(u16 now) {
    step = FIRST;
    if (view.mode == DCV) select_input(now,S1_V,2-view.range,0);
    else if (view.mode == DCI) select_input(now,DIFF,view.range ? 0 : 2,0);
    else if (view.mode == SUPPLY) select_input(now,S3_VOUT,0,0);
    else if (view.mode == CAL) select_input(now,S5_DAC,0,0);
    else if (view.armed) {
        adc_off();
        select_input(now,S2_R,0,0);
    } else state = IDLE;
}
static void publish(i32 a, i32 b) {
    if (!view.held) {
        view.value = a;
        view.second = b;
        view.valid = view.changed = 1;
    }
}
static u8 check_ok(void) {
    u16 mv = check_mv();
    return mv >= CHECK_ZERO_MV - 12 && mv <= CHECK_ZERO_MV + 12;
}
static void resistance(u16 now, i32 uv) {
    i32 na, ohm;
    u8 source = view.range ? 2 : 4; /* 50 or 250 uA */
    if (step == FIRST) {
        if (!check_ok() || uv < -10000L || uv > 20000L) { trip(LIVE); return; }
        step = SUBJECT;
        select_input(now,S2_R,0,source);
    } else if (uv < -2000L || uv > 1600000L) {
        trip(OVER);
    } else if (step == SUBJECT) {
        subject = uv < 0 ? 0 : uv;
        step = LOW_END;
        select_input(now,S7_LOW,0,source);
    } else if (step == LOW_END) {
        low = uv;
        step = HIGH_END;
        select_input(now,S8_HIGH,0,source);
    } else {
        adc_off();
        view.armed = 0;
        state = IDLE;
        /* R25 = 1k. A difference of 1 uV corresponds to 1 nA.
           R126/127 and 128||129 -> 4.165 Mohm to 1.25 V. */
        na = uv - low;
        if (view.range ? (na < 35000L || na > 65000L)
                       : (na < 175000L || na > 325000L)) { trip(BAD_REF); return; }
        na += (1250000L - subject) / 4165L;
        ohm = (subject * 1000L + na / 2) / na;
        if (ohm > (view.range ? 20000L : 2000L)) { trip(OVER); return; }
        publish(ohm,0);
    }
}
static void accept_sample(u16 now, i32 uv) {
    i32 x;
    if (view.mode == OHMS) { resistance(now,uv); return; }
    switch (view.mode) {
    case DCV:
        /* 1043.3k / 45.3k. Split before multiplying. */
        x = (uv / 1000L) * 10433L + ((uv % 1000L) * 10433L) / 1000L;
        x = (x + (x < 0 ? -226L : 226L)) / 453L;
        if (x < -100L || x > (view.range == 0 ? 2500L :
                               (view.range == 1 ? 7500L : 20000L))) { trip(OVER); return; }
        publish(x,0);
        break;
    case DCI:
        x = uv * 10L;
        if (x < -(view.range ? 3500000L : 300000L) ||
            x > (view.range ? 3500000L : 300000L)) { trip(OVER); return; }
        publish(x,0);
        break;
    case SUPPLY:
        if (uv < -5000L) { trip(OVER); return; }
        if (uv < 0) uv = 0;
        if (step == FIRST) {
            out_mv = (uv * 16L + 500L) / 1000L;
            if (out_mv > 12000L) { trip(OVER); return; }
            step = AMPS;
            select_input(now,S4_IOUT,0,0);
            return;
        }
        x = (uv + 700L) / 1400L;
        if (x > 1000L) { trip(OVER); return; }
        publish(out_mv,x);
        begin_cycle(now);
        return;
    default:
        publish((uv + 500L) / 1000L,0);
        break;
    }
    /* No channel change for DC or calibration. */
    when = now;
    state = SETTLE;
    wait_ms = 1;
}
static void change(u16 now, u8 key) {
    u8 n;
    safe();
    view.valid = view.held = view.log = 0;
    if (key == FUNC) {
        view.mode = (view.mode + 1) % MODES;
        view.range = (view.mode == DCI);
    } else if (key == RANGE) {
        n = view.mode == DCV ? 3 : (view.mode == CAL ? 4 : 2);
        if (view.mode != SUPPLY) view.range = (view.range+1) % n;
    } else view.armed = 1;
    if (view.mode == CAL) write_dac(dac_code(view.range));
    view.changed = 1;
    begin_cycle(now);
}
void meter_init(void) {
    safe();
    view.mode = DCV;
    view.range = 2;
    view.fault = view.valid = view.held = view.log = 0;
    view.changed = 1;
    begin_cycle(millis());
}
void meter_poll(u16 now, u8 key) {
    u32 raw;
    if (view.fault) return; /* reset only */
    if (tripped()) { trip(FF); return; }
    if (key == FUNC || key == RANGE ||
        (key == HOLD && view.mode == OHMS && !view.armed)) {
        change(now,key);
        return;
    }
    if (key == HOLD && view.mode != OHMS && view.valid) {
        view.held ^= 1;
        view.changed = 1;
    }
    if (key == RECORD && view.valid) view.log = 1;
    if (state == IDLE) return;
    if (state == SETTLE) {
        if ((u16)(now - when) < wait_ms) return;
        if (view.mode == OHMS && step == FIRST && !check_ok()) { trip(LIVE); return; }
        start_adc();
        if (ready()) { trip(LINK); return; } /* DRDY stuck low */
        when = now;
        state = CONVERT;
    } else {
        if ((u16)(now - when) >= 120) { trip(TIMEOUT); return; }
        if (!ready()) return;
        raw = read24();
        if (tripped()) { trip(FF); return; }
        if (discard) {
            discard = 0;
            state = SETTLE;
            when = now;
            wait_ms = 1;
            return;
        }
        if (raw == 0x800000UL || raw == 0x7fffffUL) { trip(OVER); return; }
        accept_sample(now,to_uv(raw,gain));
    }
}
