// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant). All rights reserved.
/* (V10.8.63; V10.9.56) MENU > DISPLAY > PANEL (lcd.c): A, M-VAVE's set-up on every unit; B the short sequence of
 * V10.8.62; switching runs the other's reset and sequence. The hardware calls
 * logged instead of sent. Built and run by CI (voice-user-check.yml) */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define FELUCCA_SCREEN_MIRROR 0
static uint32_t lg[4096], ln;
static void put(uint32_t v) { if (ln < 4096u) lg[ln++] = v; }
static void fm1_lcd_hw_init(void) { put(0x1000u); }
static void fm1_lcd_send_cmd(uint8_t c) { put(0x100u | c); }
static void fm1_lcd_send_data(const void *p, uint32_t n)
{
    uint32_t i;
    put(0x2000u | (n & 0xFFFu));
    for (i = 0; i < n && i < 16u; i++) put(((const uint8_t *)p)[i]);
}
static void fm1_lcd_wait(void) {}
static void fm1_lcd_deselect(void) {}
static void fm1_lcd_baud(uint32_t b) { put(0x3000u | b); }
static void fm1_lcd_backlight(uint32_t on) { put(0x4000u | on); }
#define lcd_spin lcd_spin_real
#include "../firmware/src/lcd.c"
#undef lcd_spin

/* (V10.9.56) M-VAVE's set-up as measured (Jake Handy, h1 0.3.1; Dinghy 0.6.1), and V10.8.62's short sequence (now B) */
static const uint8_t MV[] = {0x01, 0, 0x00, 1, 150, 0x28, 0, 0x00, 1, 100, 0x11, 0, 0x00, 1, 120,
    0xB2, 5, 0x0C, 0x0C, 0x0C, 0x00, 0x33, 0xB7, 1, 0x56, 0xBB, 1, 0x18, 0xC0, 1, 0x2C, 0xC2, 1, 0x01, 0xC3, 1, 0x1F,
    0xC4, 1, 0x20, 0xC6, 1, 0x0F, 0xD0, 2, 0xA6, 0xA1,
    0xE0, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,
    0xE1, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,
    0x36, 1, 0x00, 0x3A, 1, 0x55, 0xE7, 1, 0x00, 0x51, 1, 0xFF, 0x21, 0, 0x13, 0};
static const uint8_t SEQ62[] = {0x01, 0, 0x00, 1, 150, 0x11, 0, 0x00, 1, 120, 0x3A, 1, 0x55, 0x36, 1, 0x00, 0x21, 0, 0x13, 0};
static void init_of(const uint8_t *q, uint32_t n)
{
    uint32_t r, x;
    fm1_lcd_hw_init();
    for (r = 0; r < n; r += 2u + q[r + 1u]) {
        if (q[r] == 0x00u)
            continue;
        lcd_cmd(q[r]);
        for (x = 0; x < q[r + 1u]; x++)
            lcd_small[x] = q[r + 2u + x];
        if (q[r + 1u])
            lcd_data(lcd_small, q[r + 1u]);
    }
    fm1_lcd_baud(LCD_BAUD);
    lcd_fill(0, 0, 240, 240, 0);
    lcd_cmd(0x29);
}
/* menu_items.c lcd_panel_is_b, as it is */
static uint32_t lcd_panel_is_b_t(uint32_t mode, uint32_t id) { (void)id; return mode == 2u; }
static int check(const char *what, int ok) { printf("lcd: %-96s %s\n", what, ok ? "ok" : "FAIL"); return !ok; }
int main(void)
{
    static uint32_t a[4096], an, b[4096], bn;
    int bad = 0;
    bad += check("V10.9.56 A's sequence: M-VAVE's set-up, its order and values (the newer panels' colours)",
                 sizeof LCD_SEQ == sizeof MV && !memcmp(LCD_SEQ, MV, sizeof MV) && LCD_BAUD == 4u);
    bad += check("V10.9.56 B's sequence: V10.8.62's short one, byte for byte", sizeof LCD_SEQ_B == sizeof SEQ62 && !memcmp(LCD_SEQ_B, SEQ62, sizeof SEQ62));
    ln = 0; init_of(MV, sizeof MV); memcpy(a, lg, sizeof lg); an = ln;
    ln = 0; init_of(SEQ62, sizeof SEQ62); memcpy(b, lg, sizeof lg); bn = ln;
    ln = 0; lcd_init();
    bad += check("A's lcd_init: its stream (commands, data, 12 MHz, the clear, DISPON)", ln == an && !memcmp(a, lg, ln * 4u));
    ln = 0; lcd_panel_apply(0, 1);
    bad += check("A at boot: nothing more sent", ln == 0u);
    ln = 0; lcd_panel_apply(1, 1);
    bad += check("B: its own reset and short sequence (V10.8.62's stream)", ln == bn && !memcmp(b, lg, ln * 4u));
    ln = 0; lcd_panel_apply(1, 0);
    bad += check("B again: nothing (already sent)", ln == 0u);
    ln = 0; lcd_panel_apply(0, 0);
    bad += check("back to A: A's reset and sequence again", ln == an && !memcmp(a, lg, ln * 4u));
    bad += check("AUTO is A on every unit, the 0xB36014 ones too; B only asked", !lcd_panel_is_b_t(0, 0xB36014u) && !lcd_panel_is_b_t(1, 0) && lcd_panel_is_b_t(2, 0));
    printf(bad ? "lcd: %d FAILED\n" : "lcd: all ok\n", bad);
    return bad != 0;
}
