#include "gold.h"
/* ADS1220 signed 24-bit result. 2500000 / 2^23 = 78125 / 2^18.
 * Split at bit 8 so even negative full scale needs only 32-bit math. */
i32 to_uv(u32 raw, u8 gain_log2) {
    u8 neg = (raw & 0x800000UL) != 0;
    u32 v = neg ? (0x1000000UL - raw) : raw;
    v = (v >> 8) * 78125UL + (((v & 255UL) * 78125UL) >> 8);
    v = (v + (512UL << gain_log2)) >> (10 + gain_log2);
    return neg ? -(i32)v : (i32)v;
}
u8 reverse8(u8 v) {
    v = ((v & 0x55u) << 1) | ((v >> 1) & 0x55u);
    v = ((v & 0x33u) << 2) | ((v >> 2) & 0x33u);
    return (u8)((v << 4) | (v >> 4));
}
u16 dac_code(u8 r) {
    switch (r) {
    case 1: return 2621;  /* 100 mV */
    case 2: return 26214; /* 1 V */
    case 3: return 52429; /* 2 V */
    default: return 0;
    }
}
