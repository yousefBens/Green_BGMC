#ifndef MCP4552_H

#define MCP4552_H

#include <stdint.h>

typedef enum {
    MCP4552_0 = 0,
    MCP4552_1,

    MCP4552_COUNT
} mcp4552_id_t;

int mcp4552_init(void);

int mcp4552_set_wiper(mcp4552_id_t id, uint16_t value);
int mcp4552_get_wiper(mcp4552_id_t id, uint16_t *value);

int mcp4552_increment(mcp4552_id_t id);
int mcp4552_decrement(mcp4552_id_t id);


#endif