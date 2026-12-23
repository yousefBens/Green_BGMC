#ifndef BGMC1210_H
#define BGMC1210_H

#include <stdint.h>
#include <stdbool.h>

/* Device selection */

typedef enum {
    BGMC1210_U1 = 0,
    BGMC1210_U2,

    BGMC1210_COUNT
} bgmc1210_id_t;


/* Group selection */

typedef enum {
    BGMC1210_GROUP_A = 0,
    BGMC1210_GROUP_B,

    BGMC1210_GROUP_COUNT
} bgmc1210_group_t;


/* DAC selection */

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


/* DAC range selection */

typedef enum {
    BGMC1210_DAC_RANGE_3V5 = 0,
    BGMC1210_DAC_RANGE_7V,

    BGMC1210_DAC_RANGE_COUNT
} bgmc1210_dac_range_t;


/* Current Shunt ADC range selection */

typedef enum {
    BGMC1210_CSA_RANGE_15MV = 0,
    BGMC1210_CSA_RANGE_30MV,
    BGMC1210_CSA_RANGE_60MV,
    BGMC1210_CSA_RANGE_120MV,
    BGMC1210_CSA_RANGE_240MV,

    BGMC1210_CSA_RANGE_COUNT
} bgmc1210_csa_range_t;


/* Initialization and reset */

int bgmc1210_init(void);

int bgmc1210_reset(bgmc1210_id_t id);


/* DAC range configuration */

int bgmc1210_set_dac_range(bgmc1210_id_t id,
                          bgmc1210_group_t group,
                          bgmc1210_dac_range_t range);

int bgmc1210_get_dac_range(bgmc1210_id_t id,
                          bgmc1210_group_t group,
                          bgmc1210_dac_range_t *range);


/* DAC raw control */

int bgmc1210_set_dac_raw(bgmc1210_id_t id,
                        bgmc1210_dac_t dac,
                        uint16_t value);

int bgmc1210_get_dac_raw(bgmc1210_id_t id,
                        bgmc1210_dac_t dac,
                        uint16_t *value);


/* DAC voltage control */

int bgmc1210_set_dac_voltage(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t voltage_mv);

int bgmc1210_get_dac_voltage(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t *voltage_mv);




int bgmc1210_dac_enable(bgmc1210_id_t id,
                        bgmc1210_dac_t dac);

int bgmc1210_dac_disable(bgmc1210_id_t id,
                         bgmc1210_dac_t dac);

int bgmc1210_dac_is_enabled(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            bool *enabled);


int bgmc1210_set_dac_offset(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t offset_mv);

int bgmc1210_get_dac_offset(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t *offset_mv);

/* Current Shunt ADC range configuration */

int bgmc1210_set_csa_range(bgmc1210_id_t id,
                          bgmc1210_group_t group,
                          bgmc1210_csa_range_t range);

int bgmc1210_get_csa_range(bgmc1210_id_t id,
                          bgmc1210_group_t group,
                          bgmc1210_csa_range_t *range);


/* Current Shunt ADC acquisition */

int bgmc1210_get_csa_raw(bgmc1210_id_t id,
                        bgmc1210_group_t group,
                        int16_t *value);

int bgmc1210_get_csa_voltage(bgmc1210_id_t id,
                            bgmc1210_group_t group,
                            int32_t *voltage_uv);


int bgmc1210_csa_enable(bgmc1210_id_t id,
                        bgmc1210_group_t group);

int bgmc1210_csa_disable(bgmc1210_id_t id,
                         bgmc1210_group_t group);

int bgmc1210_csa_is_enabled(bgmc1210_id_t id,
                            bgmc1210_group_t group,
                            bool *enabled);

/* PA current monitoring */

int bgmc1210_get_current(bgmc1210_id_t id,
                        bgmc1210_group_t group,
                        int32_t *current_ma);

#endif