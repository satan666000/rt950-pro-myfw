#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "app/zone_map.h"
#include "drivers/flash_crc.h"
#include "drivers/flash_layout.h"

uint16_t channel_find_next_scannable(uint16_t start_ch, int8_t direction);
uint16_t channel_find_next_scannable_in_zone(uint16_t start_ch,
                                             int8_t direction,
                                             uint8_t zone);

static uint8_t flash[FLASH_TOTAL_SIZE];

void spi_flash_read(uint32_t addr, uint8_t *buf, uint16_t len)
{
    assert(addr + len <= sizeof(flash));
    memcpy(buf, &flash[addr], len);
}

void spi_flash_erase_4k(uint32_t addr)
{
    assert(addr % FLASH_SECTOR_SIZE == 0);
    assert(addr + FLASH_SECTOR_SIZE <= sizeof(flash));
    memset(&flash[addr], 0xFF, FLASH_SECTOR_SIZE);
}

void spi_flash_write_page(uint32_t addr, const uint8_t *buf, uint16_t len)
{
    assert(len <= FLASH_PAGE_SIZE);
    assert((addr / FLASH_PAGE_SIZE) == ((addr + len - 1) / FLASH_PAGE_SIZE));
    assert(addr + len <= sizeof(flash));
    for (uint16_t i = 0; i < len; i++)
        flash[addr + i] &= buf[i];
}

static void install_map(void)
{
    uint8_t *raw = &flash[FLASH_ADDR_ZONE_MEMBERSHIP];
    memset(raw, 0xFF, FLASH_SECTOR_SIZE);
    raw[0] = 'Z'; raw[1] = 'M'; raw[2] = 'A'; raw[3] = 'P';
    raw[4] = 1; raw[5] = ZONE_MAP_ZONE_COUNT;
    raw[6] = ZONE_MAP_CHANNEL_COUNT & 0xFF;
    raw[7] = ZONE_MAP_CHANNEL_COUNT >> 8;
    raw[8] = 2; raw[9] = 1; raw[10] = ZONE_MAP_ALL; raw[11] = 0;
    raw[ZONE_MAP_DATA_OFFSET + 1] = 0;
    raw[ZONE_MAP_DATA_OFFSET + 2] = 1;
    raw[ZONE_MAP_DATA_OFFSET + 3] = 0;
    crc16_ccitt_stamp(raw, ZONE_MAP_DATA_SIZE - 2);
}

static void set_scannable(uint16_t channel)
{
    uint32_t addr = (uint32_t)channel * CHANNEL_RECORD_SIZE;
    flash[addr] = 0x12;
    flash[addr + 15] = 4;
}

static void test_zone_map_load_and_persist(void)
{
    memset(flash, 0xFF, sizeof(flash));
    zone_map_init();
    assert(zone_map_get_active(0) == ZONE_MAP_ALL);
    assert(zone_map_get_channel(0) == ZONE_MAP_NO_ZONE);

    install_map();
    zone_map_init();
    assert(zone_map_get_active(0) == 2);
    assert(zone_map_get_active(1) == 1);
    assert(zone_map_get_channel(1) == 0);
    assert(zone_map_get_channel(2) == 1);
    assert(zone_map_get_channel(ZONE_MAP_CHANNEL_COUNT) == ZONE_MAP_NO_ZONE);

    assert(zone_map_set_active(0, 4) == 0);
    assert(zone_map_get_active(0) == 4);
    zone_map_init();
    assert(zone_map_get_active(0) == 4);
    assert(zone_map_set_active(0, ZONE_MAP_ZONE_COUNT) == -1);

    flash[FLASH_ADDR_ZONE_MEMBERSHIP + ZONE_MAP_DATA_SIZE - 1] ^= 1;
    zone_map_init();
    assert(zone_map_get_active(0) == ZONE_MAP_ALL);
    assert(zone_map_get_channel(1) == ZONE_MAP_NO_ZONE);
}

static void test_scanner_zone_filter(void)
{
    memset(flash, 0xFF, 0x8000);
    install_map();
    zone_map_init();
    set_scannable(1);
    set_scannable(2);
    set_scannable(3);
    set_scannable(4);

    assert(channel_find_next_scannable_in_zone(0, 1, 0) == 1);
    assert(channel_find_next_scannable_in_zone(1, 1, 0) == 3);
    assert(channel_find_next_scannable_in_zone(3, 1, 0) == 1);
    assert(channel_find_next_scannable_in_zone(0, 1, 1) == 2);
    assert(channel_find_next_scannable_in_zone(0, 1, 2) == 0xFFFF);
    assert(channel_find_next_scannable_in_zone(0, 1, ZONE_MAP_ALL) == 1);
    assert(channel_find_next_scannable(0, 1) == 1);
}

int main(void)
{
    test_zone_map_load_and_persist();
    test_scanner_zone_filter();
    return 0;
}
