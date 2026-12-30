idf_component_register(SRCS "src/sx1262.c"
                    INCLUDE_DIRS "include"
                    REQUIRES esp_driver_gpio esp_driver_spi
                    PRIV_REQUIRES esp_timer)
