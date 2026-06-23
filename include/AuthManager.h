#pragma once
#include <Arduino.h>
#include <Adafruit_Fingerprint.h>

class AuthManager {
private:
    HardwareSerial& _serial;
    Adafruit_Fingerprint _finger;
    // Private helper to push raw bytes to the sensor
    bool uploadTemplateToSensor(uint8_t* templateData);

public:
    // Constructor requires you to hand it a serial port (like Serial2)
    AuthManager(HardwareSerial& hs);

    bool init();
    
    // Returns Finger ID if match found, 0 if no finger, -1 if error/denied
    int checkFinger(); 

    // New SD-Verification methods
    bool captureLiveImage(); 
    bool testTemplate(uint8_t* templateData);
    // New Enrollment Functions
    bool captureEnrollImage(int imageSlot); 
    bool createEnrollModel();
    bool downloadTemplateToBuffer(uint8_t* buffer);
};

