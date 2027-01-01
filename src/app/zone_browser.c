/*
 * zone_browser.c - Zone selection browser for the RT-950 Pro
 *
 * Reads zone names from SPI flash at 0x00C000, 16-byte stride, 12 bytes used.
 * Address confirmed by dumping a physical radio: the ten OEM defaults
 * "ZoneOne".."ZoneTen" are stored there.
 * User selects with encoder + MENU, cancels with EXIT.
 */

#include "app/zone_browser.h"
#include "app/keypad.h"
#include "app/display.h"
#include "app/font.h"
#include "app/vfo.h"
#include "app/zone_map.h"
#include "drivers/lcd.h"
#include "drivers/spi.h"
#include "drivers/flash_layout.h"

/* State ---------------------------------------------------------------- */

static uint8_t active;
static uint8_t cursor;       /* 0=all channels, 1..FLASH_ZONE_MAX=zones */
static uint8_t selected;
static uint8_t save_error;
static uint8_t target_vfo;

void zone_browser_open(void)
{
    active = 1;
    target_vfo = (uint8_t)vfo_get_active();
    uint8_t current = zone_map_get_active(target_vfo);
    cursor = current == ZONE_MAP_ALL ? 0 : (uint8_t)(current + 1);
    selected = ZONE_MAP_SELECTION_CANCEL;
    save_error = 0;
}

void zone_browser_close(void)
{
    active = 0;
}

uint8_t zone_browser_is_active(void) { return active; }
uint8_t zone_browser_get_selected(void) { return selected; }

/* Flash read ----------------------------------------------------------- */

void zone_read_name(uint8_t index, char *buf)
{
    if (index >= FLASH_ZONE_MAX) {
        buf[0] = '\0';
        return;
    }

    uint8_t raw[FLASH_ZONE_NAME_SIZE];
    /* stride (16) and read length (12) differ — see flash_layout.h */
    uint32_t addr = FLASH_ADDR_ZONE_NAMES + (uint32_t)index * FLASH_ZONE_NAME_STRIDE;
    spi_flash_read(addr, raw, FLASH_ZONE_NAME_SIZE);

    /* Copy, converting 0xFF padding to NUL */
    uint8_t i;
    for (i = 0; i < FLASH_ZONE_NAME_SIZE; i++) {
        if (raw[i] == 0xFF || raw[i] == '\0') break;
        buf[i] = (char)raw[i];
    }
    buf[i] = '\0';
}

/* Input ---------------------------------------------------------------- */

void zone_browser_handle_key(uint8_t key)
{
    if (!active) return;

    if (key == KEY_C_MENU) {
        uint8_t zone = cursor == 0 ? ZONE_MAP_ALL : (uint8_t)(cursor - 1);
        if (zone_map_set_active(target_vfo, zone) != 0) {
            save_error = 1;
            return;
        }
        selected = zone;
        active = 0;
        return;
    }

    if (key == KEY_D_BAND || key == KEY_HASH) {
        selected = ZONE_MAP_SELECTION_CANCEL;
        active = 0;
        return;
    }
}

void zone_browser_handle_encoder(int8_t direction)
{
    if (!active) return;

    if (direction > 0 && cursor < FLASH_ZONE_MAX)
        cursor++;
    else if (direction < 0 && cursor > 0)
        cursor--;
}

/* Drawing -------------------------------------------------------------- */

void zone_browser_draw(void)
{
    if (!active) return;

    lcd_fill_rect(0, 0, LCD_WIDTH, 240, COLOR_BLACK);

    /* Header */
    font_draw_string(FONT_SMALL, 4, 4, "Zone Select", COLOR_YELLOW, COLOR_BLACK);
    lcd_fill_rect(0, 18, LCD_WIDTH, 1, COLOR_DARK_GRAY);

    /* "All channels" plus each of the ten named zones. */
    char name[FLASH_ZONE_NAME_SIZE + 1];
    uint16_t y = 24;

    for (uint8_t i = 0; i <= FLASH_ZONE_MAX; i++) {
        uint8_t is_sel = (i == cursor);
        uint16_t fg = is_sel ? COLOR_WHITE : COLOR_GRAY;
        uint16_t bg = is_sel ? COLOR_DARK_GRAY : COLOR_BLACK;

        if (is_sel)
            lcd_fill_rect(0, y, LCD_WIDTH, 16, bg);

        if (i == 0) {
            font_draw_string(FONT_SMALL, 30, y + 1, "All channels", fg, bg);
            y += 16;
            continue;
        }

        /* Zone number */
        char num[4];
        num[0] = (char)('0' + (i / 10));
        num[1] = (char)('0' + (i % 10));
        num[2] = '.';
        num[3] = '\0';
        if (num[0] == '0') num[0] = ' ';
        font_draw_string(FONT_SMALL, 4, y + 1, num, fg, bg);

        /* Zone name */
        zone_read_name((uint8_t)(i - 1), name);
        if (name[0] == '\0') {
            font_draw_string(FONT_SMALL, 30, y + 1, "(empty)",
                             COLOR_DARK_GRAY, bg);
        } else {
            font_draw_string(FONT_SMALL, 30, y + 1, name, fg, bg);
        }

        y += 16;
    }

    /* Footer */
    lcd_fill_rect(0, y + 4, LCD_WIDTH, 1, COLOR_DARK_GRAY);
    font_draw_string(FONT_SMALL, 4, y + 8,
                     save_error ? "Flash error - MENU retry" : "MENU=Select  EXIT=Back",
                     save_error ? COLOR_RED : COLOR_GRAY, COLOR_BLACK);
}
