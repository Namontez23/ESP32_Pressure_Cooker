idf_component_register(SRCS "debug.c" INCLUDE_DIRS "include")
# Debug compile-time controls (project-wide)
target_compile_definitions(${COMPONENT_LIB} PUBLIC
  DEBUG_GLOBAL_ON=1
  DEBUG_DEFAULT_MASK=0
)




