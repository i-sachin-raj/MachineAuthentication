#include "RelayManager.h"
#include "Config.h"

bool RelayManager::init() {
    // Tell the ESP32 that this pin pushes voltage OUT
    pinMode(RELAY_PIN, OUTPUT);
    
    // Ensure the machine starts in the OFF position for safety
    turnMachineOff();
    
    return true; // Relays are simple wires, so they always "initialize" successfully
}

void RelayManager::turnMachineOn() {
    digitalWrite(RELAY_PIN, LOW);
    machineIsActive = true;
}

void RelayManager::turnMachineOff() {
    digitalWrite(RELAY_PIN, HIGH);
    machineIsActive = false;
}

bool RelayManager::isOn() {
    return machineIsActive;
}