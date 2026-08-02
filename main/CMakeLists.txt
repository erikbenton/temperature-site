idf_component_register(SRCS "main.c" "i2c_lm75a.c" "server.c"
                    INCLUDE_DIRS ".")

fatfs_create_rawflash_image(storage ../site/dist FLASH_IN_PROJECT)