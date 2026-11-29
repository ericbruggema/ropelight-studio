// Simulatie: geen partities
#pragma once
#include <Arduino.h>
typedef void *esp_partition_iterator_t;
typedef struct { char label[17]; uint32_t address, size; } esp_partition_t;
#define ESP_PARTITION_TYPE_ANY 0xff
#define ESP_PARTITION_SUBTYPE_ANY 0xff
static inline esp_partition_iterator_t esp_partition_find(int, int, const char *) { return nullptr; }
static inline const esp_partition_t *esp_partition_get(esp_partition_iterator_t) { return nullptr; }
static inline esp_partition_iterator_t esp_partition_next(esp_partition_iterator_t) { return nullptr; }
static inline void esp_partition_iterator_release(esp_partition_iterator_t) {}
