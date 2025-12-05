


idf_component_register(
  SRCS "lcd_hd44780.c"
  INCLUDE_DIRS "include"
  REQUIRES bus_i2c freertos app_config
)



