#include "../secrets.h"
#include <WiFi.h>
#include "wifi.h"
#include "../ui/GUI.h"
#include "../board_config.h"  // For hasDisplay()
#include <Preferences.h>

#ifndef AP_SSID
#define AP_SSID "ComfoSense-Setup"
#endif
#ifndef AP_PASS
#define AP_PASS WEB_PASS
#endif

#include "../serial_logger.h"
#define Serial LogSerial

namespace comfoair {
  static WiFi* s_inst = nullptr;
  
  WiFi::WiFi() : connected(false), 
                 last_status_check(0), 
                 last_reconnect_attempt(0),
                 connection_lost_time(0),
                 reconnect_attempts(0),
                 wifi_event_registered(false) {
  }
  
  void WiFi::saveCredentials(const String& ssid, const String& pass) {
    Preferences p;
    if (p.begin("wifi", false)) {
      p.putString("ssid", ssid);
      p.putString("pass", pass);
      p.end();
    }
  }

  void WiFi::clearCredentials() {
    Preferences p;
    if (p.begin("wifi", false)) {
      p.clear();
      p.end();
    }
  }

  void WiFi::beginStation() {
    if (use_alt && alt_ssid.length()) {
      Serial.printf("WiFi: Trying second network %s\n", alt_ssid.c_str());
      ::WiFi.begin(alt_ssid.c_str(), alt_pass.c_str());
    } else {
      ::WiFi.begin(sta_ssid.c_str(), sta_pass.c_str());
    }
  }

  bool WiFi::waitForConnection(unsigned long timeout_ms) {
    unsigned long start_time = millis();
    int dots = 0;
    while (::WiFi.status() != WL_CONNECTED && (millis() - start_time) < timeout_ms) {
      delay(500);
      Serial.print(".");
      if (++dots % 10 == 0) Serial.printf(" %lus", (millis() - start_time) / 1000);
    }
    Serial.println();
    return ::WiFi.status() == WL_CONNECTED;
  }

  void WiFi::startAP() {
    if (ap_active) return;
    ::WiFi.mode(WIFI_AP_STA);
    ::WiFi.softAP(AP_SSID, AP_PASS);
    // Scanning for the home network disturbs the access point, so retry less often
    ::WiFi.setAutoReconnect(false);
    ap_active = true;
    Serial.printf("WiFi: Setup access point '%s' started - open http://%s\n",
                  AP_SSID, ::WiFi.softAPIP().toString().c_str());
  }

  void WiFi::stopAP() {
    if (!ap_active) return;
    ::WiFi.softAPdisconnect(true);
    ::WiFi.mode(WIFI_STA);
    ::WiFi.setAutoReconnect(true);
    ap_active = false;
    Serial.println("WiFi: Setup access point stopped");
  }

