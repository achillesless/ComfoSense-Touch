#ifndef WIFI_UI_H
#define WIFI_UI_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

// C interface for the on-screen WiFi picker and the screen flip setting
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    char ssid[33];
    int8_t rssi;
    bool secure;
} wifi_ui_net_t;

void wifi_ui_scan_start(void);
int  wifi_ui_scan_poll(wifi_ui_net_t* out, int max);   // -1 scanning, -2 failed, else count
void wifi_ui_connect(const char* ssid, const char* pass);
int  wifi_ui_state(char* buf, size_t len);            // 0 not connected, 1 connecting, 2 connected, 3 failed

bool display_ui_get_flip(void);                        // implemented in main.cpp
void display_ui_set_flip(bool flip);
#ifdef __cplusplus
}
#endif

#endif
