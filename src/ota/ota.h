#ifndef OTA_H
#define OTA_H

#include <Arduino.h>

namespace comfoair {
  class ScheduleManager;
  class TimeManager;
  class WiFi;

  class OTA {
    public:
      void setup();
      void loop();
      bool isStarted() const { return started; }

      // Objects the web page reads and changes
      static void setContext(ScheduleManager* sched, TimeManager* time, WiFi* wifi);

      // Serial logging buffer
      static void addLog(const char* message);

    private:
      bool started = false;
      static const int LOG_BUFFER_SIZE = 300;  // Keep last 300 messages
      static const int LOG_MESSAGE_MAX_LEN = 256;  // Max length per message
      static char logBuffer[LOG_BUFFER_SIZE][LOG_MESSAGE_MAX_LEN];  // Fixed-size buffer
      static int logIndex;
      static int logCount;
  };
}

#endif
