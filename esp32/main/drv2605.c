#include "driver/i2c.h"
#include "esp_log.h"

static const char *TAG = "drv2605";

#define DRV2605_ADDR 0x5A

// DRV2605 registers
#define REG_MODE      0x01
#define REG_RTPIN     0x02
#define REG_LIBSEL    0x03
#define REG_WAVESEQ1  0x04
#define REG_WAVESEQ2  0x05
#define REG_GO        0x0C

// Values
#define MODE_INTTRIG  0x00   // internal trigger (GO)
#define GO            0x01
#define STOP          0x00

static i2c_port_t I2C_PORT = I2C_NUM_0;

static esp_err_t drv_write(uint8_t reg, uint8_t val) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (DRV2605_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_write_byte(cmd, val, true);
    i2c_master_stop(cmd);
    esp_err_t err = i2c_master_cmd_begin(I2C_PORT, cmd, pdMS_TO_TICKS(50));
    i2c_cmd_link_delete(cmd);
    return err;
}

static esp_err_t drv_ping(void) {
    // Try a harmless write (set MODE again). If the device NACKs, this fails.
    return drv_write(REG_MODE, MODE_INTTRIG);
}

esp_err_t drv2605_init(gpio_num_t sda, gpio_num_t scl) {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000,
        .clk_flags = 0,
    };

    ESP_ERROR_CHECK(i2c_param_config(I2C_PORT, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_PORT, conf.mode, 0, 0, 0));

    esp_err_t err = drv_ping();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "DRV2605 not responding on I2C (addr 0x5A): %s", esp_err_to_name(err));
        return err;
    }

    // Minimal config for ERM:
    // - internal trigger mode
    // - library 1
    ESP_ERROR_CHECK(drv_write(REG_MODE, MODE_INTTRIG));
    ESP_ERROR_CHECK(drv_write(REG_LIBSEL, 1));      // ERM library
    ESP_ERROR_CHECK(drv_write(REG_RTPIN, 0));       // RTP = 0 (not using RTP mode)

    ESP_LOGI(TAG, "DRV2605 init OK");
    return ESP_OK;
}

void drv2605_buzz(uint8_t effect_id) {
    // waveform slot 1 = effect id, slot 2 = end(0)
    drv_write(REG_WAVESEQ1, effect_id);
    drv_write(REG_WAVESEQ2, 0);
    drv_write(REG_GO, GO);
}
