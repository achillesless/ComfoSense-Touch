// ============================================================================
// Evening smoke schedule - touchscreen UI
// ============================================================================
// Adds a status button to the main screen ("Smoke mode 16:30-19:30") that
// opens a settings screen: schedule on/off, start/end time, normal and smoke
// speed, months, and a "Smoke 2 h" quick button.
// The settings screen is created once, the first time it is opened.
// ============================================================================
#include "../../GUI.h"
#include "../../../schedule/schedule_ui.h"
#include <stdio.h>
#include <string.h>
#include <Arduino.h>

// The touch driver can report one tap as two quick clicks. Ignore a second
// click on the same control within this time, and toggle states ourselves
// (no LVGL auto-toggle) so a duplicate can't flip a toggle straight back.
#define TAP_DEBOUNCE_MS 500
static lv_obj_t* last_tap_obj = NULL;
static unsigned long last_tap_ms = 0;
static bool duplicate_tap(lv_obj_t* obj) {
    unsigned long now = millis();
    if (obj == last_tap_obj && now - last_tap_ms < TAP_DEBOUNCE_MS) return true;
    last_tap_obj = obj;
    last_tap_ms = now;
    return false;
}

#define COL_BG      0x000000
#define COL_PANEL   0x002138
#define COL_ACCENT  0xFFC802
#define COL_TEXT    0xFFFFFF
#define COL_MUTED   0x9AB0C0

LV_FONT_DECLARE(largebold_1);
LV_FONT_DECLARE(defaultsmall_1);

static lv_obj_t* status_btn = NULL;
static lv_obj_t* status_lbl = NULL;

static lv_obj_t* sched_screen = NULL;
static lv_obj_t* sw_enabled = NULL;
static lv_obj_t* lbl_start = NULL;
static lv_obj_t* lbl_end = NULL;
static lv_obj_t* lbl_normal = NULL;
static lv_obj_t* lbl_smoke = NULL;
static lv_obj_t* btn_month[12];
static lv_obj_t* btn_smoke_now = NULL;
static lv_obj_t* lbl_smoke_now = NULL;
static lv_obj_t* lbl_ip = NULL;
static lv_obj_t* lbl_enabled = NULL;

static schedule_ui_settings_t edit;   // values being edited

enum { F_START = 0, F_END, F_NORMAL, F_SMOKE };

static const char* level_name(uint8_t l) {
    static const char* names[] = { "Away", "1", "2", "3" };
    return l <= 3 ? names[l] : "?";
}

static void refresh_values(void) {
    char b[8];
    snprintf(b, sizeof(b), "%02d:%02d", edit.start_min / 60, edit.start_min % 60);
    lv_label_set_text(lbl_start, b);
    snprintf(b, sizeof(b), "%02d:%02d", edit.end_min / 60, edit.end_min % 60);
    lv_label_set_text(lbl_end, b);
    lv_label_set_text(lbl_normal, level_name(edit.normal_level));
    lv_label_set_text(lbl_smoke, level_name(edit.smoke_level));
    if (edit.enabled) lv_obj_add_state(sw_enabled, LV_STATE_CHECKED);
    else lv_obj_remove_state(sw_enabled, LV_STATE_CHECKED);
    lv_label_set_text(lbl_enabled, edit.enabled ? "ON" : "OFF");
    lv_obj_set_style_text_color(lbl_enabled, lv_color_hex(edit.enabled ? COL_ACCENT : COL_MUTED), 0);
    for (int i = 0; i < 12; i++) {
        bool on = edit.month_mask & (1 << i);
        // Colours set directly (not via LVGL state styles) so on/off is unmistakable
        lv_obj_set_style_bg_color(btn_month[i], lv_color_hex(on ? COL_ACCENT : COL_PANEL), 0);
        lv_obj_set_style_border_width(btn_month[i], on ? 0 : 1, 0);
        lv_obj_t* l = lv_obj_get_child(btn_month[i], 0);
        if (l) lv_obj_set_style_text_color(l, lv_color_hex(on ? 0x000000 : COL_MUTED), 0);
        lv_obj_invalidate(btn_month[i]);
    }
    lv_label_set_text(lbl_smoke_now, schedule_ui_smoke_active() ? "Stop smoke" : "Smoke 2 h");
    char ip[64];
    schedule_ui_ip_text(ip, sizeof(ip));
    lv_label_set_text(lbl_ip, ip);
    GUI_request_display_refresh();
}

