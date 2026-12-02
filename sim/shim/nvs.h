// Solo lo de las estadisticas de la NVS (HEALTH).
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef int esp_err_t;
#define ESP_OK 0
typedef struct { size_t used_entries, free_entries, available_entries, total_entries, namespace_count; } nvs_stats_t;
static inline esp_err_t nvs_get_stats(const char *, nvs_stats_t *s) { s->used_entries = 100; s->free_entries = 400; s->available_entries = 400; s->total_entries = 500; s->namespace_count = 8; return ESP_OK; }
