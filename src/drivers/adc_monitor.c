#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/logging/log.h>

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#include "adc_monitor.h"

LOG_MODULE_REGISTER(adc_monitor, LOG_LEVEL_INF);

#define NTC_R0_OHM              1000.0f
#define NTC_BETA_K              3435.0f
#define NTC_T0_K                298.15f
#define NTC_R_FIXED_OHM         1000.0f
#define NTC_VCC_MV              3300.0f

#define BOARD_R_TOP_OHM         100000
#define BOARD_R_BOTTOM_OHM      11000

#define CURRENT_SENSE_GAIN      60
#define SHUNT_RESISTANCE_MOHM   10


/*  Hardware configuration */

static const struct adc_dt_spec adc_channels[ADC_MONITOR_COUNT] = {
    [ADC_T_PCB] = ADC_DT_SPEC_GET_BY_NAME(DT_NODELABEL(adc_monitor), t_pcb),
    [ADC_T_EXT] = ADC_DT_SPEC_GET_BY_NAME(DT_NODELABEL(adc_monitor), t_ext),
    [ADC_V_BOARD] = ADC_DT_SPEC_GET_BY_NAME(DT_NODELABEL(adc_monitor), v_board),
    [ADC_I_BOARD] = ADC_DT_SPEC_GET_BY_NAME(DT_NODELABEL(adc_monitor), i_board)
};

static const char *const channels_names[ADC_MONITOR_COUNT] = {
    [ADC_T_PCB]   = "T_PCB",
    [ADC_T_EXT]   = "T_EXT",
    [ADC_V_BOARD] = "V_BOARD",
    [ADC_I_BOARD] = "I_BOARD"
};

static bool initialized = false;

/********* Private functions *********/

// protect the id of the channels
static bool channel_is_valid_id(adc_monitor_id_t id){
    return (unsigned int)id < ADC_MONITOR_COUNT;
}

static int adc_monitor_read_raw(adc_monitor_id_t id, int32_t *value){
    int ret;
    uint16_t sample = 0;

    struct adc_sequence sequence = {
        .buffer = &sample,
        .buffer_size = sizeof(sample),
    };

    if (value == NULL) {
        return -EINVAL;
    }

    if (!channel_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!initialized) {
        return -EACCES;
    }

    ret = adc_sequence_init_dt(
        &adc_channels[id],
        &sequence
    );

    if (ret < 0) {
        return ret;
    }

    ret = adc_read_dt(
        &adc_channels[id],
        &sequence
    );

    if (ret < 0) {
        LOG_ERR("ADC read failed for %s: %d", channels_names[id], ret);
        return ret;
    }

    *value = (int32_t)sample;

    return 0;
}

static int adc_monitor_raw_to_mv(adc_monitor_id_t id, int32_t raw, int32_t *mv){
    int ret;

    if (mv == NULL) {
        return -EINVAL;
    }

    if (!channel_is_valid_id(id)) {
        return -EINVAL;
    }

    ret = adc_raw_to_millivolts_dt(
        &adc_channels[id],
        &raw
    );

    if (ret < 0) {
        return ret;
    }

    *mv = raw;

    return 0;
}

static int adc_monitor_read_mv(adc_monitor_id_t id, int32_t *value){
    int ret;
    int32_t raw;

    if (value == NULL) {
        return -EINVAL;
    }

    ret = adc_monitor_read_raw(id, &raw);

    if (ret < 0) {
        return ret;
    }

    ret = adc_monitor_raw_to_mv(id, raw, value);

    if (ret < 0) {
        return ret;
    }

    return 0;
}

static float ntc_mv_to_resistance(int32_t mv){
    return NTC_R_FIXED_OHM * mv / (NTC_VCC_MV - mv);
}

static float ntc_resistance_to_temperature(float resistance){
    float temperature_kelvin;

    temperature_kelvin = 1.0f /
        (
            (1.0f / NTC_T0_K) +
            (1.0f / NTC_BETA_K) *
            logf(resistance / NTC_R0_OHM)
        );

    return temperature_kelvin - 273.15f;
}

static int32_t board_mv_to_voltage(int32_t mv){
    return (int32_t)(
        ((int64_t)mv * (BOARD_R_TOP_OHM + BOARD_R_BOTTOM_OHM))
        / BOARD_R_BOTTOM_OHM
    );
}

static int32_t board_mv_to_current(int32_t mv){
    return (int32_t)(
        ((int64_t)mv * 1000) /
        (CURRENT_SENSE_GAIN * SHUNT_RESISTANCE_MOHM)
    );
}

static int adc_monitor_get_temperature(adc_monitor_id_t id, float *temperature){
    int ret;
    int32_t mv;
    float resistance;

    if (temperature == NULL) {
        return -EINVAL;
    }

    if (id != ADC_T_PCB && id != ADC_T_EXT) {
        return -EINVAL;
    }

    ret = adc_monitor_read_mv(id, &mv);

    if (ret < 0) {
        return ret;
    }

    if (mv <= 0 || mv >= NTC_VCC_MV) {
        return -ERANGE;
    }

    resistance = ntc_mv_to_resistance(mv);

    *temperature = ntc_resistance_to_temperature(resistance);

    return 0;
}

/********* Public functions *********/

int adc_monitor_init(void){
    int ret;
    initialized = false;

    for(int i=0; i<ADC_MONITOR_COUNT; i++){
        if(!adc_is_ready_dt(&adc_channels[i])){
            LOG_ERR("ADC not ready for %s", channels_names[i]);
            return -ENODEV;
        }

        ret = adc_channel_setup_dt(&adc_channels[i]);

        if (ret < 0) {
            LOG_ERR("ADC setup failed for %s: %d", channels_names[i], ret);
            return ret;
        }

        LOG_INF("ADC channel %s initialized", channels_names[i]);
    }

    initialized = true;

    return 0;
}

int adc_monitor_get_EXT_temperature(float *temperature){
    return adc_monitor_get_temperature(ADC_T_EXT, temperature);
}

int adc_monitor_get_PCB_temperature(float *temperature){
    return adc_monitor_get_temperature(ADC_T_PCB, temperature);
}

int adc_monitor_get_board_voltage(int32_t *voltage_mv){
    int ret;
    int32_t mv;

    if (voltage_mv == NULL) {
        return -EINVAL;
    }

    ret = adc_monitor_read_mv(ADC_V_BOARD, &mv);

    if (ret < 0) {
        return ret;
    }

    *voltage_mv = board_mv_to_voltage(mv);

    return 0;
}

int adc_monitor_get_board_current(int32_t *current_ma){
    int ret;
    int32_t mv;

    if (current_ma == NULL) {
        return -EINVAL;
    }

    ret = adc_monitor_read_mv(ADC_I_BOARD, &mv);

    if (ret < 0) {
        return ret;
    }

    *current_ma = board_mv_to_current(mv);

    return 0;
}