  void WiFi::setup() {
    s_inst = this;
    // Saved credentials (from the web page) override secrets.h
    sta_ssid = WIFI_SSID;
    sta_pass = WIFI_PASS;
    {
      Preferences p;
      if (p.begin("wifi", true)) {
        if (p.isKey("ssid")) {
          String s = p.getString("ssid", "");
          if (s.length()) {
            sta_ssid = s;
            sta_pass = p.getString("pass", "");
            Serial.println("WiFi: Using WiFi settings saved from the web page");
          }
        }
        p.end();
      }
    }

    #ifdef WIFI_SSID2
      alt_ssid = WIFI_SSID2;
      alt_pass = WIFI_PASS2;
    #endif

    Serial.println();
    Serial.print("WiFi: Connecting to ");
    Serial.println(sta_ssid);
    
    // Register WiFi event handlers BEFORE connecting
    if (!wifi_event_registered) {
      ::WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t info) {
        this->onWiFiEvent(event, info);
      });
      wifi_event_registered = true;
    }
    
    // Configure WiFi before connecting
    ::WiFi.mode(WIFI_STA);
    ::WiFi.persistent(false);           // Don't save WiFi config to flash (reduces wear)
    ::WiFi.setAutoReconnect(true);      // Enable ESP32's built-in reconnection
    ::WiFi.setSleep(false);             // Disable WiFi sleep for better reliability
    ::WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);   // look at every channel, not just the first AP found
    ::WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL); // with mesh pods or a dual-band gateway, join the strongest
    ::WiFi.setTxPower(WIFI_POWER_19_5dBm);  // Maximum power for better range
    ::WiFi.setHostname("comfoair-bridge");
    
    // Start connection
    beginStation();
    
    // Start as disconnected
    connected = false;
    
    // Try the first network, then the second one (if set)
    Serial.print("WiFi: Waiting for connection");
    bool ok = waitForConnection(alt_ssid.length() ? 8000 : 12000);
    if (!ok && alt_ssid.length()) {
      ::WiFi.disconnect(false, false);
      delay(100);
      use_alt = true;
      beginStation();
      Serial.print("WiFi: Waiting for connection");
      ok = waitForConnection(10000);
    }

    if (!ok) {
      // Help with "AP not found": list what the board can actually see (2.4 GHz only)
      ::WiFi.disconnect(false, false);
      int n = ::WiFi.scanNetworks();
      Serial.printf("WiFi: %d networks visible (names are case-sensitive):\n", n);
      for (int i = 0; i < n && i < 15; i++) {
        Serial.printf("WiFi:   '%s'  ch %d  %d dBm\n", ::WiFi.SSID(i).c_str(),
                      ::WiFi.channel(i), ::WiFi.RSSI(i));
      }
      ::WiFi.scanDelete();
      beginStation();
    }

    if (::WiFi.status() == WL_CONNECTED) {
        connected = true;
        reconnect_attempts = 0;
        logConnectionStats();
        updateWiFiIcon();
    } else {
        Serial.println("WiFi: Initial connection failed - will retry in background");
        Serial.println("WiFi: System will continue without WiFi for now");
        connected = false;
        connection_lost_time = millis();
    }
  }

  void WiFi::onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
    switch(event) {
      case ARDUINO_EVENT_WIFI_STA_CONNECTED:
        Serial.println("WiFi: Event - Connected to AP");
        break;
        
      case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        Serial.println("WiFi: Event - Got IP address");
        connected = true;
        connected_since = millis();
        reconnect_attempts = 0;
        if (pending && ::WiFi.SSID() == pending_ssid) {
          saveCredentials(pending_ssid, pending_pass);
          Serial.printf("WiFi: Connected to %s - saved\n", pending_ssid.c_str());
          pending = false;
          ui_result = 2;
        }
        logConnectionStats();
        updateWiFiIcon();
        break;
        
      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        {
          wifi_err_reason_t reason = (wifi_err_reason_t)info.wifi_sta_disconnected.reason;
          last_reason = reason;
          Serial.printf("WiFi: Event - Disconnected (reason: %d - ", reason);
          
          switch(reason) {
            case WIFI_REASON_AUTH_EXPIRE:
            case WIFI_REASON_AUTH_LEAVE:
              Serial.print("Authentication expired/left");
              break;
            case WIFI_REASON_ASSOC_EXPIRE:
            case WIFI_REASON_ASSOC_LEAVE:
              Serial.print("Association expired/left");
              break;
            case WIFI_REASON_BEACON_TIMEOUT:
              Serial.print("Beacon timeout");
              break;
            case WIFI_REASON_NO_AP_FOUND:
              Serial.print("AP not found");
              break;
            case WIFI_REASON_HANDSHAKE_TIMEOUT:
              Serial.print("Handshake timeout");
              break;
            case WIFI_REASON_CONNECTION_FAIL:
              Serial.print("Connection failed");
              break;
            default:
              Serial.printf("Other - %d", reason);
              break;
          }
          Serial.println(")");
          
          if (connected) {
            connected = false;
            connection_lost_time = millis();
            reconnect_attempts = 0;
            updateWiFiIcon();
            
            // ESP32's setAutoReconnect(true) will handle reconnection automatically
            Serial.println("WiFi: Auto-reconnect will attempt to restore connection...");
          }
        }
        break;
        
      case ARDUINO_EVENT_WIFI_STA_LOST_IP:
        Serial.println("WiFi: Event - Lost IP address");
        break;
        
      default:
        break;
    }
  }

  void WiFi::loop() {
    unsigned long now = millis();

    // On-screen connect: give it 20 s, then go back to the previous network
    if (pending && now - pending_start > 20000) {
      int r = last_reason;
      ui_result = (r == WIFI_REASON_NO_AP_FOUND) ? 4 :
                  (r == WIFI_REASON_AUTH_FAIL || r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT ||
                   r == WIFI_REASON_HANDSHAKE_TIMEOUT || r == 15) ? 3 : 5;
      Serial.printf("WiFi: Could not connect to %s (reason %d) - back to %s\n",
                    pending_ssid.c_str(), r, prev_ssid.c_str());
      pending = false;
      sta_ssid = prev_ssid;
      sta_pass = prev_pass;
      ::WiFi.disconnect(false, false);
      delay(100);
      beginStation();
      connection_lost_time = now;
    }
    
    // Periodically check WiFi status (less frequently now, as events handle most state changes)
    if (now - last_status_check >= STATUS_CHECK_INTERVAL) {
      wl_status_t status = ::WiFi.status();
      bool current_status = (status == WL_CONNECTED);
      
      // Only handle state changes not caught by events (redundant safety check)
      if (current_status != connected) {
        if (current_status) {
          Serial.println("WiFi: Status check detected connection (missed event?)");
          connected = true;
          reconnect_attempts = 0;
          logConnectionStats();
          updateWiFiIcon();
        } else if (connected) {
          Serial.println("WiFi: Status check detected disconnection (missed event?)");
          connected = false;
          connection_lost_time = now;
          reconnect_attempts = 0;
          updateWiFiIcon();
        }
      }
      
      // Setup access point: on after 60 s without WiFi, off 5 min after WiFi works
      if (!connected && !ap_active && now > 60000) {
        startAP();
      } else if (connected && ap_active && now - connected_since > 300000) {
        stopAP();
      }

      // If disconnected for extended period, force a manual reconnection attempt
      // This is a fallback in case auto-reconnect gets stuck
      if (!connected && !pending && !scanning && now > hold_until) {
        unsigned long disconnected_duration = now - connection_lost_time;
        
        // After 2 minutes of failed auto-reconnect, try manual intervention
        if (disconnected_duration >= MANUAL_RECONNECT_THRESHOLD) {
          if (now - last_reconnect_attempt >= (ap_active ? 180000UL : RECONNECT_INTERVAL)) {
            reconnect_attempts++;
            Serial.printf("WiFi: Manual reconnection attempt #%d (auto-reconnect may be stuck)\n", 
                         reconnect_attempts);
            
            // Alternate between the two networks on each attempt
            if (alt_ssid.length()) use_alt = !use_alt;
            if (ap_active) {
              // Keep the setup access point up: soft retry only
              ::WiFi.disconnect(false, false);
              delay(100);
              beginStation();
            } else {
              // Full reset and reconnect
              ::WiFi.disconnect(true, true);  // Erase config and turn off WiFi
              delay(1000);  // Allow proper shutdown

              // Reconfigure and reconnect
              ::WiFi.mode(WIFI_STA);
              ::WiFi.setAutoReconnect(true);
              ::WiFi.setSleep(false);
              ::WiFi.setTxPower(WIFI_POWER_19_5dBm);
              beginStation();
            }
            
            last_reconnect_attempt = now;
            connection_lost_time = now;  // Reset disconnection timer
            
            Serial.printf("WiFi: Total downtime: %lu seconds\n", disconnected_duration / 1000);
          }
        }
      } else if (connected) {
        // Connected - log signal strength periodically (every 30 seconds)
        static unsigned long last_rssi_log = 0;
        if (now - last_rssi_log >= 30000) {
          int8_t rssi = getSignalStrength();
          if (rssi < -80) {
            Serial.printf("WiFi: Warning - weak signal: %d dBm\n", rssi);
          }
          last_rssi_log = now;
        }
      }
      
      last_status_check = now;
    }
  }
  
  void WiFi::startScan() {
    if (pending || scanning) return;
    if (!connected) ::WiFi.disconnect(false, false);   // a connect attempt in progress blocks scanning
    ::WiFi.scanDelete();
    int r = ::WiFi.scanNetworks(true, false);
    scanning = (r == WIFI_SCAN_RUNNING || r >= 0);
    hold_until = millis() + 15000;
    Serial.printf("WiFi: Scan started (%d)\n", r);
  }

  int WiFi::pollScan() {
    int n = ::WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) return -1;
    if (scanning) {
      scanning = false;
      if (!connected && !pending) beginStation();       // resume trying the saved network
    }
    if (n == WIFI_SCAN_FAILED) return -2;
    return n;
  }

  void WiFi::connectTo(const String& ssid, const String& pass) {
    if (scanning) { ::WiFi.scanDelete(); scanning = false; }
    if (!pending) { prev_ssid = sta_ssid; prev_pass = sta_pass; }
    pending = true;
    pending_ssid = ssid;
    pending_pass = pass;
    pending_start = millis();
    ui_result = 1;
    last_reason = 0;
    sta_ssid = ssid;
    sta_pass = pass;
    use_alt = false;
    Serial.printf("WiFi: Connecting to %s (chosen on screen)\n", ssid.c_str());
    ::WiFi.disconnect(false, false);
    delay(100);
    ::WiFi.begin(sta_ssid.c_str(), sta_pass.c_str());
    connection_lost_time = millis();
  }

  bool WiFi::isConnected() {
    return connected;
  }
  
  int8_t WiFi::getSignalStrength() {
    if (!connected) {
      return -100;  // Return very weak signal if not connected
    }
    return ::WiFi.RSSI();  // Returns signal strength in dBm
  }
  
  void WiFi::logConnectionStats() {
    Serial.println("================================================");
    Serial.println("WiFi: CONNECTION ESTABLISHED");
    Serial.println("================================================");
    Serial.print("  IP Address:    ");
    Serial.println(::WiFi.localIP());
    Serial.print("  Gateway:       ");
    Serial.println(::WiFi.gatewayIP());
    Serial.print("  Subnet Mask:   ");
    Serial.println(::WiFi.subnetMask());
    Serial.print("  MAC Address:   ");
    Serial.println(::WiFi.macAddress());
    
    int8_t rssi = getSignalStrength();
    Serial.print("  Signal (RSSI): ");
    Serial.print(rssi);
    Serial.print(" dBm");
    
    // Signal quality interpretation
    if (rssi >= -50) {
      Serial.println(" (Excellent)");
    } else if (rssi >= -60) {
      Serial.println(" (Good)");
    } else if (rssi >= -70) {
      Serial.println(" (Fair)");
    } else if (rssi >= -80) {
      Serial.println(" (Weak)");
    } else {
      Serial.println(" (Very Weak - expect issues)");
    }
    
    Serial.print("  Channel:       ");
    Serial.println(::WiFi.channel());
    
    if (reconnect_attempts > 0) {
      unsigned long downtime = (millis() - connection_lost_time) / 1000;
      Serial.printf("  Reconnected after %d attempts (%lu seconds)\n", 
                    reconnect_attempts, downtime);
    }
    
    Serial.println("================================================");
  }
  
  void WiFi::updateWiFiIcon() {
    // CRITICAL: Only update display if it exists (prevents crash on headless boards)
    if (!hasDisplay()) {
      return;
    }
    
    // Set opacity based on connection status
    lv_opa_t opacity = connected ? LV_OPA_COVER : LV_OPA_50;
    
    // Strategy 5 pattern (from PROJECT_MEMORY_UPDATED.md):
    // 1. Set the style property
    lv_obj_set_style_opa(GUI_Image__screen__wifi, opacity, 0);
    
    // 2. Request display refresh BEFORE invalidate (CRITICAL ORDER)
    GUI_request_display_refresh();
    
    // 3. Invalidate the object
    lv_obj_invalidate(GUI_Image__screen__wifi);
  }
  
}

