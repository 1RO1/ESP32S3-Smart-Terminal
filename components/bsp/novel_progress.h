#ifndef NOVEL_PROGRESS_H
#define NOVEL_PROGRESS_H

#include "esp_err.h"
#include <stdint.h>

esp_err_t novel_progress_save(const char *novel_path, long offset);

esp_err_t novel_progress_load(const char *novel_path, long *offset);

#endif
