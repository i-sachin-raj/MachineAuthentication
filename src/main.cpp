#include <Arduino.h>
#include <Wire.h>

// --- Import all your custom Manager Blueprints ---
#include "Config.h"
#include "DisplayManager.h"
#include "TimeManager.h"     
#include "StorageManager.h"  
#include "AuthManager.h"
#include "RelayManager.h"

// --- Instantiate the Objects ---
DisplayManager myDisplay;
RTCManager    myTime;
StorageManager myStorage;
AuthManager    myFinger(Serial2); 
RelayManager   myMachine;
// --- NEW: Track the current session ---
String activeUser = "";

void setup() {
    Serial.begin(115200);
    Wire.begin(); 
    delay(500);

    // 1. Boot Display (Using the init() function from our blueprint)
    if (!myDisplay.init()) {
        Serial.println("CRITICAL: Display Failed!");
        while(1) { delay(100); } 
    }
    
    // Using the showBootScreen() function from our blueprint
    myDisplay.showBootScreen();

    // 2. Boot all other hardware modules
    if (!myTime.init()) { 
        myDisplay.showMessage("ERROR:\nRTC Clock Fault"); 
        while(1) { delay(100); } 
    }
    
    if (!myStorage.init()) { 
        myDisplay.showMessage("ERROR:\nSD Card Fault"); 
        while(1) { delay(100); } 
    }
    
    // AuthManager uses begin() based on the exact snippet we extracted earlier
    if (!myFinger.init()) { 
        myDisplay.showMessage("ERROR:\nFingerprint Fault"); 
        while(1) { delay(100); } 
    }

    // 3. Boot Relay 
    myMachine.init();

    // Using the showMessage() function from our blueprint
    myDisplay.showMessage("System Ready.\nAwaiting Scan...");
    delay(1500);
}

// Pass in the alphanumeric ID (e.g., "202tt10993")
String verifySpecificUser(String targetID);

String verifyFromSDDatabase();


void loop() {
    String currentTime = myTime.getTimeString();       
    String fullTimestamp = myTime.getFullTimestamp();  
    
    // 1. Dynamic Display based on the machine's current state
    if (!myMachine.isOn()) {
        myDisplay.showMessage("IDLE\n" + currentTime + "\nScan to Start");
    } else {
        // Remind them who is logged in and how to turn it off
        myDisplay.showMessage("RUNNING\nUser: " + activeUser + "\nScan to Stop");
    }

    // 2. Scan for a fingerprint 
    // (Using verifyFromSDDatabase or verifySpecificUser depending on your setup)
    String matchResult = verifyFromSDDatabase(); 
    
    // 3. Process the Scan Result
    if (matchResult != "" && matchResult != "DENIED" && matchResult != "NO_FILE") {
        
        // SCENARIO A: Machine is OFF. Start a new session.
        if (!myMachine.isOn()) {
            activeUser = matchResult; // Remember who turned it on
            myMachine.turnMachineOn();
            
            myStorage.writeLog("[" + fullTimestamp + "] Session STARTED by: " + activeUser);
            myDisplay.showMessage("GRANTED\nWelcome\n" + activeUser);
            delay(2000); 
        }
        
        // SCENARIO B: Machine is ON, and the SAME user scanned. End the session.
        else if (myMachine.isOn() && activeUser == matchResult) {
            myMachine.turnMachineOff();
            
            myStorage.writeLog("[" + fullTimestamp + "] Session ENDED by: " + activeUser);
            myDisplay.showMessage("GOODBYE\nSession Ended\n" + activeUser);
            
            activeUser = ""; // Clear the memory so it's ready for the next person
            delay(2000);
        }
        
        // SCENARIO C: Machine is ON, but a DIFFERENT user scanned. Switch sessions!
        else if (myMachine.isOn() && activeUser != matchResult) {
            // Log the old user out
            myStorage.writeLog("[" + fullTimestamp + "] Session ENDED (Switch) by: " + activeUser);
            
            // Log the new user in
            activeUser = matchResult;
            myStorage.writeLog("[" + fullTimestamp + "] Session STARTED (Switch) by: " + activeUser);
            
            myDisplay.showMessage("SWITCHED\nNew User:\n" + activeUser);
            delay(2000);
            
            // Notice we do NOT call myMachine.turnMachineOff() here. It stays running!
        }
    } 
    else if (matchResult == "DENIED") {
        // --- ACCESS DENIED ---
        // Machine state doesn't change, we just log the failure
        myStorage.writeLog("[" + fullTimestamp + "] Access Denied Alert");
        myDisplay.showMessage("DENIED\nUnknown User");
        delay(2000); 
    }
    else if (matchResult == "NO_FILE") {
        myDisplay.showMessage("ERROR\nID Not Enrolled");
        delay(2000); 
    }
    
    delay(100); 
}


String verifySpecificUser(String targetID){
    // 1. Try to capture a live finger
    if (!myFinger.captureLiveImage()) {
        return ""; // No finger detected
    }

    myDisplay.showMessage("Checking...\nID: " + targetID);
    Serial.printf("Live image captured. Cross-referencing ID %s...\n", targetID.c_str());

    // 2. Fetch only the specific file for this text ID
    uint8_t templateData[512];
    if (!myStorage.getTemplateByID(targetID, templateData)) {
        Serial.println("Error: No fingerprint file exists for this ID.");
        return "NO_FILE"; // Unregistered ID
    }

    // 3. Test the specific template against the live finger
    if (myFinger.testTemplate(templateData)) {
        // MATCH FOUND! Return the file name we just tested
        return targetID + ".dat"; 
    }
    
    // The file exists, but the fingerprint didn't match
    return "DENIED"; 
}


String verifyFromSDDatabase() {
    // 1. Try to capture a live finger
    if (!myFinger.captureLiveImage()) {
        return ""; // No finger detected
    }

    myDisplay.showMessage("Live Image OK.\nChecking SD...");
    Serial.println("Live image captured. Cross-referencing with SD Card...");

    // 2. Prepare to search the SD card
    myStorage.beginTemplateSearch();
    uint8_t templateData[512];
    String filename;

    // 3. Loop through files and test them one by one
    while (myStorage.getNextTemplate(templateData, filename)) {
        Serial.printf("Testing against: %s\n", filename.c_str());
        
        if (myFinger.testTemplate(templateData)) {
            return filename; // MATCH FOUND!
        }
    }
    
    return "DENIED"; // No match found in the entire folder
}