// ---------------------------------------------------------------------------
// Event handlers
// ---------------------------------------------------------------------------
static void step_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e))) return;
    int code = (int)(intptr_t)lv_event_get_user_data(e);
    int field = code / 2;
    int dir = (code % 2) ? 1 : -1;
    switch (field) {
        case F_START: edit.start_min = (uint16_t)((edit.start_min + 1440 + dir * 15) % 1440); break;
        case F_END:   edit.end_min = (uint16_t)((edit.end_min + 1440 + dir * 15) % 1440); break;
        case F_NORMAL: {
            int v = edit.normal_level + dir;
            if (v >= 0 && v <= 3) edit.normal_level = (uint8_t)v;
            break;
        }
        case F_SMOKE: {
            int v = edit.smoke_level + dir;
            if (v >= 0 && v <= 3) edit.smoke_level = (uint8_t)v;
            break;
        }
    }
    refresh_values();
}

static void enabled_cb(lv_event_t* e) {
    if (duplicate_tap(sw_enabled)) return;
    edit.enabled = !edit.enabled;
    refresh_values();
}

static void month_cb(lv_event_t* e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (duplicate_tap(btn_month[i])) return;
    edit.month_mask ^= (1 << i);
    refresh_values();
}

static void back_to_main(void) {
    lv_screen_load(GUI_Screen__screen);
    GUI_schedule_update_status();
    GUI_request_display_refresh();
}

static void save_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e))) return;
    schedule_ui_set(&edit);
    back_to_main();
}

static void cancel_cb(lv_event_t* e) {
    back_to_main();
}

static void setup_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e))) return;
    GUI_setup_open();      // WiFi picker, screen flip; Back returns here
}

static void smoke_now_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e))) return;
    schedule_ui_smoke_now(schedule_ui_smoke_active() ? 0 : 120);
    back_to_main();
}

// ---------------------------------------------------------------------------
// Building blocks
// ---------------------------------------------------------------------------
static lv_obj_t* make_button(lv_obj_t* parent, int x, int y, int w, int h, const char* text,
                             bool primary, lv_event_cb_t cb, void* user, lv_obj_t** label_out) {
    lv_obj_t* b = lv_button_create(parent);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(primary ? COL_ACCENT : COL_PANEL), 0);
    lv_obj_set_style_border_color(b, lv_color_hex(COL_ACCENT), 0);
    lv_obj_set_style_border_width(b, primary ? 0 : 1, 0);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, &largebold_1, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(primary ? 0x000000 : COL_ACCENT), 0);
    lv_obj_center(l);
    if (label_out) *label_out = l;
    return b;
}

static lv_obj_t* make_text(lv_obj_t* parent, int x, int y, const char* text, const lv_font_t* font,
                           uint32_t color) {
    lv_obj_t* l = lv_label_create(parent);
    lv_obj_set_pos(l, x, y);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    return l;
}

