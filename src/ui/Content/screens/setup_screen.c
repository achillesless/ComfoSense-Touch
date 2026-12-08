// ============================================================================
// Setup screens - WiFi picker and screen orientation
// ============================================================================
// Opened by tapping the WiFi icon on the main screen, or "Setup" on the
// schedule screen.
//   Setup:    WiFi status, "Choose WiFi", "Turn screen upside down", Back
//   WiFi:     scans and lists the 2.4 GHz networks the board can see
//   Password: on-screen keyboard; Connect joins the network without a restart
// A network is saved (and used after a restart) only once it has connected.
// If it can't connect within 20 s, the board goes back to the previous one.
// ============================================================================
#include "../../GUI.h"
#include "../../../wifi/wifi_ui.h"
#include <stdio.h>
#include <string.h>
#include <Arduino.h>

#define COL_BG      0x000000
#define COL_PANEL   0x002138
#define COL_ACCENT  0xFFC802
#define COL_TEXT    0xFFFFFF
#define COL_MUTED   0x9AB0C0
#define COL_BAD     0xFF7A59

LV_FONT_DECLARE(largebold_1);
LV_FONT_DECLARE(defaultsmall_1);

#define MAX_NETS 20

// One tap can arrive as two clicks from the touch driver: ignore a repeat on
// the same control within this time.
static lv_obj_t* last_tap_obj = NULL;
static unsigned long last_tap_ms = 0;
static bool duplicate_tap(lv_obj_t* obj, unsigned long window_ms) {
    unsigned long now = millis();
    if (obj == last_tap_obj && now - last_tap_ms < window_ms) return true;
    last_tap_obj = obj;
    last_tap_ms = now;
    return false;
}

static lv_obj_t* return_screen = NULL;     // where "Back" goes

static lv_obj_t* setup_scr = NULL;
static lv_obj_t* lbl_wifi_state = NULL;
static lv_obj_t* lbl_flip = NULL;
static lv_timer_t* setup_timer = NULL;

static lv_obj_t* wifi_scr = NULL;
static lv_obj_t* net_list = NULL;
static lv_obj_t* lbl_scan = NULL;
static lv_timer_t* scan_timer = NULL;
static wifi_ui_net_t nets[MAX_NETS];
static int net_count = 0;

static lv_obj_t* pass_scr = NULL;
static lv_obj_t* lbl_pass_net = NULL;
static lv_obj_t* ta_pass = NULL;
static lv_obj_t* lbl_show = NULL;
static lv_obj_t* kb = NULL;
static char chosen_ssid[33];

static void open_setup(void);
static void open_wifi(void);

// ---------------------------------------------------------------------------
// Building blocks (same look as the schedule screen)
// ---------------------------------------------------------------------------
static lv_obj_t* new_screen(void) {
    lv_obj_t* s = lv_obj_create(NULL);
    lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s, lv_color_hex(COL_BG), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(s, 0, 0);
    return s;
}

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

static void show(lv_obj_t* scr) {
    lv_screen_load(scr);
    GUI_request_display_refresh();
}

// ---------------------------------------------------------------------------
// Setup screen
// ---------------------------------------------------------------------------
static void refresh_setup(void) {
    if (!setup_scr) return;
    char buf[160];
    int st = wifi_ui_state(buf, sizeof(buf));
    lv_label_set_text(lbl_wifi_state, buf);
    lv_obj_set_style_text_color(lbl_wifi_state,
        lv_color_hex(st == 2 ? COL_ACCENT : st == 3 ? COL_BAD : COL_TEXT), 0);
    lv_label_set_text(lbl_flip, display_ui_get_flip() ? "Turned upside down: ON" : "Turned upside down: OFF");
    GUI_request_display_refresh();
}

static void setup_timer_cb(lv_timer_t* t) {
    if (lv_screen_active() == setup_scr) refresh_setup();
}

static void back_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e), 500)) return;
    lv_obj_t* to = return_screen ? return_screen : GUI_Screen__screen;
    show(to);
    if (to == GUI_Screen__screen) GUI_schedule_update_status();
}

static void choose_wifi_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e), 500)) return;
    open_wifi();
}

static void flip_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e), 800)) return;
    display_ui_set_flip(!display_ui_get_flip());
    refresh_setup();
}

static void build_setup(void) {
    setup_scr = new_screen();
    make_text(setup_scr, 20, 8, "Setup", &largebold_1, COL_ACCENT);

    make_text(setup_scr, 20, 56, "WiFi", &largebold_1, COL_TEXT);
    lbl_wifi_state = make_text(setup_scr, 20, 88, "", &lv_font_montserrat_20, COL_TEXT);
    lv_obj_set_width(lbl_wifi_state, 440);
    lv_label_set_long_mode(lbl_wifi_state, LV_LABEL_LONG_WRAP);
    make_button(setup_scr, 20, 176, 440, 56, "Choose WiFi", true, choose_wifi_cb, NULL, NULL);

    make_text(setup_scr, 20, 262, "Screen", &largebold_1, COL_TEXT);
    lbl_flip = make_text(setup_scr, 20, 294, "", &lv_font_montserrat_20, COL_MUTED);
    make_button(setup_scr, 20, 326, 440, 56, "Turn screen upside down", false, flip_cb, NULL, NULL);

    make_button(setup_scr, 20, 412, 440, 52, "Back", false, back_cb, NULL, NULL);
    setup_timer = lv_timer_create(setup_timer_cb, 1000, NULL);
}

