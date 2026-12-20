#include "schedule_manager.h"
#include "../comfoair/control_manager.h"
#include "../mqtt/mqtt.h"
#include "../secrets.h"
#include <Preferences.h>
#include <WiFi.h>

#include "../serial_logger.h"
#define Serial LogSerial

// ---------------------------------------------------------------------------
// Defaults (used until settings are saved from the screen, web page or MQTT)
// ---------------------------------------------------------------------------
#ifndef SCHEDULE_ENABLED
#define SCHEDULE_ENABLED true
#endif
#ifndef SCHEDULE_NORMAL_LEVEL
#define SCHEDULE_NORMAL_LEVEL 1
#endif
#ifndef SCHEDULE_SMOKE_LEVEL
#define SCHEDULE_SMOKE_LEVEL 0
#endif
#ifndef SCHEDULE_START
#define SCHEDULE_START "16:30"
#endif
#ifndef SCHEDULE_END
#define SCHEDULE_END "19:30"
#endif
#ifndef SCHEDULE_MONTHS
#define SCHEDULE_MONTHS "10,11,12,1,2,3"
#endif

namespace comfoair {

static ScheduleManager* g_schedule = nullptr;

static const unsigned long EVAL_INTERVAL_MS = 5000;
static const unsigned long STARTUP_DELAY_MS = 20000;          // let CAN/MVHR settle
static const unsigned long PUBLISH_INTERVAL_MS = 600000;      // 10 min
static const unsigned long MAX_DEFER_MS = 60UL * 60UL * 1000UL; // physical boost: wait max 1 h

// Manual "smoke now" is tracked with millis() so it also works before the
// clock is known.
static unsigned long smoke_now_end_ms = 0;
static bool smoke_now_active() {
    return smoke_now_end_ms != 0 && (long)(smoke_now_end_ms - millis()) > 0;
}

ScheduleManager::ScheduleManager()
    : control(nullptr), mqtt(nullptr), applied(STATE_UNKNOWN), smoke_now_until(0),
      skip_until(0), last_eval(0), last_publish(0), defer_since(0),
      restore_level(SCHEDULE_NORMAL_LEVEL), publish_pending(false), test_offset(0) {
    settings.enabled = SCHEDULE_ENABLED;
    settings.normal_level = SCHEDULE_NORMAL_LEVEL;
    settings.smoke_level = SCHEDULE_SMOKE_LEVEL;
    parseHHMM(SCHEDULE_START, &settings.start_min);
    parseHHMM(SCHEDULE_END, &settings.end_min);
    settings.month_mask = parseMonthList(SCHEDULE_MONTHS);
}

// ---------------------------------------------------------------------------
// Persistence
// ---------------------------------------------------------------------------
void ScheduleManager::setup() {
    g_schedule = this;
    Preferences p;
    if (p.begin("schedule", true)) {
        if (p.isKey("st")) {
            settings.enabled = p.getBool("en", settings.enabled);
            settings.normal_level = p.getUChar("nl", settings.normal_level);
            settings.smoke_level = p.getUChar("sl", settings.smoke_level);
            settings.start_min = p.getUShort("st", settings.start_min);
            settings.end_min = p.getUShort("et", settings.end_min);
            settings.month_mask = p.getUShort("mm", settings.month_mask);
            Serial.println("Schedule: Loaded settings from flash");
        } else {
            Serial.println("Schedule: No saved settings - using defaults from secrets.h");
        }
        p.end();
    }
    Serial.printf("Schedule: %s, normal=%d, smoke=%d, window %s-%s, months %s\n",
                  settings.enabled ? "ON" : "OFF", settings.normal_level, settings.smoke_level,
                  minutesToHHMM(settings.start_min).c_str(), minutesToHHMM(settings.end_min).c_str(),
                  monthsToList(settings.month_mask).c_str());
}

void ScheduleManager::save() {
    Preferences p;
    if (p.begin("schedule", false)) {
        p.putBool("en", settings.enabled);
        p.putUChar("nl", settings.normal_level);
        p.putUChar("sl", settings.smoke_level);
        p.putUShort("st", settings.start_min);
        p.putUShort("et", settings.end_min);
        p.putUShort("mm", settings.month_mask);
        p.end();
    }
}

// ---------------------------------------------------------------------------
// Time helpers
// ---------------------------------------------------------------------------
time_t ScheduleManager::now() const {
    return time(nullptr) + test_offset;
}

bool ScheduleManager::clockValid() const {
    time_t t = now();
    struct tm lt;
    localtime_r(&t, &lt);
    return lt.tm_year > (2020 - 1900);
}

bool ScheduleManager::inWindow(const struct tm& t) const {
    uint16_t m = t.tm_hour * 60 + t.tm_min;
    uint16_t s = settings.start_min, e = settings.end_min;
    if (s == e) return false;
    if (s < e) return m >= s && m < e;
    return m >= s || m < e;  // overnight window
}

time_t ScheduleManager::windowEnd(time_t t) const {
    struct tm lt;
    localtime_r(&t, &lt);
    lt.tm_hour = settings.end_min / 60;
    lt.tm_min = settings.end_min % 60;
    lt.tm_sec = 0;
    time_t end = mktime(&lt);
    if (end <= t) end += 86400;
    return end;
}

ScheduleManager::State ScheduleManager::desiredState(time_t t) const {
    if (smoke_now_active()) return STATE_SMOKE;
    if (!settings.enabled) return STATE_IDLE;
    struct tm lt;
    localtime_r(&t, &lt);
    bool month_ok = settings.month_mask & (1 << lt.tm_mon);
    if (month_ok && inWindow(lt) && !(skip_until > t)) return STATE_SMOKE;
    return STATE_NORMAL;
}

time_t ScheduleManager::smokeUntil() const {
    if (applied != STATE_SMOKE) return 0;
    time_t t = now();
    if (smoke_now_active()) return t + (time_t)((smoke_now_end_ms - millis() + 999) / 1000);
    return windowEnd(t);
}

// ---------------------------------------------------------------------------
// Main logic
// ---------------------------------------------------------------------------
void ScheduleManager::loop() {
    unsigned long ms = millis();
    if (ms < STARTUP_DELAY_MS) return;

    if (ms - last_eval >= EVAL_INTERVAL_MS) {
        last_eval = ms;
        evaluate(false);
    }
    if (publish_pending || ms - last_publish >= PUBLISH_INTERVAL_MS) {
        publishState();
    }
}

void ScheduleManager::evaluate(bool force) {
    State desired;
    if (clockValid()) {
        desired = desiredState(now());
    } else {
        // Without a clock only the manual "smoke now" can run.
        if (smoke_now_active()) desired = STATE_SMOKE;
        else if (applied == STATE_SMOKE) desired = STATE_IDLE;
        else return;
    }
    if (desired != applied || force) apply(desired);
}

void ScheduleManager::apply(State s) {
    int level = -1;
    switch (s) {
        case STATE_SMOKE:  level = settings.smoke_level; break;
        case STATE_NORMAL:
        case STATE_IDLE:   level = (applied == STATE_SMOKE) ? restore_level : -1; break;
        default: break;
    }

    if (level >= 0 && control) {
        // A wall boost switch (Option Box) runs the unit at speed 3 on its own
        // timer. Don't cut it short: wait until it ends (max 1 hour).
        if (!control->isBoostActive() && control->getCurrentFanSpeed() == 3 && level != 3) {
            if (defer_since == 0) {
                defer_since = millis();
                Serial.println("Schedule: Unit is on speed 3 (boost) - waiting before changing speed");
            }
            if (millis() - defer_since < MAX_DEFER_MS) return;
        }
        defer_since = 0;
        if (s == STATE_SMOKE && applied != STATE_SMOKE)
            restore_level = control->isFanSpeedKnown() ? control->getCurrentFanSpeed() : settings.normal_level;
        Serial.printf("Schedule: %s -> setting speed %d\n",
                      s == STATE_SMOKE ? "Smoke mode" : "Smoke ended", level);
        control->applyScheduledSpeed((uint8_t)level);
    } else if (level < 0) {
        defer_since = 0;
    }

    bool entering_smoke = (s == STATE_SMOKE && applied != STATE_SMOKE);
    applied = s;
    publish_pending = true;
    if (entering_smoke && clockValid()) {
        time_t until = smokeUntil();
        if (until) {
            struct tm lt;
            localtime_r(&until, &lt);
            Serial.printf("Schedule: Smoke mode until %02d:%02d\n", lt.tm_hour, lt.tm_min);
        }
    }
}

void ScheduleManager::onManualSpeedChange() {
    if (applied != STATE_SMOKE) return;
    smoke_now_end_ms = 0;
    time_t t = now();
    if (clockValid()) {
        struct tm lt;
        localtime_r(&t, &lt);
        if (inWindow(lt)) skip_until = windowEnd(t);
    }
    applied = STATE_NORMAL;  // keep the user's speed, don't send anything
    publish_pending = true;
    Serial.println("Schedule: Manual speed change - smoke mode ended for this evening");
}

void ScheduleManager::startSmokeNow(uint16_t minutes) {
    if (minutes == 0) {
        smoke_now_end_ms = 0;
        Serial.println("Schedule: Smoke-now cancelled");
        // Leaving a manual smoke period inside the window should not restart it
        if (clockValid()) {
            time_t t = now();
            struct tm lt;
            localtime_r(&t, &lt);
            if (inWindow(lt)) skip_until = windowEnd(t);
        }
    } else {
        if (minutes > 720) minutes = 720;
        smoke_now_end_ms = millis() + (unsigned long)minutes * 60000UL;
        if (smoke_now_end_ms == 0) smoke_now_end_ms = 1;
        skip_until = 0;
        Serial.printf("Schedule: Smoke-now for %d minutes\n", minutes);
    }
    evaluate(false);
    publish_pending = true;
}

bool ScheduleManager::updateSettings(const ScheduleSettings& in) {
    if (in.normal_level > 3 || in.smoke_level > 3) return false;
    if (in.start_min >= 1440 || in.end_min >= 1440) return false;
    settings = in;
    settings.month_mask &= 0x0FFF;
    save();
    skip_until = 0;
    Serial.printf("Schedule: Settings saved - %s, normal=%d, smoke=%d, window %s-%s, months %s\n",
                  settings.enabled ? "ON" : "OFF", settings.normal_level, settings.smoke_level,
                  minutesToHHMM(settings.start_min).c_str(), minutesToHHMM(settings.end_min).c_str(),
                  monthsToList(settings.month_mask).c_str());
    if (millis() >= STARTUP_DELAY_MS) {
        // Re-apply the current state's level so a changed speed takes effect now
        State desired = clockValid() ? desiredState(now()) : applied;
        if (desired == applied && applied != STATE_IDLE && applied != STATE_UNKNOWN) apply(applied);
        else evaluate(false);
    }
    publish_pending = true;
    return true;
}

// ---------------------------------------------------------------------------
// Status text / JSON
// ---------------------------------------------------------------------------
String ScheduleManager::statusText() const {
    if (applied == STATE_SMOKE) {
        time_t until = smokeUntil();
        if (until && clockValid()) {
            struct tm lt;
            localtime_r(&until, &lt);
            char buf[40];
            snprintf(buf, sizeof(buf), "Smoke mode until %02d:%02d", lt.tm_hour, lt.tm_min);
            return String(buf);
        }
        return String("Smoke mode on");
    }
    if (!settings.enabled) return String("Evening schedule off");
    if (!clockValid()) return String("Schedule: waiting for clock");
    time_t t = now();
    struct tm lt;
    localtime_r(&t, &lt);
    if (!(settings.month_mask & (1 << lt.tm_mon))) return String("Evening schedule: off-season");
    return "Smoke mode " + minutesToHHMM(settings.start_min) + "-" + minutesToHHMM(settings.end_min);
}

String ScheduleManager::toJson() const {
    char clock[24] = "";
    bool valid = clockValid();
    if (valid) {
        time_t t = now();
        struct tm lt;
        localtime_r(&t, &lt);
        strftime(clock, sizeof(clock), "%Y-%m-%d %H:%M", &lt);
    }
    String until = "";
    time_t u = smokeUntil();
    if (u && valid) {
        struct tm lt;
        localtime_r(&u, &lt);
        char b[8];
        snprintf(b, sizeof(b), "%02d:%02d", lt.tm_hour, lt.tm_min);
        until = b;
    }
    String j = "{";
    j += "\"enabled\":" + String(settings.enabled ? "true" : "false");
    j += ",\"normal_level\":" + String(settings.normal_level);
    j += ",\"smoke_level\":" + String(settings.smoke_level);
    j += ",\"start\":\"" + minutesToHHMM(settings.start_min) + "\"";
    j += ",\"end\":\"" + minutesToHHMM(settings.end_min) + "\"";
    j += ",\"months\":\"" + monthsToList(settings.month_mask) + "\"";
    j += ",\"smoke_active\":" + String(applied == STATE_SMOKE ? "true" : "false");
    j += ",\"smoke_until\":\"" + until + "\"";
    j += ",\"status\":\"" + statusText() + "\"";
    j += ",\"clock_valid\":" + String(valid ? "true" : "false");
    j += ",\"clock\":\"" + String(clock) + "\"";
    j += "}";
    return j;
}

// ---------------------------------------------------------------------------
// MQTT
// ---------------------------------------------------------------------------
void ScheduleManager::attachMQTT(MQTT* m) {
    mqtt = m;
    if (!mqtt) return;

    mqtt->subscribeTo(MQTT_PREFIX "/schedule/set/enabled", [this](char const*, uint8_t const* p, int) {
        ScheduleSettings s = settings;
        String v = String((const char*)p);
        v.toLowerCase();
        s.enabled = (v == "on" || v == "true" || v == "1");
        updateSettings(s);
    });
    mqtt->subscribeTo(MQTT_PREFIX "/schedule/set/start", [this](char const*, uint8_t const* p, int) {
        ScheduleSettings s = settings;
        if (parseHHMM((const char*)p, &s.start_min)) updateSettings(s);
    });
    mqtt->subscribeTo(MQTT_PREFIX "/schedule/set/end", [this](char const*, uint8_t const* p, int) {
        ScheduleSettings s = settings;
        if (parseHHMM((const char*)p, &s.end_min)) updateSettings(s);
    });
    mqtt->subscribeTo(MQTT_PREFIX "/schedule/set/normal_level", [this](char const*, uint8_t const* p, int) {
        ScheduleSettings s = settings;
        int v = atoi((const char*)p);
        if (v >= 0 && v <= 3) { s.normal_level = v; updateSettings(s); }
    });
    mqtt->subscribeTo(MQTT_PREFIX "/schedule/set/smoke_level", [this](char const*, uint8_t const* p, int) {
        ScheduleSettings s = settings;
        int v = atoi((const char*)p);
        if (v >= 0 && v <= 3) { s.smoke_level = v; updateSettings(s); }
    });
    mqtt->subscribeTo(MQTT_PREFIX "/schedule/set/months", [this](char const*, uint8_t const* p, int) {
        ScheduleSettings s = settings;
        s.month_mask = parseMonthList((const char*)p);
        updateSettings(s);
    });
    mqtt->subscribeTo(MQTT_PREFIX "/schedule/set/smoke_now", [this](char const*, uint8_t const* p, int) {
        int v = atoi((const char*)p);
        if (v >= 0) startSmokeNow((uint16_t)v);
    });
    Serial.println("Schedule: MQTT topics registered (" MQTT_PREFIX "/schedule/set/...)");
}

void ScheduleManager::publishState() {
    publish_pending = false;
    last_publish = millis();
    if (!mqtt) return;
    String j = toJson();
    mqtt->writeToTopic(MQTT_PREFIX "/schedule/state", j.c_str(), true);
}

// ---------------------------------------------------------------------------
// Parsing helpers
// ---------------------------------------------------------------------------
String ScheduleManager::minutesToHHMM(uint16_t m) {
    char b[6];
    snprintf(b, sizeof(b), "%02d:%02d", (m / 60) % 24, m % 60);
    return String(b);
}

bool ScheduleManager::parseHHMM(const char* s, uint16_t* out) {
    if (!s) return false;
    int h = -1, m = -1;
    if (sscanf(s, "%d:%d", &h, &m) != 2) return false;
    if (h < 0 || h > 23 || m < 0 || m > 59) return false;
    *out = h * 60 + m;
    return true;
}

String ScheduleManager::monthsToList(uint16_t mask) {
    String out = "";
    // Start the list at the first month of a run that wraps past December
    int first = 0;
    if ((mask & 0x0FFF) != 0x0FFF && (mask & 1) && (mask & (1 << 11))) {
        for (int i = 11; i >= 0; i--) {
            if (!(mask & (1 << i))) { first = (i + 1) % 12; break; }
        }
    }
    for (int k = 0; k < 12; k++) {
        int i = (first + k) % 12;
        if (mask & (1 << i)) {
            if (out.length()) out += ",";
            out += String(i + 1);
        }
    }
    return out;
}

uint16_t ScheduleManager::parseMonthList(const char* s) {
    uint16_t mask = 0;
    if (!s) return 0;
    const char* p = s;
    while (*p) {
        while (*p && (*p < '0' || *p > '9')) p++;
        if (!*p) break;
        int v = atoi(p);
        if (v >= 1 && v <= 12) mask |= (1 << (v - 1));
        while (*p >= '0' && *p <= '9') p++;
    }
    return mask;
}

} // namespace comfoair

