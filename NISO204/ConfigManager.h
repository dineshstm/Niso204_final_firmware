#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include <EEPROM.h>
#include <ArduinoJson.h>
#include "WebResources.h"
#include "userdefs.h"
#include <Preferences.h>  // Make sure this is here

// External references to NISO204.ino functions/variables if needed
// Or we can just use the same EEPROM functions if made available or reimplement them here to be self-contained but consistent.
// To avoid linker errors with "multiple definition", we will declare the helper functions as extern or static inline 
// or simpler: just use EEPROM directly here with the KNOWN offsets.

// Offsets from NISO204.ino logic
#define ADDR_GATEWAY     0
#define ADDR_PORT        20
#define ADDR_CYCLEDUR    30
#define ADDR_BPCYCLEDUR  40
#define ADDR_SSID        100
#define ADDR_PASS        120

extern WebServer httpServer;
extern Preferences configPrefs; // Tell this file configPrefs exists in the .ino
extern byte mac[6];              // Declare the mac array
extern String mac2String(byte ar[]); // Declare the helper function
#define VERNUM "V1.0.2"   // Temporary definition if VERNUM is not in user

// --- ADD THESE HELPER FUNCTIONS HERE ---
String readStrNVS(const char* key, const char* defaultValue = "") {
    configPrefs.begin("niso_cfg", true);
    String val = configPrefs.getString(key, defaultValue);
    configPrefs.end();
    return val;
}

void writeStrNVS(const char* key, const String& str) {
    configPrefs.begin("niso_cfg", false);
    configPrefs.putString(key, str);
    configPrefs.end();
}
// ----------------------------------------
// Helper to read string from EEPROM (duplicated logic to ensure independence)
String readStr(int offset) {
    int len = EEPROM.read(offset);
    if (len > 50 || len < 0) return ""; // Basic sanity check
    char data[len + 1];
    for (int i = 0; i < len; i++) {
        data[i] = EEPROM.read(offset + 1 + i);
    }
    data[len] = '\0';
    return String(data);
}

// Helper to write string to EEPROM
void writeStr(int offset, String str) {
    int len = str.length();
    EEPROM.write(offset, len);
    for (int i = 0; i < len; i++) {
        EEPROM.write(offset + 1 + i, str[i]);
    }
    // Commit is done by caller usually, but we can do it here
    EEPROM.commit();
}

void handleRoot() {
    httpServer.send(200, "text/html", index_html);
}

// Scan Handler Removed as per request
// void handleScan() { ... }

void handleSaveWifi() {
    if (httpServer.hasArg("ssid")) {
        String ssid = httpServer.arg("ssid");
        String pass = httpServer.arg("password");
        
        writeStr(ADDR_SSID, ssid);
        writeStr(ADDR_PASS, pass);
        
        httpServer.send(200, "text/plain", "WiFi Saved");
        Serial.println("WiFi Configuration Updated via WebUI");
        delay(500);
        ESP.restart(); // Reboot to apply new WiFi
    } else {
        httpServer.send(400, "text/plain", "Missing SSID");
    }
}

void handleSaveApp() {
    bool changed = false;

    // --- Save the Nexus URL to NVS ---
    if (httpServer.hasArg("nexusUrl")) {
        String nUrl = httpServer.arg("nexusUrl");
        writeStrNVS("nexusUrl", nUrl); // Saves to "nexusUrl" key in NVS
        changed = true;
    }

    // --- Save the Selected Mode ---
    if (httpServer.hasArg("mode")) {
        String m = httpServer.arg("mode");
        writeStrNVS("mode", m); // Saves "nexus" or "ubique"
        changed = true;
    }
    if (httpServer.hasArg("gateway")) {
        writeStr(ADDR_GATEWAY, httpServer.arg("gateway"));
        changed = true;
    }
    if (httpServer.hasArg("port")) {
        writeStr(ADDR_PORT, httpServer.arg("port"));
        changed = true;
    }
    if (httpServer.hasArg("cycleDuration")) {
        writeStr(ADDR_CYCLEDUR, httpServer.arg("cycleDuration"));
        changed = true;
    }
    if (httpServer.hasArg("bpCycleDuration")) {
        writeStr(ADDR_BPCYCLEDUR, httpServer.arg("bpCycleDuration"));
        changed = true;
    }
    
    if (changed) {
        httpServer.send(200, "text/plain", "App Settings Saved");
        Serial.println("App Configuration Updated via WebUI");
    } else {
        httpServer.send(200, "text/plain", "No changes");
    }
}