static void open_setup(void) {
    if (!setup_scr) build_setup();
    refresh_setup();
    show(setup_scr);
}

void GUI_setup_open(void) {
    lv_obj_t* cur = lv_screen_active();
    if (cur != setup_scr && cur != wifi_scr && cur != pass_scr) return_screen = cur;
    open_setup();
}

// ---------------------------------------------------------------------------
// WiFi list screen
// ---------------------------------------------------------------------------
static void connect_to(const char* ssid, const char* pass) {
    wifi_ui_connect(ssid, pass);
    open_setup();                 // shows "Connecting to ..." and then the result
}

static void net_cb(lv_event_t* e) {
    lv_obj_t* b = lv_event_get_target(e);
    if (duplicate_tap(b, 500)) return;
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (i < 0 || i >= net_count) return;
    strncpy(chosen_ssid, nets[i].ssid, sizeof(chosen_ssid) - 1);
    chosen_ssid[sizeof(chosen_ssid) - 1] = 0;
    if (!nets[i].secure) { connect_to(chosen_ssid, ""); return; }
    // ask for the password
    char t[64];
    snprintf(t, sizeof(t), "Network: %s", chosen_ssid);
    lv_label_set_text(lbl_pass_net, t);
    lv_textarea_set_text(ta_pass, "");
    lv_textarea_set_password_mode(ta_pass, true);
    lv_label_set_text(lbl_show, "Show");
    show(pass_scr);
}

static const char* strength(int8_t rssi) {
    return rssi >= -60 ? "strong" : rssi >= -72 ? "good" : rssi >= -82 ? "weak" : "very weak";
}

static void fill_list(void) {
    lv_obj_clean(net_list);
    for (int i = 0; i < net_count; i++) {
        lv_obj_t* b = lv_list_add_button(net_list, nets[i].secure ? LV_SYMBOL_WIFI : LV_SYMBOL_WARNING, nets[i].ssid);
        lv_obj_set_height(b, 52);
        lv_obj_set_style_bg_color(b, lv_color_hex(COL_PANEL), 0);
        lv_obj_set_style_text_color(b, lv_color_hex(COL_TEXT), 0);
        lv_obj_set_style_text_font(b, &lv_font_montserrat_20, 0);
        lv_obj_set_style_border_color(b, lv_color_hex(0x456070), 0);
        lv_obj_add_event_cb(b, net_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        lv_obj_t* r = lv_label_create(b);
        lv_label_set_text(r, nets[i].secure ? strength(nets[i].rssi) : "open");
        lv_obj_set_style_text_font(r, &defaultsmall_1, 0);
        lv_obj_set_style_text_color(r, lv_color_hex(COL_MUTED), 0);
        lv_obj_set_flex_grow(lv_obj_get_child(b, 1), 1);   // name label takes the free width
    }
}

static void scan_timer_cb(lv_timer_t* t) {
    int n = wifi_ui_scan_poll(nets, MAX_NETS);
    if (n == -1) return;                                   // still scanning
    lv_timer_pause(scan_timer);
    if (n == -2) {
        lv_label_set_text(lbl_scan, "Scan failed - tap Scan to try again");
        net_count = 0;
    } else {
        net_count = n;
        char b[64];
        if (n == 0) snprintf(b, sizeof(b), "No networks found. Only 2.4 GHz WiFi works.");
        else snprintf(b, sizeof(b), "%d network%s found. Tap one to join.", n, n == 1 ? "" : "s");
        lv_label_set_text(lbl_scan, b);
    }
    fill_list();
    GUI_request_display_refresh();
}

static void start_scan(void) {
    net_count = 0;
    lv_obj_clean(net_list);
    lv_label_set_text(lbl_scan, "Scanning ...");
    wifi_ui_scan_start();
    lv_timer_resume(scan_timer);
    GUI_request_display_refresh();
}

static void rescan_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e), 800)) return;
    start_scan();
}

static void wifi_back_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e), 500)) return;
    lv_timer_pause(scan_timer);
    open_setup();
}

