#include "DisplayManager.h"
#include <Wire.h>
#include "Config.h" 

// The constructor still pulls the width/height from Config.h
DisplayManager::DisplayManager() : display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1) {}

bool DisplayManager::init() {
    // 1. Force the physical I2C wires to wake up
    // 2. Start the display. 
    // IMPORTANT: If 0x3C doesn't work on your physical screen, change it to 0x3D!
    if (!display.begin(0x3C, true)) {
        return false; // Hardware failed, tell the main program!
    }    // 3. Clear any static and set the default text color
    display.clearDisplay();
    display.setTextColor(SH110X_WHITE); // <-- NEW COLOR VARIABLE
    return true; 
}

bool DisplayManager::healthCheck() {
    // Ping the screen to see if it is still plugged in
    Wire.beginTransmission(0x3C); // Remember to change to 0x3D here too if needed!
    if (Wire.endTransmission() == 0) {
        return true; 
    }
    return false;
}

void DisplayManager::showBootScreen() {
    display.clearDisplay();
    
    display.setTextSize(2);
    display.setCursor(5, 20);
    display.println("Makerspace");
    
    // display.setCursor(10, 40);
    // display.println("System Booting...");
    
    display.display(); // Push to physical screen
}

void DisplayManager::showMessage(String msg) {
    display.clearDisplay();
    
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(msg);
    
    display.display(); // Push to physical screen
}
void DisplayManager::showError(String err){
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("ERROR!!");

    display.setTextSize(1);
    display.setCursor(10, 20);
    display.println(err);
    
    display.display(); // Push to physical screen
}