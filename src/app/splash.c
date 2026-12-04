/*
 * splash.c - Boot splash (own branding, drawn from text; no SPI flash image)
 */

#include "app/splash.h"
#include "drivers/lcd.h"
#include "branding.h"

extern void delay_ms(uint32_t ms);

#define SPLASH_DEFAULT_DELAY_MS  1000
#define SPLASH_BG  0x0000
#define SPLASH_FG  0xFFFF

void splash_show(void)
{
    splash_show_with_delay(SPLASH_DEFAULT_DELAY_MS);
}

void splash_show_with_delay(uint16_t ms)
{
    lcd_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, SPLASH_BG);
    lcd_draw_string_2x((LCD_WIDTH - 16 * FW_NAME_LEN) / 2, 120,
                       FW_NAME, SPLASH_FG, SPLASH_BG);
    lcd_draw_string((LCD_WIDTH - 8 * FW_TAG_LEN) / 2, 150,
                    FW_TAGLINE, SPLASH_FG, SPLASH_BG);
    lcd_draw_string((LCD_WIDTH - 8 * FW_VER_LEN) / 2, 170,
                    FW_VERSION, SPLASH_FG, SPLASH_BG);

    uint16_t hold = (ms == 0) ? SPLASH_DEFAULT_DELAY_MS : ms;
    delay_ms(hold);
}