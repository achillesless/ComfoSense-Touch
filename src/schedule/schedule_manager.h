#ifndef SCHEDULE_MANAGER_H
#define SCHEDULE_MANAGER_H

#include <Arduino.h>
#include <time.h>

// ============================================================================
// ScheduleManager - evening "smoke mode" schedule
// ============================================================================
// Runs the unit at a normal speed and drops to a lower "smoke" speed during a
// daily time window (only in selected months). Settings are stored in flash
// (NVS) and can be changed from the touchscreen, the web page and MQTT.
//
// Speed changes are only sent when smoke starts and ends (and on a settings
// change during smoke). The unit's speed when smoke starts is put back when it
// ends (normal_level if that speed was not known). A manual +/- during an
// active smoke window ends smoke mode for the rest of that window.
// ============================================================================

namespace comfoair {

class ControlManager;
class MQTT;

struct ScheduleSettings {
    bool enabled;          // evening window on/off
    uint8_t normal_level;  // 0..3 (0 = Away)
    uint8_t smoke_level;   // 0..3
    uint16_t start_min;    // minutes after midnight
    uint16_t end_min;      // minutes after midnight (may be < start: overnight)
    uint16_t month_mask;   // bit 0 = January ... bit 11 = December
};

class ScheduleManager {
public:
    ScheduleManager();

    void setup();                         // load settings from flash
    void loop();                          // call every main-loop iteration
    void setControlManager(ControlManager* cm) { control = cm; }
    void attachMQTT(MQTT* m);             // register MQTT topics (call before MQTT connects)

    ScheduleSettings getSettings() const { return settings; }
    bool updateSettings(const ScheduleSettings& s);   // validate + save + apply

    void startSmokeNow(uint16_t minutes); // 0 = cancel
    void onManualSpeedChange();           // called by ControlManager on +/-

    bool clockValid() const;
    bool smokeActive() const { return applied == STATE_SMOKE; }
    time_t smokeUntil() const;            // end of current smoke period (0 if none)
    String statusText() const;            // short human-readable status
    String toJson() const;                // settings + status for web/MQTT

    // Helpers shared with the web page / UI
    static String minutesToHHMM(uint16_t m);
    static bool parseHHMM(const char* s, uint16_t* out);
    static String monthsToList(uint16_t mask);
    static uint16_t parseMonthList(const char* s);

    // Test hook: shift the schedule clock (seconds added to the real clock)
    void setTestOffset(long seconds) { test_offset = seconds; }

private:
    enum State : uint8_t { STATE_UNKNOWN = 0, STATE_NORMAL, STATE_SMOKE, STATE_IDLE };

    ScheduleSettings settings;
    ControlManager* control;
    MQTT* mqtt;

    State applied;
    time_t smoke_now_until;     // manual "smoke now" end (0 = none)
    time_t skip_until;          // window skipped (manual override) until this time
    unsigned long last_eval;
    unsigned long last_publish;
    unsigned long defer_since;  // physical boost in progress -> defer
    uint8_t restore_level;      // unit's speed when smoke started, put back after
    bool publish_pending;
    long test_offset;

    time_t now() const;
    bool inWindow(const struct tm& t) const;
    time_t windowEnd(time_t t) const;
    State desiredState(time_t t) const;
    void evaluate(bool force);
    void apply(State s);
    void save();
    void publishState();
};

} // namespace comfoair

// C interface for the LVGL UI
#include "schedule_ui.h"

#endif
