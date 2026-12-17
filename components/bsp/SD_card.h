#ifndef SD_CARD_H_
#define SD_CARD_H_
#include "esp_err.h"
#include "driver/sdmmc_types.h"

esp_err_t SD_card_init(void);
void SD_card_prepare_for_sleep(void);
void SD_card_deinit(void);

 esp_err_t novel_read_at_offset(long target_offset);
esp_err_t novel_next_page(void);
esp_err_t novel_prev_page(void);

typedef struct {
    char full_path[512];
    char name[256];
} sd_file_info_t;

typedef struct {
    sd_file_info_t *files;
    int count;
    int max_count;
} sd_file_list_t;

 extern sd_file_list_t s_file_list;

 esp_err_t sd_file_list_init(int need_count);

esp_err_t sd_scan_root_files_save_paths(void);

esp_err_t sd_scan_target_dir(const char* dir_path, const char* filter_ext);

sd_file_list_t* sd_get_file_list(void);

void sd_file_list_deinit(void);

#endif
