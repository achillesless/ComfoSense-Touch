#ifndef COMFOWIFI_H
#define COMFOWIFI_H

#include <WiFi.h>

namespace comfoair {
  class WiFi {
    public:
      WiFi();
      void setup();
      void loop();
      bool isConnected();
      void updateWiFiIcon();
      int8_t getSignalStrength();  // Returns RSSI in dBm

      // Setup access point: started when the WiFi network can't be reached,
      // so the web page (settings, WiFi setup) is still available at 192.168.4.1
      bool isAPActive() const { return ap_active; }
      String getSSID() const { return use_alt ? alt_ssid : sta_ssid; }
      // Save new WiFi credentials (used instead of secrets.h after a restart)
      static void saveCredentials(const String& ssid, const String& pass);
      static void clearCredentials();

      // On-screen WiFi picker: scan, then connect without a restart.
      // The new network is saved only once it has connected.
      void startScan();
      int pollScan();                         // -1 running, -2 failed, else count (results stay until next scan)
      void connectTo(const String& ssid, const String& pass);
      bool isConnecting() const { return pending; }
      int lastResult() const { return ui_result; }   // 0 none, 1 connecting, 2 connected, 3 wrong password?, 4 not found, 5 failed
      String pendingSSID() const { return pending_ssid; }
      
    private:
      bool connected;
      unsigned long last_status_check;
      unsigned long last_reconnect_attempt;
      unsigned long connection_lost_time;
      int reconnect_attempts;
      bool wifi_event_registered;
      bool ap_active = false;
      unsigned long connected_since = 0;
      String sta_ssid;
      String sta_pass;
      String alt_ssid;          // second network (WIFI_SSID2), may be empty
      String alt_pass;
      bool use_alt = false;     // currently trying the second network
      // on-screen picker state
      bool pending = false;
      String pending_ssid, pending_pass, prev_ssid, prev_pass;
      unsigned long pending_start = 0;
      int ui_result = 0;
      int last_reason = 0;
      unsigned long hold_until = 0;           // no reconnect attempts while scanning
      bool scanning = false;
      bool waitForConnection(unsigned long timeout_ms);
      void startAP();
      void stopAP();
      void beginStation();
      
      // Timing constants
      static const unsigned long STATUS_CHECK_INTERVAL = 10000;      // Check status every 10 seconds (less frequent now that we have events)
      static const unsigned long RECONNECT_INTERVAL = 30000;         // Manual reconnect interval (30 seconds)
      static const unsigned long CONNECTION_TIMEOUT = 20000;         // Max time to wait for initial connection
      static const unsigned long MANUAL_RECONNECT_THRESHOLD = 120000; // Try manual reconnect after 2 minutes of auto-reconnect failure
      
      void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info);
      void logConnectionStats();
  };
}
#endif