// ---------------------------------------------------------------------------
// C interface for the LVGL UI
// ---------------------------------------------------------------------------
extern "C" {

bool schedule_ui_get(schedule_ui_settings_t* out) {
    if (!comfoair::g_schedule || !out) return false;
    comfoair::ScheduleSettings s = comfoair::g_schedule->getSettings();
    out->enabled = s.enabled;
    out->normal_level = s.normal_level;
    out->smoke_level = s.smoke_level;
    out->start_min = s.start_min;
    out->end_min = s.end_min;
    out->month_mask = s.month_mask;
    return true;
}

void schedule_ui_set(const schedule_ui_settings_t* in) {
    if (!comfoair::g_schedule || !in) return;
    comfoair::ScheduleSettings s;
    s.enabled = in->enabled;
    s.normal_level = in->normal_level;
    s.smoke_level = in->smoke_level;
    s.start_min = in->start_min;
    s.end_min = in->end_min;
    s.month_mask = in->month_mask;
    comfoair::g_schedule->updateSettings(s);
}

void schedule_ui_smoke_now(uint16_t minutes) {
    if (comfoair::g_schedule) comfoair::g_schedule->startSmokeNow(minutes);
}

bool schedule_ui_smoke_active(void) {
    return comfoair::g_schedule && comfoair::g_schedule->smokeActive();
}

void schedule_ui_status_text(char* buf, size_t len) {
    if (!buf || !len) return;
    if (!comfoair::g_schedule) { buf[0] = 0; return; }
    String s = comfoair::g_schedule->statusText();
    strncpy(buf, s.c_str(), len - 1);
    buf[len - 1] = 0;
}

void schedule_ui_ip_text(char* buf, size_t len) {
    if (!buf || !len) return;
    if (WiFi.status() == WL_CONNECTED) {
        snprintf(buf, len, "Web: http://%s", WiFi.localIP().toString().c_str());
    } else if (WiFi.getMode() & WIFI_AP) {
        snprintf(buf, len, "Web: WiFi ComfoSense-Setup, http://192.168.4.1");
    } else {
        snprintf(buf, len, "Web: no WiFi");
    }
}

void schedule_ui_log(const char* msg) {
    Serial.println(msg);
}

} // extern "C"
