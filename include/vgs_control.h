#ifndef VGS_CONTROL_H
#define VGS_CONTROL_H

typedef enum {
    VGS_GROUP_A = 0,  // CHA5266 + HPA1
    VGS_GROUP_B,      // CHA7063 + HPA2

    VGS_COUNT
} vgs_id_t;

int vgs_control_init(void);

int vgs_control_enable(vgs_id_t id);

int vgs_control_disable(vgs_id_t id);

bool vgs_control_is_enabled(vgs_id_t id);


#endif