/* satellite.c - Satellite presets and manual Doppler tracking */

#include "app/satellite.h"
#include "app/vfo.h"
#include "drivers/flash_crc.h"
#include "drivers/flash_layout.h"
#include "drivers/spi.h"

#include <string.h>

#define DOPPLER_STEP_HZ   500
#define DOPPLER_MAX_STEPS 40   /* +/-20 kHz covers 70cm LEO passes */

/* Frequencies are nominal; verify current ones at amsat.org / ariss.org */
static const sat_preset_t default_presets[SATELLITE_PRESET_COUNT] = {
    { "ISS VOICE",  437800000, 145990000, RADIO_MOD_FM, 1, 0 },    /* 67.0 Hz */
    { "ISS SSTV",   145800000, 0,         RADIO_MOD_FM, 1, 0xFF },
    { "ISS APRS",   145825000, 145825000, RADIO_MOD_FM, 1, 0xFF }, /* 1200 bd packet */
    { "SO-50",      436795000, 145850000, RADIO_MOD_FM, 1, 0 },    /* 67.0 Hz; no 74.4 Hz activation burst */
    { "AO-91",      145960000, 435250000, RADIO_MOD_FM, 1, 0 },    /* 67.0 Hz */
    { "NOAA-15",    137620000, 0,         RADIO_MOD_FM, 1, 0xFF }, /* APT weather */
    { "NOAA-19",    137100000, 0,         RADIO_MOD_FM, 1, 0xFF },
};

static sat_preset_t presets[SATELLITE_PRESET_COUNT];
static char preset_names[SATELLITE_PRESET_COUNT][13];
static int8_t doppler_steps[VFO_COUNT];
static uint8_t cur_idx[VFO_COUNT] = { 0xFF, 0xFF, 0xFF };

static uint32_t read_u32le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int valid_frequency(uint32_t hz)
{
    return hz >= 1000000U && hz <= 999999999U;
}

void satellite_init(void)
{
    static const uint8_t magic[4] = { 'R', 'T', '9', '5' };
    uint8_t raw[SATELLITE_CONFIG_DATA_SIZE];
    char names[SATELLITE_PRESET_COUNT][13];
    sat_preset_t loaded[SATELLITE_PRESET_COUNT];
    const uint16_t crc_offset = SATELLITE_CONFIG_DATA_SIZE - 2;

    memcpy(presets, default_presets, sizeof(presets));
    memset(doppler_steps, 0, sizeof(doppler_steps));
    memset(cur_idx, 0xFF, sizeof(cur_idx));

    spi_flash_read(FLASH_ADDR_SATELLITE_CONFIG, raw, sizeof(raw));
    if (memcmp(raw, magic, sizeof(magic)) != 0 ||
        raw[4] != SATELLITE_CONFIG_VERSION ||
        raw[5] != SATELLITE_PRESET_COUNT ||
        crc16_ccitt(raw, crc_offset) !=
            ((uint16_t)raw[crc_offset] << 8 | raw[crc_offset + 1]))
        return;

    for (uint8_t i = 0; i < SATELLITE_PRESET_COUNT; i++) {
        const uint8_t *record =
            &raw[SATELLITE_CONFIG_HEADER_SIZE +
                 (uint16_t)i * SATELLITE_CONFIG_RECORD_SIZE];
        uint8_t name_len = 12;
        while (name_len > 0 && (record[name_len - 1] == 0 ||
               record[name_len - 1] == 0xFF || record[name_len - 1] == ' '))
            name_len--;
        if (name_len == 0)
            return;
        for (uint8_t j = 0; j < name_len; j++) {
            if (record[j] < 0x20 || record[j] > 0x7E)
                return;
        }
        memcpy(names[i], record, name_len);
        names[i][name_len] = '\0';

        loaded[i].name = names[i];
        loaded[i].down_hz = read_u32le(&record[12]);
        loaded[i].up_hz = read_u32le(&record[16]);
        loaded[i].modulation = record[20];
        loaded[i].bandwidth = record[21];
        loaded[i].ctcss_tx_idx = record[22];
        if (!valid_frequency(loaded[i].down_hz) ||
            (loaded[i].up_hz != 0 && !valid_frequency(loaded[i].up_hz)) ||
            loaded[i].modulation > RADIO_MOD_LSB ||
            loaded[i].bandwidth > 1 ||
            (loaded[i].ctcss_tx_idx != 0xFF &&
             loaded[i].ctcss_tx_idx >= 50))
            return;
    }

    memcpy(preset_names, names, sizeof(preset_names));
    for (uint8_t i = 0; i < SATELLITE_PRESET_COUNT; i++) {
        loaded[i].name = preset_names[i];
        presets[i] = loaded[i];
    }
}

uint8_t satellite_count(void)
{
    return SATELLITE_PRESET_COUNT;
}

const sat_preset_t *satellite_get(uint8_t idx)
{
    return (idx < SATELLITE_PRESET_COUNT) ? &presets[idx] : 0;
}

uint8_t satellite_current_index(radio_vfo_t vfo)
{
    return ((uint8_t)vfo < VFO_COUNT) ? cur_idx[vfo] : 0xFF;
}

int8_t satellite_doppler_steps(radio_vfo_t vfo)
{
    return ((uint8_t)vfo < VFO_COUNT) ? doppler_steps[vfo] : 0;
}

static void apply(radio_vfo_t vfo, uint8_t idx)
{
    const sat_preset_t *p = &presets[idx];
    int32_t shift = (int32_t)doppler_steps[vfo] * DOPPLER_STEP_HZ;
    uint32_t rx = (uint32_t)((int32_t)p->down_hz + shift);

    if (p->up_hz == 0) {
        vfo_set_offset_dir(vfo, 0);
    } else {
        /* Uplink moves opposite to the downlink to stay on the satellite */
        uint32_t tx = (uint32_t)((int32_t)p->up_hz - shift);
        if (tx >= rx) {
            vfo_set_offset_freq(vfo, tx - rx);
            vfo_set_offset_dir(vfo, 1);
        } else {
            vfo_set_offset_freq(vfo, rx - tx);
            vfo_set_offset_dir(vfo, 2);
        }
    }
    vfo_set_frequency(vfo, rx);
}

int satellite_tune(radio_vfo_t vfo, uint8_t idx)
{
    if ((uint8_t)vfo >= VFO_COUNT || idx >= SATELLITE_PRESET_COUNT)
        return -1;

    const sat_preset_t *p = &presets[idx];
    cur_idx[vfo] = idx;
    doppler_steps[vfo] = 0;

    vfo_set_modulation(vfo, p->modulation);
    vfo_set_bandwidth(vfo, p->bandwidth);
    vfo_set_ctcss_rx(vfo, 0xFF);
    if (p->ctcss_tx_idx == 0xFF)
        vfo_clear_tone(vfo);
    else
        vfo_set_ctcss_tx(vfo, p->ctcss_tx_idx);
    apply(vfo, idx);
    return 0;
}

void satellite_doppler_step(radio_vfo_t vfo, int8_t steps)
{
    if ((uint8_t)vfo >= VFO_COUNT || cur_idx[vfo] == 0xFF)
        return;

    int16_t n = (int16_t)(doppler_steps[vfo] + steps);
    if (n > DOPPLER_MAX_STEPS) n = DOPPLER_MAX_STEPS;
    if (n < -DOPPLER_MAX_STEPS) n = -DOPPLER_MAX_STEPS;
    doppler_steps[vfo] = (int8_t)n;
    apply(vfo, cur_idx[vfo]);
}
