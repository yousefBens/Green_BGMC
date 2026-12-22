#ifndef ADC_MONITOR_H
#define ADC_MONITOR_H

typedef enum {
    ADC_T_PCB = 0,
    ADC_T_EXT,
    ADC_V_BOARD,
    ADC_I_BOARD,

    ADC_MONITOR_COUNT
} adc_monitor_id_t;

int adc_monitor_init(void);


int adc_monitor_get_EXT_temperature(float *temperature);
int adc_monitor_get_PCB_temperature(float *temperature);

int adc_monitor_get_board_voltage(int32_t *voltage_mv);

int adc_monitor_get_board_current(int32_t *current_ma);

#endif