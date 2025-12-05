#pragma once
#include <stdint.h>
#include "esp_log.h"
#ifdef __cplusplus
extern "C" {
#endif

// Per-feature flags
#define DBG_SENSORS  (1u<<0)
#define DBG_THERMO   (1u<<1)
#define DBG_CONTROL  (1u<<2)
#define DBG_UI       (1u<<3)
#define DBG_I2C      (1u<<4)
#define DBG_SPI      (1u<<5)
#define DBG_BUTTONS  (1u<<6)

// All flags convenience
#define DBG_ALL (DBG_SENSORS|DBG_THERMO|DBG_CONTROL|DBG_UI|DBG_I2C|DBG_SPI|DBG_BUTTONS)

// Global override (1 = force ALL on) and default subset when override=0
#ifndef DEBUG_GLOBAL_ON
#define DEBUG_GLOBAL_ON 0
#endif
#ifndef DEBUG_DEFAULT_MASK
#define DEBUG_DEFAULT_MASK 0u
#endif

// Runtime mask
extern volatile uint32_t g_dbg_mask;

// Initialize runtime mask from the macros above
static inline void debug_init_default(void) {
#if DEBUG_GLOBAL_ON
    g_dbg_mask = (uint32_t)DBG_ALL;
#else
    g_dbg_mask = (uint32_t)(DEBUG_DEFAULT_MASK & DBG_ALL);
#endif
}

// Helpers
#define DBG_ENABLED(mask) ((g_dbg_mask & (mask)) != 0)
#define DBG_LOG(mask, tag, fmt, ...) do { if (DBG_ENABLED(mask)) ESP_LOGI(tag, fmt, ##__VA_ARGS__); } while (0)

#ifdef __cplusplus
}
#endif

//--- components/brain ---


