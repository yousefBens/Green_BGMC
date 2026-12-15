#ifndef POWER_CONTROL_H
#define POWER_CONTROL_H

#include <stdbool.h>

typedef enum {
    POWER_HPA1 = 0,
    POWER_HPA2,
    POWER_CHA5266,
    POWER_CHA7063,

    POWER_COUNT
} power_id_t;

int power_control_init(void);

int power_control_on(power_id_t id);

int power_control_off(power_id_t id);

bool power_control_is_on(power_id_t id);

#endif