#pragma once
#include <Arduino.h>

class RelayManager {
private:
    bool machineIsActive;

public:
    // Core system functions
    bool init();
    
    // Power controls
    void turnMachineOn();
    void turnMachineOff();
    
    // Status check
    bool isOn(); 
};