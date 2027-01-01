#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "app/satellite.h"
#include "app/vfo.h"
#include "drivers/flash_crc.h"
#include "drivers/flash_layout.h"

typedef struct {
    uint32_t freq;
    uint32_t offset;
    uint8_t direction;
    uint8_t tx_tone;
    uint8_t rx_tone;
} test_vfo_t;

static test_vfo_t state[VFO_COUNT];
static uint8_t config_flash[FLASH_SECTOR_SIZE];

void spi_flash_read(uint32_t addr, uint8_t *buf, uint16_t len)
{
    assert(addr == FLASH_ADDR_SATELLITE_CONFIG);
    assert(len <= sizeof(config_flash));
    memcpy(buf, config_flash, len);
}

void vfo_set_offset_dir(radio_vfo_t vfo, uint8_t dir)
{
    state[vfo].direction = dir;
}

void vfo_set_offset_freq(radio_vfo_t vfo, uint32_t hz)
{
    state[vfo].offset = hz;
}

void vfo_set_frequency(radio_vfo_t vfo, uint32_t hz)
{
    state[vfo].freq = hz;
}

void vfo_set_modulation(radio_vfo_t vfo, uint8_t mod)
{
    (void)vfo;
    (void)mod;
}

void vfo_set_bandwidth(radio_vfo_t vfo, uint8_t bandwidth)
{
    (void)vfo;
    (void)bandwidth;
}

void vfo_set_ctcss_rx(radio_vfo_t vfo, uint8_t tone)
{
    state[vfo].rx_tone = tone;
}

void vfo_clear_tone(radio_vfo_t vfo)
{
    state[vfo].tx_tone = 0xFF;
}

void vfo_set_ctcss_tx(radio_vfo_t vfo, uint8_t tone)
{
    state[vfo].tx_tone = tone;
}

static void write_u32le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static void test_config_load(void)
{
    memset(config_flash, 0xFF, sizeof(config_flash));
    satellite_init();
    assert(strcmp(satellite_get(0)->name, "ISS VOICE") == 0);

    const uint16_t crc_offset = SATELLITE_CONFIG_DATA_SIZE - 2;
    config_flash[0] = 'R';
    config_flash[1] = 'T';
    config_flash[2] = '9';
    config_flash[3] = '5';
    config_flash[4] = SATELLITE_CONFIG_VERSION;
    config_flash[5] = SATELLITE_PRESET_COUNT;
    config_flash[6] = 0;
    config_flash[7] = 0;

    for (uint8_t i = 0; i < SATELLITE_PRESET_COUNT; i++) {
        const sat_preset_t *preset = satellite_get(i);
        uint8_t *record =
            &config_flash[SATELLITE_CONFIG_HEADER_SIZE +
                          (uint16_t)i * SATELLITE_CONFIG_RECORD_SIZE];
        memset(record, 0xFF, SATELLITE_CONFIG_RECORD_SIZE);
        memcpy(record, preset->name, strlen(preset->name));
        write_u32le(&record[12], preset->down_hz);
        write_u32le(&record[16], preset->up_hz);
        record[20] = preset->modulation;
        record[21] = preset->bandwidth;
        record[22] = preset->ctcss_tx_idx;
    }

    uint8_t *first = &config_flash[SATELLITE_CONFIG_HEADER_SIZE];
    memset(first, 0xFF, 12);
    memcpy(first, "LOCAL ISS", 9);
    write_u32le(&first[12], 439000000U);
    config_flash[crc_offset] =
        (uint8_t)(crc16_ccitt(config_flash, crc_offset) >> 8);
    config_flash[crc_offset + 1] =
        (uint8_t)crc16_ccitt(config_flash, crc_offset);

    satellite_init();
    assert(strcmp(satellite_get(0)->name, "LOCAL ISS") == 0);
    assert(satellite_get(0)->down_hz == 439000000U);

    config_flash[crc_offset] ^= 1;
    satellite_init();
    assert(strcmp(satellite_get(0)->name, "ISS VOICE") == 0);
}

int main(void)
{
    test_config_load();

    memset(config_flash, 0xFF, sizeof(config_flash));
    satellite_init();
    assert(satellite_count() == SATELLITE_PRESET_COUNT);
    assert(satellite_get(satellite_count()) == 0);
    assert(satellite_current_index(RADIO_VFO_A) == 0xFF);

    assert(satellite_tune(RADIO_VFO_A, 3) == 0);
    assert(state[RADIO_VFO_A].freq == 436795000U);
    assert(state[RADIO_VFO_A].direction == 2);
    assert(state[RADIO_VFO_A].tx_tone == 0);
    assert(satellite_current_index(RADIO_VFO_A) == 3);

    assert(satellite_tune(RADIO_VFO_B, 4) == 0);
    assert(state[RADIO_VFO_B].freq == 145960000U);
    assert(state[RADIO_VFO_B].tx_tone == 0);
    satellite_doppler_step(RADIO_VFO_A, 2);
    assert(state[RADIO_VFO_A].freq == 436796000U);
    assert(state[RADIO_VFO_A].offset == 290947000U);
    assert(state[RADIO_VFO_B].freq == 145960000U);
    assert(satellite_doppler_steps(RADIO_VFO_A) == 2);
    assert(satellite_doppler_steps(RADIO_VFO_B) == 0);

    satellite_doppler_step(RADIO_VFO_A, 127);
    assert(satellite_doppler_steps(RADIO_VFO_A) == 40);
    assert(state[RADIO_VFO_A].freq == 436815000U);

    assert(satellite_tune(RADIO_VFO_C, 6) == 0);
    assert(state[RADIO_VFO_C].direction == 0);
    assert(state[RADIO_VFO_C].tx_tone == 0xFF);
    assert(satellite_tune((radio_vfo_t)3, 0) == -1);
    satellite_doppler_step((radio_vfo_t)3, 1);
    assert(satellite_doppler_steps((radio_vfo_t)3) == 0);

    return 0;
}
