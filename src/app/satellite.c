/* satellite.c - Satellite presets and manual Doppler tracking */

#include "app/satellite.h"
#include "app/vfo.h"

#define DOPPLER_STEP_HZ   500
#define DOPPLER_MAX_STEPS 40   /* +/-20 kHz covers 70cm LEO passes */

/* Frequencies are nominal; verify current ones at amsat.org / ariss.org */
static const sat_preset_t presets[] = {
    { "ISS VOICE",  437800000, 145990000, RADIO_MOD_FM, 1, 0xFF }, /* cross-band repeater, 67.0 Hz */
    { "ISS SSTV",   145800000, 0,         RADIO_MOD_FM, 1, 0xFF },
    { "ISS APRS",   145825000, 145825000, RADIO_MOD_FM, 1, 0xFF }, /* 1200 bd packet */
    { "SO-50",      436795000, 145850000, RADIO_MOD_FM, 1, 0xFF }, /* 67 Hz arm tone */
    { "AO-91",      145960000, 435250000, RADIO_MOD_FM, 1, 0xFF },
    { "NOAA-15",    137620000, 0,         RADIO_MOD_FM, 1, 0xFF }, /* APT weather */
    { "NOAA-19",    137100000, 0,         RADIO_MOD_FM, 1, 0xFF },
};
#define NUM_PRESETS (sizeof(presets) / sizeof(presets[0]))

static int16_t doppler_steps;
static uint8_t cur_idx = 0xFF;

uint8_t satellite_count(void)
{
    return (uint8_t)NUM_PRESETS;
}

const sat_preset_t *satellite_get(uint8_t idx)
{
    return (idx < NUM_PRESETS) ? &presets[idx] : 0;
}

static void apply(radio_vfo_t vfo)
{
    const sat_preset_t *p = &presets[cur_idx];
    int32_t shift = (int32_t)doppler_steps * DOPPLER_STEP_HZ;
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
    if (idx >= NUM_PRESETS)
        return -1;

    const sat_preset_t *p = &presets[idx];
    cur_idx = idx;
    doppler_steps = 0;

    vfo_set_modulation(vfo, p->modulation);
    vfo_set_bandwidth(vfo, p->bandwidth);
    vfo_set_ctcss_rx(vfo, 0xFF);
    if (p->ctcss_tx_idx == 0xFF)
        vfo_clear_tone(vfo);
    else
        vfo_set_ctcss_tx(vfo, p->ctcss_tx_idx);
    apply(vfo);
    return 0;
}

void satellite_doppler_step(radio_vfo_t vfo, int8_t steps)
{
    if (cur_idx == 0xFF)
        return;

    int16_t n = (int16_t)(doppler_steps + steps);
    if (n > DOPPLER_MAX_STEPS) n = DOPPLER_MAX_STEPS;
    if (n < -DOPPLER_MAX_STEPS) n = -DOPPLER_MAX_STEPS;
    doppler_steps = n;
    apply(vfo);
}
