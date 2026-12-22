#ifndef BGMC1210_H
#define BGMC1210_H

#include <stdint.h>
#include <stdbool.h>


typedef enum {
    BGMC1210_U1 = 0,
    BGMC1210_U2,

    BGMC1210_COUNT
} bgmc1210_id_t;



typedef enum {
    BGMC1210_GROUP_A = 0,
    BGMC1210_GROUP_B,

    BGMC1210_GROUP_COUNT
} bgmc1210_group_t;



typedef enum {
    BGMC1210_DAC_A0 = 0,
    BGMC1210_DAC_A1,
    BGMC1210_DAC_A2,
    BGMC1210_DAC_A3,

    BGMC1210_DAC_B0,
    BGMC1210_DAC_B1,
    BGMC1210_DAC_B2,
    BGMC1210_DAC_B3,

    BGMC1210_DAC_COUNT
} bgmc1210_dac_t;




int bgmc1210_init(void);

int bgmc1210_reset(bgmc1210_id_t id);




int bgmc1210_set_dac_raw(bgmc1210_id_t id,
                        bgmc1210_dac_t dac,
                        uint16_t value);

int bgmc1210_get_dac_raw(bgmc1210_id_t id,
                        bgmc1210_dac_t dac,
                        uint16_t *value);

int bgmc1210_set_dac_voltage(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t voltage_mv);

int bgmc1210_get_dac_voltage(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t *voltage_mv);



int bgmc1210_get_current(bgmc1210_id_t id,
                        bgmc1210_group_t group,
                        int32_t *current_ma);

#endif