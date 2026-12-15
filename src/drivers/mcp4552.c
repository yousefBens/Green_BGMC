#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/i2c.h>

#include <errno.h>

#include "mcp4552.h"

LOG_MODULE_REGISTER(mcp4552, LOG_LEVEL_INF);

/*  Hardware configuration */

static const struct i2c_dt_spec mcp4552_devices[MCP4552_COUNT] = {
    [MCP4552_0] = I2C_DT_SPEC_GET(DT_NODELABEL(mcp4552_0)),
    [MCP4552_1] = I2C_DT_SPEC_GET(DT_NODELABEL(mcp4552_1))
};

static const char *devices_names[MCP4552_COUNT] = {
    [MCP4552_0] = "MCP4552_0",
    [MCP4552_1] = "MCP4552_1"
};
/****** important constants *******/
/* The REGs */
#define MCP4552_REG_WIPER0    0x00U // WIPER0 for positioning the cursor

/* The CMDs */
#define MCP4552_CMD_WRITE       0x00U // WRITE
#define MCP4552_CMD_INCREMENT   0x01U // INCREMENT the wiper
#define MCP4552_CMD_DECREMENT   0x02U // DECREMENT the wiper
#define MCP4552_CMD_READ        0x03U // READ

/* Bit positions */
#define MCP4552_REG_SHIFT        4U
#define MCP4552_CMD_SHIFT        2U

/* Data masks */
#define MCP4552_DATA_MASK        0x1FFU
#define MCP4552_DATA_HIGH_MASK   0x01U
#define MCP4552_DATA_LOW_MASK    0xFFU

/* Wiper configuration */
#define MCP4552_WIPER_MAX        256U
#define MCP4552_WIPER_DEFAULT    128U

/* TCON configuration */
#define MCP4552_TCON_DEFAULT     0x1FFU

/********* Private functions *********/

// protect the id of the device controled by the i2c
static bool mcp4552_is_valid_id(mcp4552_id_t id){
    return (unsigned int)id < MCP4552_COUNT;
}

// build cmd : address reg 4 bits + command 00,01,10,11 +
// bit ignored + 9eme bit of value
static uint8_t mcp4552_build_cmd(uint8_t reg, uint8_t cmd, uint16_t value){
    return (uint8_t)(
          (reg << MCP4552_REG_SHIFT)
        | (cmd << MCP4552_CMD_SHIFT)
        | ((value >> 8) & MCP4552_DATA_HIGH_MASK)
    );
}

// create the trame and send it write : 
// cmd (function before + command 00 write) + value 8 bits
static int mcp4552_write_reg(mcp4552_id_t id, uint8_t reg, uint16_t value){
    uint8_t tx[2];

    if (value > MCP4552_DATA_MASK) {
        return -EINVAL;
    }

    tx[0] = mcp4552_build_cmd(
        reg,
        MCP4552_CMD_WRITE,
        value
    );

    tx[1] = (uint8_t)(value & MCP4552_DATA_LOW_MASK);

    return i2c_write_dt(&mcp4552_devices[id], tx, sizeof(tx));
}

// create trame and W/R to read : 
// cmd (function before + command 11 read) and listen to rx
static int mcp4552_read_reg(mcp4552_id_t id, uint8_t reg, uint16_t *value){
    uint8_t cmd;
    uint8_t rx[2];
    int ret;

    if (value == NULL) {
        return -EINVAL;
    }

    cmd = mcp4552_build_cmd(
        reg,
        MCP4552_CMD_READ,
        0
    );

    ret = i2c_write_read_dt(
        &mcp4552_devices[id],
        &cmd,
        sizeof(cmd),
        rx,
        sizeof(rx)
    );

    if (ret < 0) {
        return ret;
    }

    *value = ((uint16_t)(rx[0] & MCP4552_DATA_HIGH_MASK) << 8)
           | rx[1];

    return 0;
}

/********* Public functions *********/

int mcp4552_init(void){
    int ret;
    uint16_t value;

    for (int i = 0; i < MCP4552_COUNT; i++) {

        if (!i2c_is_ready_dt(&mcp4552_devices[i])) {
            LOG_ERR("I2C bus not ready for MCP4552 %s", devices_names[i]);
            return -ENODEV;
        }

        ret = mcp4552_get_wiper(i, &value);

        if (ret < 0) {
            LOG_ERR("MCP4552 %s communication failed", devices_names[i]);
            return ret;
        }

        LOG_INF("MCP4552 %s initialized, wiper = %u",
                devices_names[i], (unsigned int)value);
    }

    return 0;
}



int mcp4552_set_wiper(mcp4552_id_t id, uint16_t value){
    if (!mcp4552_is_valid_id(id)) {
        return -EINVAL;
    }

    if (value > MCP4552_WIPER_MAX) {
        return -EINVAL;
    }

    return mcp4552_write_reg(
        id,
        MCP4552_REG_WIPER0,
        value
    );
}


int mcp4552_get_wiper(mcp4552_id_t id, uint16_t *value){
    if (!mcp4552_is_valid_id(id)) {
        return -EINVAL;
    }

    return mcp4552_read_reg(
        id,
        MCP4552_REG_WIPER0,
        value
    );
}

// creat trame to increment write : CMD function before + command 01
int mcp4552_increment(mcp4552_id_t id){
    if (!mcp4552_is_valid_id(id)) {
        return -EINVAL;
    }

    uint8_t cmd = mcp4552_build_cmd(
        MCP4552_REG_WIPER0,
        MCP4552_CMD_INCREMENT,
        0
    );

    return i2c_write_dt(&mcp4552_devices[id], &cmd, sizeof(cmd));
}

// creat trame to decrement write : CMD function before + command 10
int mcp4552_decrement(mcp4552_id_t id){
    if (!mcp4552_is_valid_id(id)) {
        return -EINVAL;
    }
    
    uint8_t cmd = mcp4552_build_cmd(
        MCP4552_REG_WIPER0,
        MCP4552_CMD_DECREMENT,
        0
    );

    return i2c_write_dt(&mcp4552_devices[id], &cmd, sizeof(cmd));
}