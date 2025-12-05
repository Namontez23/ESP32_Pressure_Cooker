idf_component_register(
  SRCS "app_main.c"
  INCLUDE_DIRS "."
  REQUIRES
    init_seq
    brain
    actuator
    app_config
    bus_i2c
    bus_spi
    lcd_hd44780
    tc_max31855
    sensors
    control
    ui
    freertos
)
