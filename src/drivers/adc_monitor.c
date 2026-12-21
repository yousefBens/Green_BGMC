#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/logging/log.h>

#include <errno.h>
#include <stdbool.h>

#include "adc_monitor.h"

LOG_MODULE_REGISTER(adc_monitor, LOG_LEVEL_INF);

/*  Hardware configuration */

static const struct adc_dt_spec adc_channels[ADC_MONITOR_COUNT] ={
    [ADC_T_PCB] = ADC_DT_SPEC_GET_BY_NAME(DT_NODELABEL(adc_monitor), t_pcb),
    [ADC_T_EXT] = ADC_DT_SPEC_GET_BY_NAME(DT_NODELABEL(adc_monitor), t_ext),
    [ADC_V_BOARD] = ADC_DT_SPEC_GET_BY_NAME(DT_NODELABEL(adc_monitor), v_board),
    [ADC_I_BOARD] = ADC_DT_SPEC_GET_BY_NAME(DT_NODELABEL(adc_monitor), i_board)
};

static const char *channels_names[ADC_MONITOR_COUNT] = {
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

int adc_monitor_read_raw(adc_monitor_id_t id, int32_t *value){
    int ret;
    uint16_t sample = 0;

    struct adc_sequence sequence = {
        .buffer = &sample,
        .buffer_size = sizeof(sample),
    };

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

int adc_monitor_read_mv(adc_monitor_id_t id, int32_t *value){
    int ret;
    int32_t raw;

    if (value == NULL) {
        return -EINVAL;
    }

    ret = adc_monitor_read_raw(id, &raw);

    if (ret < 0) {
        return ret;
    }

    LOG_INF("RAW before conversion = %d", raw);

    ret = adc_raw_to_millivolts_dt(
        &adc_channels[id],
        &raw
    );

    if (ret < 0) {
        return ret;
    }

    LOG_INF("RAW after conversion = %d mV", raw);

    *value = raw;

    return 0;
}

int adc_monitor_raw_to_mv(adc_monitor_id_t id, int32_t raw,  int32_t *mv){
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