// ---------------------------------------------------------------------------
// C interface for the LVGL WiFi screens (wifi_ui.h)
// ---------------------------------------------------------------------------
#undef Serial
#include "wifi_ui.h"
#include <string.h>

extern "C" {

void wifi_ui_scan_start(void) {
    if (comfoair::s_inst) comfoair::s_inst->startScan();
}

int wifi_ui_scan_poll(wifi_ui_net_t* out, int max) {
    if (!comfoair::s_inst) return -2;
    int n = comfoair::s_inst->pollScan();
    if (n < 0) return n;
    int count = 0;
    for (int i = 0; i < n; i++) {
        String s = ::WiFi.SSID(i);
        if (!s.length() || s.length() > 32) continue;            // hidden network
        int8_t rssi = ::WiFi.RSSI(i);
        bool secure = ::WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
        int j;
        for (j = 0; j < count; j++) if (strcmp(out[j].ssid, s.c_str()) == 0) break;
        if (j < count) { if (rssi > out[j].rssi) out[j].rssi = rssi; continue; }   // same name, keep the strongest
        if (count >= max) continue;
        strncpy(out[count].ssid, s.c_str(), sizeof(out[count].ssid) - 1);
        out[count].ssid[sizeof(out[count].ssid) - 1] = 0;
        out[count].rssi = rssi;
        out[count].secure = secure;
        count++;
    }
    for (int a = 1; a < count; a++)                              // strongest first
        for (int b = a; b > 0 && out[b].rssi > out[b - 1].rssi; b--) {
            wifi_ui_net_t t = out[b]; out[b] = out[b - 1]; out[b - 1] = t;
        }
    ::WiFi.scanDelete();
    return count;
}

void wifi_ui_connect(const char* ssid, const char* pass) {
    if (comfoair::s_inst && ssid && ssid[0]) comfoair::s_inst->connectTo(String(ssid), String(pass ? pass : ""));
}

int wifi_ui_state(char* buf, size_t len) {
    comfoair::WiFi* w = comfoair::s_inst;
    if (!buf || !len) return 0;
    if (!w) { snprintf(buf, len, "WiFi not started"); return 0; }
    if (w->isConnecting()) {
        snprintf(buf, len, "Connecting to %s ...", w->pendingSSID().c_str());
        return 1;
    }
    int r = w->lastResult();
    if (w->isConnected()) {
        snprintf(buf, len, "Connected to %s\nhttp://%s", ::WiFi.SSID().c_str(), ::WiFi.localIP().toString().c_str());
        return 2;
    }
    const char* tail = w->isAPActive() ? "\nSetup WiFi: ComfoSense-Setup, http://192.168.4.1" : "";
    if (r == 3) snprintf(buf, len, "Couldn't join %s - wrong password?%s", w->pendingSSID().c_str(), tail);
    else if (r == 4) snprintf(buf, len, "%s not found (2.4 GHz only)%s", w->pendingSSID().c_str(), tail);
    else if (r == 5) snprintf(buf, len, "Couldn't join %s%s", w->pendingSSID().c_str(), tail);
    else snprintf(buf, len, "Not connected (trying %s)%s", w->getSSID().c_str(), tail);
    return r >= 3 ? 3 : 0;
}

} // extern "C"

