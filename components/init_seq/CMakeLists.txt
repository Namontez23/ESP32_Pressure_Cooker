idf_component_register(
SRCS "init_seq.c"
INCLUDE_DIRS "include"
REQUIRES app_config bus_i2c bus_spi lcd_hd44780 tc_max31855 sensors control driver freertos
)




