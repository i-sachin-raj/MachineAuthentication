#include "TimeManager.h"
#include <Wire.h>

bool RTCManager::init() {
    // Attempt to connect to the RTC chip
    if (!rtc.begin()) {
        return false;
    }

    // The DS3231 has a brilliant feature: it knows if its coin cell battery died.
    // If it lost power, we automatically set it to the exact time you compiled this code!
    if (rtc.lostPower()) {
        Serial.println("RTC lost power, setting time to compile time!");
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    return true;
}

bool RTCManager::healthCheck() {
    // Ping the I2C address 0x68 to ensure it is still connected
    Wire.beginTransmission(0x68);
    return (Wire.endTransmission() == 0);
}

String RTCManager::getTimeString() {
    DateTime now = rtc.now();
    char buffer[12];
    
    // %02d means "print a 2 digit number, and add a leading zero if needed" (e.g., 9 becomes 09)
    snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", now.hour()%12, now.minute(),now.second());
    
    return String(buffer);
}

String RTCManager::getFullTimestamp() {
    DateTime now = rtc.now();
    char buffer[25];
    
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d", 
             now.year(), now.month(), now.day(), 
             now.hour(), now.minute(), now.second());
             
    return String(buffer);
}