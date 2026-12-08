#ifndef SCHEDULE_UI_H
#define SCHEDULE_UI_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

// C interface for the LVGL UI (implemented in schedule_manager.cpp)
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    bool enabled;
    uint8_t normal_level;
    uint8_t smoke_level;
    uint16_t start_min;
    uint16_t end_min;
    uint16_t month_mask;
} schedule_ui_settings_t;

bool schedule_ui_get(schedule_ui_settings_t* out);
void schedule_ui_set(const schedule_ui_settings_t* in);
void schedule_ui_smoke_now(uint16_t minutes);
bool schedule_ui_smoke_active(void);
void schedule_ui_status_text(char* buf, size_t len);
void schedule_ui_ip_text(char* buf, size_t len);
void schedule_ui_log(const char* msg);
#ifdef __cplusplus
}
#endif

#endif
