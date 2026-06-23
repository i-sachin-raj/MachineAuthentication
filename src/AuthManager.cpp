#include "AuthManager.h"
#include "Config.h"

// The constructor links the serial port and hands it to the Adafruit library
AuthManager::AuthManager(HardwareSerial& hs) : _serial(hs), _finger(&hs) {}

bool AuthManager::init() {
    // Start the physical serial pins using your Config file definitions
    _serial.begin(57600, SERIAL_8N1, FINGERPRINT_RX_PIN, FINGERPRINT_TX_PIN);
    _finger.begin(57600);
    
    // Ping the sensor to see if the wires are connected correctly
    return _finger.verifyPassword();
}

int AuthManager::checkFinger() {
    uint8_t p = _finger.getImage();
    
    if (p == FINGERPRINT_NOFINGER) return 0;
    if (p != FINGERPRINT_OK) return -1;

    p = _finger.image2Tz();
    if (p != FINGERPRINT_OK) return -1;

    p = _finger.fingerSearch();
    if (p == FINGERPRINT_OK) return _finger.fingerID;
    
    return -1; // Access Denied or unrecognized fingerprint
}

// Captures a live finger and converts it into a characteristic buffer (Buffer 1)
bool AuthManager::captureLiveImage() {
    if (_finger.getImage() != FINGERPRINT_OK) return false;
    if (_finger.image2Tz(1) != FINGERPRINT_OK) return false;
    return true;
}

// Re-packages the raw 512 bytes back into standard UART envelopes for the sensor
bool AuthManager::uploadTemplateToSensor(uint8_t* templateData) {
    uint8_t cmdPacket[] = {
        0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x04, 0x09, 0x02, 0x00, 0x10
    };
    _serial.write(cmdPacket, sizeof(cmdPacket));

    delay(20); 
    while (_serial.available()) _serial.read(); 

    for (int i = 0; i < 4; i++) {
        uint8_t pid = (i == 3) ? 0x08 : 0x02; 
        uint16_t len = 128 + 2;               
        uint16_t sum = pid + (len >> 8) + (len & 0xFF);

        uint8_t header[] = {
            0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, pid, (uint8_t)(len >> 8), (uint8_t)(len & 0xFF)
        };
        _serial.write(header, sizeof(header));

        for (int j = 0; j < 128; j++) {
            uint8_t b = templateData[(i * 128) + j];
            _serial.write(b);
            sum += b;
        }

        uint8_t checksum[] = {(uint8_t)(sum >> 8), (uint8_t)(sum & 0xFF)};
        _serial.write(checksum, sizeof(checksum));
        delay(10); 
    }
  
    delay(50); 
    while (_serial.available()) _serial.read(); 
    return true;
}

// Uploads a template to Buffer 2 and compares it with the live image in Buffer 1
bool AuthManager::testTemplate(uint8_t* templateData) {
    if (!uploadTemplateToSensor(templateData)) {
        return false; 
    }
    // createModel combines Buffer 1 and Buffer 2. If OK, they match!
    return (_finger.createModel() == FINGERPRINT_OK);
}

// Captures an image and places it in either Slot 1 or Slot 2
bool AuthManager::captureEnrollImage(int imageSlot) {
    if (_finger.getImage() != FINGERPRINT_OK) return false;
    if (_finger.image2Tz(imageSlot) != FINGERPRINT_OK) return false;
    return true;
}

// Combines Slot 1 and Slot 2 into a single verified template
bool AuthManager::createEnrollModel() {
    return (_finger.createModel() == FINGERPRINT_OK);
}

// Pulls the verified template from the sensor into an array
bool AuthManager::downloadTemplateToBuffer(uint8_t* buffer) {
    if (_finger.getModel() != FINGERPRINT_OK) return false;

    int packetsReceived = 0;
    unsigned long start = millis();
    int bufferIndex = 0;
    
    while (packetsReceived < 4 && (millis() - start < 5000)) {
        if (_serial.available()) {
            if (_serial.read() == 0xEF) { 
                unsigned long t = millis();
                while(!_serial.available() && (millis() - t < 100));
                
                if (_serial.read() == 0x01) {
                    // Skip 7 routing bytes
                    for (int i = 0; i < 7; i++) {
                        t = millis(); while(!_serial.available() && (millis() - t < 100));
                        _serial.read();
                    }
                    // Read exactly 128 bytes into our array
                    for (int i = 0; i < 128; i++) {
                        t = millis(); while(!_serial.available() && (millis() - t < 100));
                        buffer[bufferIndex++] = _serial.read();
                    }
                    // Skip 2 checksum bytes
                    for (int i = 0; i < 2; i++) {
                        t = millis(); while(!_serial.available() && (millis() - t < 100));
                        _serial.read();
                    }
                    packetsReceived++;
                }
            }
        }
    }
    return (packetsReceived == 4);
}