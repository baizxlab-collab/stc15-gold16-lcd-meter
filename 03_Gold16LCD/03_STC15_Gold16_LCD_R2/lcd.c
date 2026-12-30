#include "gold.h"
#include "stc51.h"
/* Compact 5 x 7 column font, ordered 0-9 then A-Z, dash, dot, space, m, u. */
static const u8 __code font[][5] = {
 {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},
 {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
 {54,73,73,73,54},{6,73,73,41,30},
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
 {7,8,112,8,7},{97,81,73,69,67},{8,8,8,8,8},{0,96,96,0,0},{0,0,0,0,0},
 {124,4,120,4,120},{60,64,64,32,124}
};
/* U14 pins 6..13 = DB0..DB7 = P0.7..P0.0, pins 14..21 = P2.7..P2.0.
 * On this LQFP64S, U1 pins 2..4 continue P0 after the pin-number wrap.
 * Keep P5.0 (alarm), P6.0 (analog mux) and P7 untouched by data writes. */
#ifndef GOLD_LCD_TRACE
#define STROBE() do {WR_N=0; __asm nop __endasm; WR_N=1;} while (0)
#endif
static void bus16(u16 v) {
    P2 = reverse8((u8)(v >> 8));
    P0 = reverse8((u8)v);
}
/* During a solid fill the data lines do not change between WR edges. */
static void solid(u16 n, u16 color) {
    bus16(color);
    while (n--) { STROBE(); }
}
static void write16(u16 v) { bus16(v); STROBE(); }
static void byte8(u8 v) { write16((u16)v); }
static void cmd(u8 v) { RS=0; byte8(v); RS=1; }
static void window(u16 x, u16 y, u16 w, u16 h) {
    cmd(0x2a);
    byte8(x>>8); byte8((u8)x); x+=w-1;
    byte8(x>>8); byte8((u8)x);
    cmd(0x2b);
    byte8(y>>8); byte8((u8)y); y+=h-1;
    byte8(y>>8); byte8((u8)y);
    cmd(0x2c);
}
void lcd_init(void) {
    BL=1; LCD_CS=1; RD_N=1; WR_N=1; LCD_RST=0;
    delay_ms(20);
    LCD_RST=1; delay_ms(130);
    LCD_CS=0;
    /* The standard ILI9341 power/gamma sequence used by the MRB2801 demo. */
    cmd(1); delay_ms(150);
    cmd(0xcf); byte8(0x00); byte8(0xc1); byte8(0x30);
    cmd(0xed); byte8(0x64); byte8(0x03); byte8(0x12); byte8(0x81);
    cmd(0xe8); byte8(0x85); byte8(0x10); byte8(0x7a);
    cmd(0xcb); byte8(0x39); byte8(0x2c); byte8(0x00); byte8(0x34); byte8(0x02);
    cmd(0xf7); byte8(0x20);
    cmd(0xea); byte8(0x00); byte8(0x00);
    cmd(0xc0); byte8(0x1b);
    cmd(0xc1); byte8(0x00);
    cmd(0xc5); byte8(0x30); byte8(0x30);
    cmd(0xc7); byte8(0xb7);
    cmd(0x36); byte8(0x28);
    cmd(0x3a); byte8(0x55);
    cmd(0xb1); byte8(0x00); byte8(0x1a);
    cmd(0xb6); byte8(0x0a); byte8(0xa2);
    cmd(0xf2); byte8(0x00);
    cmd(0x26); byte8(0x01);
    cmd(0xe0);
    byte8(0x0f); byte8(0x2a); byte8(0x28); byte8(0x08); byte8(0x0e);
    byte8(0x08); byte8(0x54); byte8(0xa9); byte8(0x43); byte8(0x0a);
    byte8(0x0f); byte8(0x00); byte8(0x00); byte8(0x00); byte8(0x00);
    cmd(0xe1);
    byte8(0x00); byte8(0x15); byte8(0x17); byte8(0x07); byte8(0x11);
    byte8(0x06); byte8(0x2b); byte8(0x56); byte8(0x3c); byte8(0x05);
    byte8(0x10); byte8(0x0f); byte8(0x3f); byte8(0x3f); byte8(0x0f);
    cmd(0x11); delay_ms(120);
    /* Landscape 320 x 240.  MRB2801 uses the ILI9341 16-bit bus. */
    cmd(0x36); byte8(0x28);
    cmd(0x3a); byte8(0x55);
    window(0,0,320,240);
    /* Each horizontal band covers 320 x 60 pixels. Keep output inhibited. */
    solid(19200u,0xf800);
    solid(19200u,0x07e0);
    solid(19200u,0x001f);
    solid(19200u,0xffff);
    cmd(0x29); LCD_CS=1;
    uart_line("LCD BARS SENT");
    delay_ms(1100);
    LCD_CS=0;
    window(0,0,320,240);
    solid(38400u,0);
    solid(38400u,0);
    LCD_CS=1;
}
static u8 index_of(char c) {
    if (c>='0' && c<='9') return c-'0';
    if (c>='A' && c<='Z') return c-'A'+10;
    if (c=='m') return 39;
    if (c=='u') return 40;
    return c=='-' ? 36 : (c=='.' ? 37 : 38);
}
static void glyph_at(u16 x, u16 y, char c, u16 color) {
    u8 j,k,mask;
    u8 g=index_of(c);
    window(x,y,10,14);
    for (j=0;j<14;j++) {
        mask=1u<<(j>>1);
        for (k=0;k<5;k++) {
            bus16((font[g][k]&mask) ? color : 0);
            STROBE();
            STROBE();
        }
    }
}
static void text_at(u16 x, u16 y, const char *s, u16 color) {
    while (*s && x<=310u) {
        glyph_at(x,y,*s++,color);
        x += 12;
    }
}
static void fill_rect(u16 x, u16 y, u16 w, u16 h, u16 color) {
    window(x,y,w,h);
    while (h--) solid(w,color);
}
void lcd_button_bar(void) {
    static const u16 colors[4] = {0x001f,0x07e0,0xf800,0xfd20};
    u8 i;
    LCD_CS=0;
    for (i=0;i<4;i++) fill_rect((u16)i*80u,208,80,32,colors[i]);
    text_at(15,216,"FUNC",0xffff);
    text_at(91,216,"RANGE",0xffff);
    text_at(175,216,"HOLD",0xffff);
    text_at(259,216,"SEND",0xffff);
    LCD_CS=1;
}
void lcd_row(u8 row, const char *s, u16 color) {
    static char cache[8][19];
    static u16 colors[8];
    u8 i;
    char c;
    LCD_CS=0;
    for (i=0;i<19;i++) {
        c=*s ? *s++ : ' ';
        if (cache[row][i]==c && colors[row]==color) continue;
        if (!cache[row][i] && c==' ') continue;
        cache[row][i]=c;
        glyph_at(6+i*12,6+(u16)row*25,c,color);
    }
    colors[row]=color;
    LCD_CS=1;
}
