#include "StorageManager.h"
#include "Config.h"
#include <SPI.h>
#include <SD.h>

bool StorageManager::init() {
    // Attempt to mount the SD card
    if (!SD.begin(SD_CS_PIN)) {
        return false; // Card missing, corrupted, or wired wrong
    }
    return true; 
}

void StorageManager::writeLog(String message) {
    // FILE_APPEND adds to the bottom of the file without erasing old data
    File file = SD.open("/machine_logs.txt", FILE_APPEND);
    
    if (file) {
        file.println(message);
        file.close(); // You MUST close the file, or the data is lost!
    } else {
        Serial.println("SD ERROR: Could not open file to write.");
    }
}

void StorageManager::printAllLogs() {
    // FILE_READ opens it just to look at it
    File file = SD.open("/machine_logs.txt", FILE_READ);
    
    if (!file) {
        Serial.println("SD READ: No logs found or file empty.");
        return;
    }

    Serial.println("\n===== START OF SD LOGS =====");
    while (file.available()) {
        Serial.write(file.read()); // Spit out one character at a time
    }
    Serial.println("\n====== END OF SD LOGS ======\n");
    
    file.close();
}

// Opens the directory so we can start reading files
void StorageManager::beginTemplateSearch() {
    if (_searchDir) _searchDir.close();
    _searchDir = SD.open("/prints");
}

// Grabs the next 512-byte file. Returns false when no more files exist.
bool StorageManager::getNextTemplate(uint8_t* buffer, String& outFilename) {
    if (!_searchDir) return false;

    File file = _searchDir.openNextFile();
    while (file) {
        // Look for .dat files specifically
        if (!file.isDirectory() && String(file.name()).endsWith(".dat")) {
            int bytesRead = file.read(buffer, 512);
            if (bytesRead == 512) {
                outFilename = String(file.name());
                file.close();
                return true; // Successfully loaded 512 bytes
            }
        }
        file.close();
        file = _searchDir.openNextFile(); // Check next file
    }
    return false; // Reached the end of the directory
}

// Fetches a specific user's template using a text ID
bool StorageManager::getTemplateByID(String id, uint8_t* buffer) {
    // 1. Glue the path, ID, and extension together
    // Example: "/prints/" + "202tt10993" + ".dat"
    String filepath = "/prints/" + id + ".dat"; 

    // 2. Try to open that specific file
    File file = SD.open(filepath, FILE_READ);
    if (!file) {
        return false; // The file for this ID does not exist
    }

    // 3. Read the 512 bytes
    int bytesRead = file.read(buffer, 512);
    file.close();

    // 4. Confirm we got the whole file safely
    return (bytesRead == 512);
}


void StorageManager::beginAdminSearch() {
    if (_searchDir) _searchDir.close();
    _searchDir = SD.open("/prints/admins");
}

void StorageManager::beginUserSearch() {
    if (_searchDir) _searchDir.close();
    _searchDir = SD.open("/prints/users");
}

// Reads the counter, increments it, and returns the ID
int StorageManager::getNextAvailableUserID() {
    int nextID = 1; // Default if file doesn't exist
    File file = SD.open("/prints/users/counter.txt", FILE_READ);
    if (file) {
        nextID = file.parseInt();
        file.close();
    }
    
    // Save the next number for future use
    SD.remove("/prints/users/counter.txt");
    file = SD.open("/prints/users/counter.txt", FILE_WRITE);
    if (file) {
        file.println(nextID + 1);
        file.close();
    }
    return nextID;
}

// Saves the 512 bytes to the users folder
bool StorageManager::saveNewTemplate(int userID, uint8_t* buffer) {
    char filepath[64];
    sprintf(filepath, "/prints/users/user%03d.dat", userID);
    File file = SD.open(filepath, FILE_WRITE);
    if (!file) return false;
    
    file.write(buffer, 512);
    file.close();
    return true;
}