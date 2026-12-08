#ifndef TIME_MANAGER_H
#define TIME_MANAGER_H

#include <Arduino.h>
#include "time.h"

namespace comfoair {

// Forward declaration
class ComfoAir;

class TimeManager {
public:
    TimeManager();
    void setup();
    void loop();
    void updateDisplay();
    void setComfoAir(ComfoAir* comfo_ptr);
    
    // Callback for when device time is received from CAN bus
    void onDeviceTimeReceived(uint32_t device_seconds);

    // No WiFi/NTP: take the clock from the MVHR over CAN instead
    void setupOffline();
    // Set the clock from an outside source (e.g. phone browser) and push it to the MVHR
    void setClock(time_t utc);
    bool isSynced() const { return time_synced; }

private:
    bool time_synced;
    bool offline_mode = false;
    unsigned long next_device_time_request = 0;
    void applyTimezone();
    unsigned long last_update;
    unsigned long last_sync_check;
    
    // OPTIMIZED: Display updates every 1 second (fast, no NTP calls)
    static const unsigned long UPDATE_INTERVAL = 10000; // 10 second
    
    // OPTIMIZED: NTP sync every 8 hours instead of every hour
    static const unsigned long SYNC_CHECK_INTERVAL = 28800000; // 8 hours (8 * 60 * 60 * 1000)
    
    static const int TIME_DIFFERENCE_THRESHOLD = 10; // 60 seconds = 1 minute
    
    ComfoAir* comfoair;
    bool waiting_for_device_time;
    unsigned long device_time_request_timestamp;
    
    void syncTime();
    void checkAndSyncDeviceTime();
    void setDeviceTime(time_t ntp_time);
    String getTimeString();
    String getDateString();
    
    // Helper to convert time_t to seconds since 2000-01-01
    uint32_t timeToDeviceSeconds(time_t unix_time);
    // Helper to convert device seconds to time_t
    time_t deviceSecondsToTime(uint32_t device_seconds);
};

} // namespace comfoair

#endif