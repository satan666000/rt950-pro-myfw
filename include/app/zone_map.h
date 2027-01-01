/*
 * zone_map.h - Persistent channel-to-zone assignments for the RT-950 Pro
 */

#ifndef APP_ZONE_MAP_H
#define APP_ZONE_MAP_H

#include <stdint.h>

#define ZONE_MAP_ZONE_COUNT       10
#define ZONE_MAP_CHANNEL_COUNT    990
#define ZONE_MAP_ALL              0xFF
#define ZONE_MAP_NO_ZONE          0xFF
#define ZONE_MAP_DATA_OFFSET      12
#define ZONE_MAP_DATA_SIZE        (ZONE_MAP_DATA_OFFSET + \
                                   ZONE_MAP_CHANNEL_COUNT + 2)
#define ZONE_MAP_SELECTION_CANCEL 0xFE

/* Load the CRC-protected table; invalid or erased data means no assignments. */
void zone_map_init(void);

uint8_t zone_map_get_channel(uint16_t channel);
uint8_t zone_map_get_active(uint8_t vfo);

/* Select a zone (0-9) or ZONE_MAP_ALL for a VFO; returns -1 on flash verify failure. */
int zone_map_set_active(uint8_t vfo, uint8_t zone);

#endif
