#include "ui_internal.h"

#include "SD_card.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#include <string.h>

#define OTA_DIR_LOCAL "/sdcard/firmware"

static const char *TAG = "ui_storage";

static const struct {
    const char *dir;
    const char *ext;
} k_job_cfg[] = {
    [ST_JOB_NOVEL]    = { UI_NOVEL_DIR, ".txt" },
    [ST_JOB_IMAGE]    = { UI_IMG_DIR,   ".png|.jpg|.jpeg" },
    [ST_JOB_VIDEO]    = { UI_VIDEO_DIR, ".mjpeg|.mjpg" },
    [ST_JOB_FIRMWARE] = { OTA_DIR_LOCAL, ".bin" },
};

static volatile int      s_state = 0;
static volatile st_job_t s_done_job = ST_JOB_NONE;
static st_job_t          s_req_job  = ST_JOB_NONE;
static QueueHandle_t     s_queue = NULL;
static bool              s_inited = false;

static void storage_task(void *arg)
{
    (void)arg;
    st_job_t job;

    while (1) {
        if (xQueueReceive(s_queue, &job, portMAX_DELAY) != pdTRUE) continue;

        if (job <= ST_JOB_NONE || job > ST_JOB_FIRMWARE) {
            s_state = 3;
            continue;
        }

        esp_err_t r = sd_scan_target_dir(k_job_cfg[job].dir, k_job_cfg[job].ext);

        s_done_job = job;
        s_state = (r == ESP_OK) ? 2 : 3;
    }
}

void ui_storage_init(void)
{
    if (s_inited) return;

    s_queue = xQueueCreate(1, sizeof(st_job_t));
    if (s_queue == NULL) {
        ESP_LOGE(TAG, "queue create failed");
        return;
    }

    if (xTaskCreatePinnedToCore(storage_task, "storage", 4096, NULL,
                                3, NULL, 0) != pdPASS) {
        ESP_LOGE(TAG, "task create failed");
        return;
    }

    s_inited = true;
}

int ui_storage_fetch(int job, const sd_file_list_t **out)
{
    if (out != NULL) *out = NULL;
    if (!s_inited) {
        ui_storage_init();
        if (!s_inited) return 2;
    }

    if (s_state == 2 && s_done_job == (st_job_t)job) {
        if (out != NULL) *out = sd_get_file_list();
        return 1;
    }
    if (s_state == 3 && s_done_job == (st_job_t)job) {
        return 2;
    }

    if (s_state == 1 && s_req_job == (st_job_t)job) {
        return 0;
    }

    if (s_state != 1) {
        s_req_job = (st_job_t)job;
        s_done_job = ST_JOB_NONE;
        s_state = 1;
        if (xQueueSend(s_queue, &s_req_job, 0) != pdTRUE) {
            s_state = 0;
        }
    }
    return 0;
}

void ui_storage_reset(void)
{
    if (s_state == 1) return;
    s_state = 0;
    s_done_job = ST_JOB_NONE;
    s_req_job = ST_JOB_NONE;
}
