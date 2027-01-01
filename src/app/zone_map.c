/*
 * zone_map.c - CRC-protected channel membership and per-VFO zone selection
 */

#include "app/zone_map.h"
#include "drivers/flash_crc.h"
#include "drivers/flash_layout.h"
#include "drivers/spi.h"

#include <string.h>

#define ZONE_MAP_VERSION 1
#define ZONE_MAP_VFO_COUNT 3

static uint8_t channel_zones[ZONE_MAP_CHANNEL_COUNT];
static uint8_t active_zones[ZONE_MAP_VFO_COUNT];
static uint8_t zone_record[ZONE_MAP_DATA_SIZE];
static uint8_t zone_sector[FLASH_SECTOR_SIZE];

static void reset_map(void)
{
    memset(channel_zones, ZONE_MAP_NO_ZONE, sizeof(channel_zones));
    memset(active_zones, ZONE_MAP_ALL, sizeof(active_zones));
}

void zone_map_init(void)
{
    uint16_t crc_offset = ZONE_MAP_DATA_SIZE - 2;
    static const uint8_t magic[4] = { 'Z', 'M', 'A', 'P' };

    reset_map();
    spi_flash_read(FLASH_ADDR_ZONE_MEMBERSHIP, zone_record,
                   sizeof(zone_record));

    if (memcmp(zone_record, magic, sizeof(magic)) != 0 ||
        zone_record[4] != ZONE_MAP_VERSION ||
        zone_record[5] != ZONE_MAP_ZONE_COUNT ||
        zone_record[6] != (ZONE_MAP_CHANNEL_COUNT & 0xFF) ||
        zone_record[7] != (ZONE_MAP_CHANNEL_COUNT >> 8) ||
        zone_record[11] != 0 ||
        crc16_ccitt(zone_record, crc_offset) !=
            ((uint16_t)zone_record[crc_offset] << 8 |
             zone_record[crc_offset + 1]))
        return;

    for (uint8_t i = 0; i < ZONE_MAP_VFO_COUNT; i++) {
        if (zone_record[8 + i] != ZONE_MAP_ALL &&
            zone_record[8 + i] >= ZONE_MAP_ZONE_COUNT)
            return;
    }
    for (uint16_t i = 0; i < ZONE_MAP_CHANNEL_COUNT; i++) {
        uint8_t zone = zone_record[ZONE_MAP_DATA_OFFSET + i];
        if (zone != ZONE_MAP_NO_ZONE && zone >= ZONE_MAP_ZONE_COUNT)
            return;
    }

    memcpy(active_zones, &zone_record[8], sizeof(active_zones));
    memcpy(channel_zones, &zone_record[ZONE_MAP_DATA_OFFSET],
           sizeof(channel_zones));
}

uint8_t zone_map_get_channel(uint16_t channel)
{
    if (channel >= ZONE_MAP_CHANNEL_COUNT)
        return ZONE_MAP_NO_ZONE;
    return channel_zones[channel];
}

uint8_t zone_map_get_active(uint8_t vfo)
{
    if (vfo >= ZONE_MAP_VFO_COUNT)
        return ZONE_MAP_ALL;
    return active_zones[vfo];
}

static int persist_map(void)
{
    static const uint8_t magic[4] = { 'Z', 'M', 'A', 'P' };
    uint16_t crc_offset = ZONE_MAP_DATA_SIZE - 2;

    spi_flash_read(FLASH_ADDR_ZONE_MEMBERSHIP, zone_sector,
                   sizeof(zone_sector));
    memset(zone_sector, 0, ZONE_MAP_DATA_SIZE);
    memcpy(zone_sector, magic, sizeof(magic));
    zone_sector[4] = ZONE_MAP_VERSION;
    zone_sector[5] = ZONE_MAP_ZONE_COUNT;
    zone_sector[6] = ZONE_MAP_CHANNEL_COUNT & 0xFF;
    zone_sector[7] = ZONE_MAP_CHANNEL_COUNT >> 8;
    memcpy(&zone_sector[8], active_zones, sizeof(active_zones));
    memcpy(&zone_sector[ZONE_MAP_DATA_OFFSET], channel_zones,
           sizeof(channel_zones));
    crc16_ccitt_stamp(zone_sector, crc_offset);

    spi_flash_erase_4k(FLASH_ADDR_ZONE_MEMBERSHIP);
    for (uint32_t offset = 0; offset < FLASH_SECTOR_SIZE;
         offset += FLASH_PAGE_SIZE)
        spi_flash_write_page(FLASH_ADDR_ZONE_MEMBERSHIP + offset,
                             &zone_sector[offset], FLASH_PAGE_SIZE);

    spi_flash_read(FLASH_ADDR_ZONE_MEMBERSHIP, zone_record,
                   sizeof(zone_record));
    return memcmp(zone_sector, zone_record, sizeof(zone_record)) == 0 ? 0 : -1;
}

int zone_map_set_active(uint8_t vfo, uint8_t zone)
{
    if (vfo >= ZONE_MAP_VFO_COUNT ||
        (zone != ZONE_MAP_ALL && zone >= ZONE_MAP_ZONE_COUNT))
        return -1;

    uint8_t previous = active_zones[vfo];
    active_zones[vfo] = zone;
    if (persist_map() != 0) {
        active_zones[vfo] = previous;
        return -1;
    }
    return 0;
}
