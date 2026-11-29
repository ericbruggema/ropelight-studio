// Simulatie: NVS-statistiek
#pragma once
#include <Arduino.h>
typedef struct { size_t used_entries, free_entries, total_entries, namespace_count; } nvs_stats_t;
static inline esp_err_t nvs_get_stats(const char *, nvs_stats_t *s) { if (s) memset(s, 0, sizeof(*s)); return ESP_FAIL; }
