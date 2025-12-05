idf_component_register(
  SRCS "sensors.c"
  INCLUDE_DIRS "include"
  REQUIRES app_config driver esp_adc tc_max31855
)