static void build_wifi(void) {
    wifi_scr = new_screen();
    make_text(wifi_scr, 20, 8, "Choose WiFi", &largebold_1, COL_ACCENT);
    make_button(wifi_scr, 340, 4, 120, 44, "Scan", false, rescan_cb, NULL, NULL);
    lbl_scan = make_text(wifi_scr, 20, 56, "", &defaultsmall_1, COL_MUTED);

    net_list = lv_list_create(wifi_scr);
    lv_obj_set_pos(net_list, 20, 84);
    lv_obj_set_size(net_list, 440, 316);
    lv_obj_set_style_bg_color(net_list, lv_color_hex(COL_BG), 0);
    lv_obj_set_style_border_width(net_list, 0, 0);
    lv_obj_set_style_pad_row(net_list, 6, 0);
    lv_obj_set_style_pad_all(net_list, 0, 0);

    make_button(wifi_scr, 20, 412, 440, 52, "Back", false, wifi_back_cb, NULL, NULL);
    scan_timer = lv_timer_create(scan_timer_cb, 300, NULL);
    lv_timer_pause(scan_timer);
}

static void open_wifi(void) {
    if (!wifi_scr) build_wifi();
    show(wifi_scr);
    start_scan();
}

// ---------------------------------------------------------------------------
// Password screen
// ---------------------------------------------------------------------------
static void do_connect(void) {
    const char* p = lv_textarea_get_text(ta_pass);
    connect_to(chosen_ssid, p ? p : "");
}

static void connect_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e), 800)) return;
    do_connect();
}

static void pass_cancel_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e), 500)) return;
    show(wifi_scr);
}

static void show_cb(lv_event_t* e) {
    if (duplicate_tap(lv_event_get_target(e), 500)) return;
    bool hidden = lv_textarea_get_password_mode(ta_pass);
    lv_textarea_set_password_mode(ta_pass, !hidden);
    lv_label_set_text(lbl_show, hidden ? "Hide" : "Show");
}

// Keyboard: drop a repeated key from the double-click quirk, then let LVGL type it.
// The OK key connects, the keyboard-close key goes back.
static void kb_cb(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        static uint32_t last_btn = 0xFFFF;
        static unsigned long last_ms = 0;
        uint32_t btn = lv_buttonmatrix_get_selected_button(kb);
        unsigned long now = millis();
        if (btn == last_btn && now - last_ms < 180) return;
        last_btn = btn;
        last_ms = now;
        const char* txt = lv_buttonmatrix_get_button_text(kb, btn);
        if (txt && strcmp(txt, LV_SYMBOL_OK) == 0) { do_connect(); return; }
        if (txt && strcmp(txt, LV_SYMBOL_KEYBOARD) == 0) { show(wifi_scr); return; }
        lv_keyboard_def_event_cb(e);
        GUI_request_display_refresh();
    }
}

static void build_pass(void) {
    pass_scr = new_screen();
    make_text(pass_scr, 20, 8, "WiFi password", &largebold_1, COL_ACCENT);
    lbl_pass_net = make_text(pass_scr, 20, 40, "", &lv_font_montserrat_20, COL_TEXT);

    ta_pass = lv_textarea_create(pass_scr);
    lv_obj_set_pos(ta_pass, 20, 72);
    lv_obj_set_size(ta_pass, 330, 52);
    lv_textarea_set_one_line(ta_pass, true);
    lv_textarea_set_max_length(ta_pass, 63);
    lv_textarea_set_password_mode(ta_pass, true);
    lv_textarea_set_password_show_time(ta_pass, 800);
    lv_obj_set_style_text_font(ta_pass, &lv_font_montserrat_20, 0);
    lv_obj_add_state(ta_pass, LV_STATE_FOCUSED);            // keep the cursor showing
    make_button(pass_scr, 360, 72, 100, 52, "Show", false, show_cb, NULL, &lbl_show);

    make_button(pass_scr, 20, 134, 210, 52, "Cancel", false, pass_cancel_cb, NULL, NULL);
    make_button(pass_scr, 250, 134, 210, 52, "Connect", true, connect_cb, NULL, NULL);

    kb = lv_keyboard_create(pass_scr);
    lv_obj_set_size(kb, 480, 280);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_text_font(kb, &lv_font_montserrat_20, 0);
    lv_keyboard_set_textarea(kb, ta_pass);
    lv_obj_remove_event_cb(kb, lv_keyboard_def_event_cb);  // replaced by kb_cb
    lv_obj_add_event_cb(kb, kb_cb, LV_EVENT_VALUE_CHANGED, NULL);
}

// ---------------------------------------------------------------------------
// Entry points
// ---------------------------------------------------------------------------
static void wifi_icon_cb(lv_event_t* e) {
    if (duplicate_tap(GUI_Image__screen__wifi, 500)) return;
    GUI_setup_open();
}

void GUI_setup_init(void) {
    build_pass();          // small; built now so the keyboard is ready
    // Tapping the WiFi icon on the main screen opens Setup
    lv_obj_add_flag(GUI_Image__screen__wifi, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(GUI_Image__screen__wifi, LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_set_ext_click_area(GUI_Image__screen__wifi, 24);
    lv_obj_add_event_cb(GUI_Image__screen__wifi, wifi_icon_cb, LV_EVENT_CLICKED, NULL);
}
