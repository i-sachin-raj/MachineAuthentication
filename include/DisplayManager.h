#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h> 

class DisplayManager {
private:
    Adafruit_SH1106G display; 

public:
    DisplayManager();
    bool init();
    bool healthCheck();
    
    // custom screens
    void showBootScreen();
    void showError(String err);
    void showMessage(String msg);
};