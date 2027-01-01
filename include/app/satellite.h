/*
 * satellite.h - Amateur satellite presets (ISS etc.) with manual Doppler.
 *
 * Tunes a VFO to the satellite downlink and sets the uplink through the
 * TX offset (cross-band). Doppler is stepped manually (+/-) around the
 * nominal downlink; no orbit prediction is done on the radio.
 */

#ifndef APP_SATELLITE_H
#define APP_SATELLITE_H

#include <stdint.h>
#include "app/radio.h"

#define SATELLITE_PRESET_COUNT 7
#define SATELLITE_CONFIG_VERSION 1
#define SATELLITE_CONFIG_HEADER_SIZE 8
#define SATELLITE_CONFIG_RECORD_SIZE 24
#define SATELLITE_CONFIG_DATA_SIZE \
    (SATELLITE_CONFIG_HEADER_SIZE + \
     SATELLITE_PRESET_COUNT * SATELLITE_CONFIG_RECORD_SIZE + 2)

typedef struct {
    const char *name;
    uint32_t    down_hz;     /* satellite -> radio (RX) */
    uint32_t    up_hz;       /* radio -> satellite (TX), 0 = receive only */
    uint8_t     modulation;  /* radio_mod_t */
    uint8_t     bandwidth;   /* 0=narrow, 1=wide */
    uint8_t     ctcss_tx_idx;/* 0xFF = none */
} sat_preset_t;

/* Load custom presets from SPI flash, falling back to built-in defaults. */
void satellite_init(void);

uint8_t             satellite_count(void);
const sat_preset_t *satellite_get(uint8_t idx);
/* Returns 0xFF when no preset is active; Doppler steps are 500 Hz each. */
uint8_t             satellite_current_index(radio_vfo_t vfo);
int8_t              satellite_doppler_steps(radio_vfo_t vfo);

/* Load preset idx onto vfo. Returns 0 on success, -1 on bad index. */
int satellite_tune(radio_vfo_t vfo, uint8_t idx);

/* Shift RX (and TX opposite) by steps * 500 Hz to follow Doppler. */
void satellite_doppler_step(radio_vfo_t vfo, int8_t steps);

#endif /* APP_SATELLITE_H */
