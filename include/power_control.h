#ifndef POWER_CONTROL_H
#define POWER_CONTROL_H

#include <stdbool.h>

int power_control_init(void);

int power_control_on(void);

int power_control_off(void);

bool power_control_is_on(void);

#endif