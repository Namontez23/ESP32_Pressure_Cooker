
idf_component_register(
  SRCS "ui.c"
  INCLUDE_DIRS "include"
  REQUIRES lcd_hd44780 sensors brain actuator  # <-- ADD brain actuator
)