void handleGetConfig() {
    StaticJsonDocument<512> doc;
    
    doc["gateway"] = readStr(ADDR_GATEWAY);
    doc["port"] = readStr(ADDR_PORT);
    doc["cycleDuration"] = readStr(ADDR_CYCLEDUR);
    doc["bpCycleDuration"] = readStr(ADDR_BPCYCLEDUR);
    doc["ssid"] = readStr(ADDR_SSID);
    doc["devId"] = mac2String(mac); // Your device MAC/ID
    doc["ver"] = VERNUM;           // Your Version "V1.0.1"
    // Do not send password back for security

    // --- ADD THESE LINES TO SEND THE SAVED MODE BACK TO THE WEB PAGE ---
    doc["mode"] = readStrNVS("mode", "nexus");      // Default to nexus if empty
    doc["nexusUrl"] = readStrNVS("nexusUrl", "");
    
    String json;
    serializeJson(doc, json);
    httpServer.send(200, "application/json", json);
}

void StartConfigAP() {
    String mac = WiFi.macAddress();
    mac.replace(":", "");
    // Taking last 4 chars for uniqueness LS_NISO_XXXX
    String suffix = mac.substring(mac.length() - 4);
    
    String ssid = String(AP_SSID_PREFIX) + suffix;
    const char* password = AP_PASSWORD;
    
    // Check if we are already connected to get the channel
    int channel = 1;
    if (WiFi.status() == WL_CONNECTED) {
        channel = WiFi.channel();
    }

    // Force AP+STA mode to ensure AP can exist alongside Station
    WiFi.mode(WIFI_AP_STA);
    
    // Start AP on the specific channel
    WiFi.softAP(ssid.c_str(), password, channel);
    
    IPAddress IP = WiFi.softAPIP();
    Serial.print("AP Started: ");
    Serial.println(ssid);
    Serial.print("AP IP address: ");
    Serial.println(IP);
    Serial.print("AP Channel: ");
    Serial.println(channel);
}

#include <Update.h>

// ... (Existing includes and handlers)

bool exitSetup = false;

void handleExit() {
    httpServer.send(200, "text/plain", "Exiting Setup Mode...");
    exitSetup = true;
}
void handleOTA() {
    HTTPUpload& upload = httpServer.upload();
    
    if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("Update Started: %s\n", upload.filename.c_str());
        
        // --- LED Indication: Solid ON at start ---
        pinMode(LED_STATUS, OUTPUT);
        digitalWrite(LED_STATUS, HIGH); 

        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { 
            Update.printError(Serial);
        }
    } 
    else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Update.printError(Serial);
        }
        
        // --- LED Indication: Fast Blink during writing ---
        static bool toggle = false;
        digitalWrite(LED_STATUS, toggle ? HIGH : LOW);
        toggle = !toggle;
    } 
    else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) { 
            Serial.printf("Update Success: %uB\nRebooting...\n", upload.totalSize);
            
            // --- LED Indication: Solid ON to signal successful finish ---
            digitalWrite(LED_STATUS, HIGH); 
        } else {
            Update.printError(Serial);
            
            // --- LED Indication: OFF if it failed ---
            digitalWrite(LED_STATUS, LOW); 
        }
    }
}
void StopConfigAP() {
    Serial.println("Stopping Config AP...");
    WiFi.softAPdisconnect(true);
    // Note: We do not stop the WebServer because it might be needed for OTA response, 
    // but in this flow we reboot or switch modes.
    // If not rebooting, we should probably stop the server or reconfigure it?
    // User wants "smooth operation as usual" after minute.
    // So we should probably shut down the Config Server to free resources/port 80?
    // Or leave it? Original code uses port 8001 for app.
    // Let's stop it for cleanliness.
    httpServer.close();
    WiFi.mode(WIFI_OFF); // Reset mode before App mode starts
    delay(100);
}

void StartConfigServer() {
    httpServer.on("/", HTTP_GET, handleRoot);
    // httpServer.on("/scan", HTTP_GET, handleScan); // Removed
    httpServer.on("/saveWifi", HTTP_POST, handleSaveWifi);
    httpServer.on("/saveApp", HTTP_POST, handleSaveApp);
    httpServer.on("/getConfig", HTTP_GET, handleGetConfig);
    
    // OTA Handler
    httpServer.on("/update", HTTP_POST, []() {
        httpServer.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK");
        delay(1000);
        ESP.restart();
    }, handleOTA);
    
    httpServer.on("/exit", HTTP_GET, handleExit);
    
    httpServer.begin();
    Serial.println("Configuration WebServer started on port 80");
}

void RunSetupLoop() {
    StartConfigAP();
    StartConfigServer();
    
    Serial.println("Entering 1-Minute Config Window...");
    unsigned long startTime = millis();
    while (millis() - startTime < 60000) {
        httpServer.handleClient();
        if (exitSetup) {
            Serial.println("User requested exit.");
            break;
        }
        delay(1);
    }
    
    Serial.println("Config Window Closed.");
    StopConfigAP();
}

// Remove RunConfigServer as it is replaced by RunSetupLoop logic or handled differently



#endif