// A row "Name   [-] value [+]"
static lv_obj_t* make_stepper(lv_obj_t* parent, int y, const char* name, int field) {
    make_text(parent, 20, y + 12, name, &largebold_1, COL_TEXT);
    make_button(parent, 250, y, 56, 44, "-", false, step_cb, (void*)(intptr_t)(field * 2), NULL);
    make_button(parent, 404, y, 56, 44, "+", false, step_cb, (void*)(intptr_t)(field * 2 + 1), NULL);
    lv_obj_t* v = lv_label_create(parent);
    lv_obj_set_style_text_font(v, &largebold_1, 0);
    lv_obj_set_style_text_color(v, lv_color_hex(COL_ACCENT), 0);
    lv_obj_set_width(v, 90);
    lv_obj_set_style_text_align(v, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(v, 310, y + 12);
    lv_label_set_text(v, "--");
    return v;
}

static void build_screen(void) {
    sched_screen = lv_obj_create(NULL);
    lv_obj_remove_flag(sched_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(sched_screen, lv_color_hex(COL_BG), 0);
    lv_obj_set_style_bg_opa(sched_screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(sched_screen, 0, 0);

    make_text(sched_screen, 20, 8, "Smoke schedule", &largebold_1, COL_ACCENT);
    lbl_ip = make_text(sched_screen, 20, 32, "", &defaultsmall_1, COL_MUTED);
    lv_obj_set_width(lbl_ip, 330);
    lv_label_set_long_mode(lbl_ip, LV_LABEL_LONG_DOT);
    make_button(sched_screen, 360, 4, 100, 44, "Setup", false, setup_cb, NULL, NULL);

    // Schedule on/off
    make_text(sched_screen, 20, 64, "Schedule on", &largebold_1, COL_TEXT);
    sw_enabled = lv_switch_create(sched_screen);
    lv_obj_set_pos(sw_enabled, 380, 56);
    lv_obj_set_size(sw_enabled, 80, 40);
    // Off: light grey track with an outline, clearly visible on black. On: yellow.
    lv_obj_set_style_bg_color(sw_enabled, lv_color_hex(0x5A6B78), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sw_enabled, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(sw_enabled, lv_color_hex(0xB0BEC8), LV_PART_MAIN);
    lv_obj_set_style_border_width(sw_enabled, 2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw_enabled, lv_color_hex(COL_ACCENT), LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(sw_enabled, lv_color_hex(0xFFFFFF), LV_PART_KNOB);
    lbl_enabled = make_text(sched_screen, 318, 64, "OFF", &largebold_1, COL_MUTED);
    lv_obj_remove_flag(sw_enabled, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_add_event_cb(sw_enabled, enabled_cb, LV_EVENT_CLICKED, NULL);

    lbl_start  = make_stepper(sched_screen, 108, "Start", F_START);
    lbl_end    = make_stepper(sched_screen, 160, "End", F_END);
    lbl_normal = make_stepper(sched_screen, 212, "Normal speed", F_NORMAL);
    lbl_smoke  = make_stepper(sched_screen, 264, "Smoke speed", F_SMOKE);

    // Months: 2 rows of 6 toggle buttons
    static const char* mnames[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    for (int i = 0; i < 12; i++) {
        int col = i % 6, row = i / 6;
        lv_obj_t* b = lv_button_create(sched_screen);
        lv_obj_set_pos(b, 20 + col * 75, 320 + row * 42);
        lv_obj_set_size(b, 68, 36);
        lv_obj_set_style_radius(b, 6, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_set_style_bg_color(b, lv_color_hex(COL_PANEL), 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(b, lv_color_hex(0x456070), 0);
        lv_obj_add_event_cb(b, month_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        lv_obj_t* l = lv_label_create(b);
        lv_label_set_text(l, mnames[i]);
        lv_obj_set_style_text_font(l, &defaultsmall_1, 0);
        lv_obj_set_style_text_color(l, lv_color_hex(COL_TEXT), 0);
        lv_obj_center(l);
        btn_month[i] = b;
    }

    // Bottom buttons
    btn_smoke_now = make_button(sched_screen, 20, 412, 150, 52, "Smoke 2 h", false, smoke_now_cb, NULL, &lbl_smoke_now);
    make_button(sched_screen, 180, 412, 130, 52, "Cancel", false, cancel_cb, NULL, NULL);
    make_button(sched_screen, 320, 412, 140, 52, "Save", true, save_cb, NULL, NULL);
}

static void open_cb(lv_event_t* e) {
    if (duplicate_tap(status_btn)) return;
    if (!sched_screen) build_screen();
    if (!schedule_ui_get(&edit)) return;
    refresh_values();
    lv_screen_load(sched_screen);
    GUI_request_display_refresh();
}

// ---------------------------------------------------------------------------
// Main-screen status button
// ---------------------------------------------------------------------------
void GUI_schedule_update_status(void) {
    if (!status_lbl) return;
    char buf[48];
    schedule_ui_status_text(buf, sizeof(buf) - 4);
    if (!buf[0]) strcpy(buf, "Schedule");
    strcat(buf, "  >");
    const char* cur = lv_label_get_text(status_lbl);
    if (cur && strcmp(cur, buf) == 0) return;
    lv_label_set_text(status_lbl, buf);
    lv_obj_set_style_text_color(status_lbl,
        lv_color_hex(schedule_ui_smoke_active() ? COL_ACCENT : COL_MUTED), 0);
    GUI_request_display_refresh();
}

void GUI_schedule_show_message(const char* msg) {
    if (!status_lbl) return;
    lv_label_set_text(status_lbl, msg);
    lv_obj_set_style_text_color(status_lbl, lv_color_hex(COL_ACCENT), 0);
}

static void status_timer_cb(lv_timer_t* t) {
    // Only touch the main screen while it is shown
    if (lv_screen_active() == GUI_Screen__screen) GUI_schedule_update_status();
}

void GUI_schedule_init(void) {
    status_btn = lv_button_create(GUI_Screen__screen);
    lv_obj_set_size(status_btn, 330, 30);
    lv_obj_set_align(status_btn, LV_ALIGN_CENTER);
    lv_obj_set_pos(status_btn, 0, 137);
    lv_obj_set_style_bg_opa(status_btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(status_btn, 0, 0);
    lv_obj_set_style_border_width(status_btn, 0, 0);
    lv_obj_set_style_pad_all(status_btn, 0, 0);
    lv_obj_add_event_cb(status_btn, open_cb, LV_EVENT_CLICKED, NULL);

    status_lbl = lv_label_create(status_btn);
    lv_obj_set_style_text_font(status_lbl, &defaultsmall_1, 0);
    lv_obj_set_style_text_color(status_lbl, lv_color_hex(COL_MUTED), 0);
    lv_label_set_text(status_lbl, "Schedule  >");
    lv_obj_center(status_lbl);

    lv_timer_create(status_timer_cb, 5000, NULL);
}
