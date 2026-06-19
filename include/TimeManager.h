#pragma once
#include <Arduino.h>
#include <RTClib.h>
#include "Config.h"
class RTCManager {
private:
    RTC_DS3231 rtc; 

public:
    // Core system functions
    bool init();
    bool healthCheck();
    
    // Time retrieval functions
    String getTimeString();      // Returns "14:30" (Perfect for OLED)
    String getFullTimestamp();   // Returns "2024-10-24 14:30:00" (Perfect for SD Card Logs)
};