#pragma once
#include <Arduino.h>
#include <SD.h>
class StorageManager {
    private:
    File _searchDir; // Keeps track of where we are in the folder
public:
    // Core system functions
    bool init();
    bool healthCheck();
    
    // Logging functions
    void writeLog(String message);
    void printAllLogs(); 

    // New methods for fetching templates
    void beginTemplateSearch();
    bool getNextTemplate(uint8_t* buffer, String& outFilename);

    bool getTemplateByID(String id, uint8_t* buffer);

    void beginAdminSearch();
    void beginUserSearch();
    int getNextAvailableUserID();
    bool saveNewTemplate(int userID, uint8_t* buffer);
};