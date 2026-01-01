idf_component_register(SRCS "ble_ancs_demo.c" "ble_ancs.c" "drv2605.c"
                    PRIV_REQUIRES bt nvs_flash driver esp_driver_gpio
                    INCLUDE_DIRS  ".")
