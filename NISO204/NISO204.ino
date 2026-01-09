/*
  Font draw speed and flicker test, draws all numbers 0-999 in each font
  Average time in milliseconds to draw is shown in red
  A total of 2890 characters are drawn in each font

  Needs fonts 2, 4, 6, 7 and 8

  Make sure all the display driver and pin connections are correct by
  editing the User_Setup.h file in the TFT_eSPI library folder.

  #########################################################################
  ###### DON'T FORGET TO UPDATE THE User_Setup.h FILE IN THE LIBRARY ######
  #########################################################################
  Revision I0.0.5
    Modification of URL for Home Network
    Dev: https://dev-gateway.lifesigns.us/api/v1/public/external-device/niso/data
    QA:    https://qa-api-gw.lifesigns.us/api/v1/public/external-device/niso/data
    ESP32 2.0.12
    AsyncWebServer 3.1.0
    ESP32 Wifi Manager 1.9.0
    ESP32 Analog Read 0.2.2 
  Revision I0.0.4
    Modification for Home care setting
    Scan for networks with LS_, fixed password
    Connect to the network. Configure root address as the gateway address
    API Base URL: https://vitals.api.lifesigns.us
    Uname/pwd: vitals_green_ocean / oA6nLc4YTK
    Added Error Messages for BP, SPO2 and also battery low indication
  Revision I0.0.3
    Added Pleth Data to transmission
    Fixed bug introduced in I0.0.2 that prevented 1 minute wait time after power on
  Revision I0.0.2
    Minimum Sp02 wait duration reduced to 0
  Revision I0.0.1
    Name: NISO204
    Integration of Itec SPO2

  Revision 0.0.3
    Suntech only revision 0.0.6h
    Reset Bp counter on manual button press
    Abort SPO2 handling on button press during spo2 test
    Sync Epoch time every time before push, if sync failed then revert to old value

  Revision 0.0.2
    Suntech only revision 0.0.6g
    Added default configuration
    Added ability to get configuration parameters
    Added separate variable for spo2 errors in json
    Pushing cycle durations in json
    Added ULP logic for LED blinking in sleep mode
    Added Toggling LED during wait time
    Added Glow LED during testing
    Fix for random 404, 10 communication error for NIBP module
  Revision 0.0.1
    Base version


*/
#include <WiFi.h>
#include "driver/adc.h"
//#include <WiFiClient.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HTTPUpdateServer.h>

#include <ArduinoJson.h>
#include <AsyncTCP.h>
#include "ESPAsyncWebServer.h"
#include "time.h"
#include <sys/time.h>
//#include <WiFiManager.h> // https://github.com/tzapu/WiFiManager
#if !(defined(ESP32))
#error This code is intended to run on ESP32 platform! Please check your Tools->Board setting.
#endif
// #include <ESP_WiFiManager.h>      //https://github.com/khoih-prog/ESP_WiFiManager
// #include <ESP_WiFiManager-Impl.h> //https://github.com/khoih-prog/ESP_WiFiManager
//#include <TFT_eSPI.h> // Hardware-specific library
//#include <SPI.h>
#include "userdefs.h"
#include "ConfigManager.h"
#include "bpmodule.h"
//#define FS_NO_GLOBALS
//#include <FS.h>
#include <EEPROM.h>
#include <ESP32AnalogRead.h>
#include "esp32/ulp.h"
#include "driver/rtc_io.h"
// ========== NEW MODE SYSTEM ==========
enum AppMode : uint8_t {
  MODE_NEXUS  = 0,
  MODE_UBIQVUE = 1
};

enum NetType : uint8_t {
  NET_LS_VITALS   = 0,
  NET_LSPL20_MPR  = 1,
  NET_UNKNOWN     = 2
};

// Global Variables
Preferences configPrefs; 
AppMode appMode = MODE_NEXUS;
NetType netType = NET_UNKNOWN;

//#include <ESP32Time.h>
ESP32AnalogRead adc;
const int lcdBrightness = 10; // (0-255)
#ifdef ESP32
//#include "SPIFFS.h" // For ESP32 only
#endif
#define TIMEOUTVAL 5000
// WiFiServer server(80);
#define OTA

#ifdef OTA
WebServer httpServer(80);
HTTPUpdateServer httpUpdater;
#endif
#define uS_TO_S_FACTOR 1000000ULL /* Conversion factor for micro seconds to seconds */
//#define TIME_TO_SLEEP 10800       /* Time ESP32 will go to sleep (in seconds) */

String gateway = "", port = "", cycDur = "", bpCycDur = "";
uint8_t gotGatewayIP = 0, gotGatewayPort = 0, passCodeValid = 0, gotCycleDuration = 0, gotSsid = 0, gotPwd = 0, gotBpCycleDuration = 0, gotStatusReq = 0;
String jsonData = "";
// DynamicJsonDocument doc(500);
StaticJsonDocument<40000> doc;
JsonArray spo2Data = doc.createNestedArray("Spo2Data");
JsonArray prData = doc.createNestedArray("PulseRate");
JsonArray epochData = doc.createNestedArray("EpochTime");
#ifdef MULTISPLIT
JsonArray plethData01 = doc.createNestedArray("Pleth_01s");
JsonArray plethData02 = doc.createNestedArray("Pleth_02s");
JsonArray plethData03 = doc.createNestedArray("Pleth_03s");
JsonArray plethData04 = doc.createNestedArray("Pleth_04s");
JsonArray plethData05 = doc.createNestedArray("Pleth_05s");
JsonArray plethData06 = doc.createNestedArray("Pleth_06s");
JsonArray plethData07 = doc.createNestedArray("Pleth_07s");
JsonArray plethData08 = doc.createNestedArray("Pleth_08s");
JsonArray plethData09 = doc.createNestedArray("Pleth_09s");
JsonArray plethData10 = doc.createNestedArray("Pleth_10s");
JsonArray plethData11 = doc.createNestedArray("Pleth_11s");
JsonArray plethData12 = doc.createNestedArray("Pleth_12s");
JsonArray plethData13 = doc.createNestedArray("Pleth_13s");
JsonArray plethData14 = doc.createNestedArray("Pleth_14s");
JsonArray plethData15 = doc.createNestedArray("Pleth_15s");
JsonArray plethData16 = doc.createNestedArray("Pleth_16s");
JsonArray plethData17 = doc.createNestedArray("Pleth_17s");
JsonArray plethData18 = doc.createNestedArray("Pleth_18s");
JsonArray plethData19 = doc.createNestedArray("Pleth_19s");
JsonArray plethData20 = doc.createNestedArray("Pleth_20s");
JsonArray plethData21 = doc.createNestedArray("Pleth_21s");
JsonArray plethData22 = doc.createNestedArray("Pleth_22s");
JsonArray plethData23 = doc.createNestedArray("Pleth_23s");
JsonArray plethData24 = doc.createNestedArray("Pleth_24s");
JsonArray plethData25 = doc.createNestedArray("Pleth_25s");
JsonArray plethData26 = doc.createNestedArray("Pleth_26s");
JsonArray plethData27 = doc.createNestedArray("Pleth_27s");
JsonArray plethData28 = doc.createNestedArray("Pleth_28s");
JsonArray plethData29 = doc.createNestedArray("Pleth_29s");
JsonArray plethData30 = doc.createNestedArray("Pleth_30s");
#else
JsonArray plethData01 = doc.createNestedArray("Pleth");
#endif
AsyncWebServer serverA(8001);

#ifdef OTA

const char *www_username = "admin";
const char *www_password = "LifeSigns@1";
// allows you to set the realm of authentication Default:"Login Required"
const char *www_realm = "Custom Auth Realm";
// the Content of the HTML response in case of Unautherized Access Default:empty
String authFailResponse = "Authentication Failed";
#endif

// NTP server to request epoch time
const char *ntpServer = "pool.ntp.org";
// Variable to save current epoch time
unsigned long epochTime;

#ifdef HOME_NW
bool isHomeNetwork = false;
String hUrlBase = "https://vitals.api.lifesigns.us";
String hName = "vitals_green_ocean";
String hPasswd = "oA6nLc4YTK";
//String hUrlBase = "https://uat2a.api.UBIQVUE.com";
#if I005
String hDataUrl = HOMEURL;
#endif
//String hName = "genclisj + gc@gmail.com";
//String hPasswd = "Striker@2024";
const char* accessToken;
#endif

// Function that gets current epoch time
unsigned long getTime()
{
  time_t now;
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    // Serial.println("Failed to obtain time");
    return (0);
  }
  time(&now);
  return now;
}

void setTime(long epoch, int ms)
{
  struct timeval tv;
  tv.tv_sec = epoch; // epoch time (seconds)
  tv.tv_usec = ms;   // microseconds
  settimeofday(&tv, NULL);
}
String gwStr;
String statStr;
String prtStr;
String cdStr;
String ssidStr;
String pwdStr;
String bpCdStr;


void loadAppConfig() {
  configPrefs.begin("niso_cfg", true); // Open in read-only mode
  String modeStr = configPrefs.getString("mode", "nexus");
  configPrefs.end();

  if (modeStr.equalsIgnoreCase("UBIQVUE")) {
    appMode = MODE_UBIQVUE;
  } else {
    appMode = MODE_NEXUS;
  }
  Serial.printf("System Mode Loaded: %s\n", modeStr.c_str());
}

uint16_t cycleDuration = CYCLE_DURATION;
uint16_t bpCycleDuration = CYCLE_DURATION;

uint8_t performBpTest = 0;
uint16_t checkBpDurationCnt = 0;
uint8_t timerWakeup = 0;
uint8_t gpioWakeup = 0;
#ifdef PLETH
uint16_t plethCnt = 0;
#endif
int writeStringToEEPROM(int addrOffset, const String &strToWrite)
{
  byte len = strToWrite.length();
  EEPROM.write(addrOffset, len);
  for (int i = 0; i < len; i++)
  {
    EEPROM.write(addrOffset + 1 + i, strToWrite[i]);
  }
  EEPROM.commit();
  return addrOffset + 1 + len;
}
int readStringFromEEPROM(int addrOffset, String *strToRead)
{
  int newStrLen = EEPROM.read(addrOffset);
  char data[newStrLen + 1];
  for (int i = 0; i < newStrLen; i++)
  {
    data[i] = EEPROM.read(addrOffset + 1 + i);
  }
  data[newStrLen] = '\0'; // !!! NOTE !!! Remove the space between the slash " / " and "0" (I've added a space because otherwise there is a display bug)
  *strToRead = String(data);
  return addrOffset + 1 + newStrLen;
}

void ClearEEPROM(void)
{
  for (int i = 0; i < EEPROM_SIZE; i++)
  {
    EEPROM.write(i, 0);
  }
}
void StoreGatewayDetails(String gwVal, String portVal, String cdVal, String bpCdVal)
{
  int eepromOffset = 0;
  String gwReadVal;

  ClearEEPROM();
  int str1AddrOffset = writeStringToEEPROM(eepromOffset, gwVal);
  //  Serial.print("GwBytes: ");
  //  Serial.println(str1AddrOffset);
  int str2AddrOffset = writeStringToEEPROM(20, portVal);
  int str3AddrOffset = writeStringToEEPROM(30, cdVal);
  int str4AddrOffset = writeStringToEEPROM(40, bpCdVal);
  //  Serial.print("PortBytes: ");
  //  Serial.println(str2AddrOffset);
  //  int newStr2AddrOffset = readStringFromEEPROM(eepromOffset, &gwReadVal);
  //  Serial.println(newStr2AddrOffset);
  //  Serial.println(gwReadVal);
}

void GetGatewayDetails(String *gwVal, String *portVal, String *cdVal, String *bpCdVal)
{
  int eepromOffset = 0;
  int newStr1AddrOffset = readStringFromEEPROM(eepromOffset, gwVal);
  //    Serial.print("Read GwBytes: ");
  //  Serial.println(newStr1AddrOffset);
  int newStr2AddrOffset = readStringFromEEPROM(20, portVal);
  int newStr3AddrOffset = readStringFromEEPROM(30, cdVal);
  int newStr3AddrOffse4 = readStringFromEEPROM(40, bpCdVal);
  //
  //    Serial.print("Read PortBytes: ");
  //  Serial.println(newStr2AddrOffset);
}

unsigned long currentTime = millis();
unsigned long previousTime = 0;
const long timeoutTime = 2000;
const int led = 13;

// TFT_eSPI tft = TFT_eSPI(); // Invoke custom library
BPM_MEASUREMENT_STATE bpmState = BPM_NONE;
SPO2_MEASUREMENT_STATE spo2State = SPO2_NONE;

unsigned long drawTime = 0;
hw_timer_t *timer = NULL;
volatile SemaphoreHandle_t timerSemaphore;
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;

volatile uint32_t isrCounter = 0;
volatile uint32_t lastIsrAt = 0;

int incRecv = 0;
uint8_t recvByte = 0;
uint8_t startByteRecvd = 0;
uint8_t modRespPacket[50] = {0};
uint8_t packetRecvd = 0, recvdO = 0, recvdK = 0, recvdA = 0;
uint8_t getPressureEn = 0;
uint8_t getReadingFlag = 0;
BP_RESULTS_STRUCT bpResultValues;
uint8_t measEndDetect = 0;
uint8_t gotPressure = 0;
uint8_t readPressure = 0;
uint16_t pressureVal = 0;
uint8_t abortIssued = 0, abortClosure = 0;



int spo2IncRecv = 0;
uint8_t spo2RecvByte = 0;
uint8_t spo2StartByteRecvd = 0;
uint8_t spo2ModRespPacket[50] = {0};
uint8_t spo2PacketRecvd = 0, spo2RecvdO = 0, spo2RecvdK = 0, spo2RecvdA = 0, spo2RecvdCnt = 0;
SPO2_RESULTS_STRUCT spo2ResultValues;

uint8_t spo2MeasEndDetect = 0;

uint8_t spo2AbortIssued = 0, spo2AbortClosure = 0;

uint8_t adcRead = 0;
uint16_t battValue = 100;
BPM_MEASUREMENT_MODE measureMode = ADULT;
struct Button
{
  const uint8_t PIN;
  uint32_t numberKeyPresses;
  bool pressed;
};

Button button1 = {MAINBUTTON, 0, false};
// Button button2 = {2, 0, false};

void IRAM_ATTR isr(void *arg)
{
  Button *s = static_cast<Button *>(arg);
  s->numberKeyPresses += 1;
  s->pressed = true;
}
void IRAM_ATTR onTimer()
{
  // Increment the counter and set the time of ISR
  portENTER_CRITICAL_ISR(&timerMux);
  isrCounter++;
  lastIsrAt = millis();
  portEXIT_CRITICAL_ISR(&timerMux);
  // Give a semaphore that we can check in the loop
  xSemaphoreGiveFromISR(timerSemaphore, NULL);
  // Serial.println(isrCounter);
  //  It is safe to use digitalRead/Write here if you want to toggle an output
}
void ulp_start(void)
{
  // Slow memory initialization
  memset(RTC_SLOW_MEM, 0, 8192);
  // if LED is connected to GPIO2 (specify by +14)
  const gpio_num_t ledPWMPin = GPIO_NUM_13;
  const int ledPWMBit = RTCIO_GPIO13_CHANNEL + 14;
  const long onMultiplier = 10;
  const long offMultiplier = 50;
  // GPIOx initialization (set to output and initial value is 0)
  rtc_gpio_init(ledPWMPin);
  rtc_gpio_set_direction(ledPWMPin, RTC_GPIO_MODE_OUTPUT_ONLY);
  rtc_gpio_set_level(ledPWMPin, 1);
  // Define ULP program
  const ulp_insn_t ulp_prog[] = {
    M_LABEL(1),
    I_WR_REG(RTC_GPIO_OUT_REG, ledPWMBit, ledPWMBit, LOW), // on
    I_MOVI(R0, 0),
    M_LABEL(2),
    I_DELAY(10000000),
    I_ADDI(R0, R0, 1),
    M_BL(2, 50),
    I_WR_REG(RTC_GPIO_OUT_REG, ledPWMBit, ledPWMBit, HIGH), // off
    I_MOVI(R0, 0),
    M_LABEL(3),
    I_DELAY(10000000),
    I_ADDI(R0, R0, 1),
    M_BL(3, 1000),
    M_BX(1),
  };
  // Run ULP program
  size_t size = sizeof(ulp_prog) / sizeof(ulp_insn_t);
  ulp_process_macros_and_load(0, ulp_prog, &size);
  ulp_run(0);
}

void ulp_stop(void)
{
  const ulp_insn_t ulp_prog[] = {
    M_LABEL(1),
    I_HALT(),

  };
  // Run ULP program
  size_t size = sizeof(ulp_prog) / sizeof(ulp_insn_t);
  ulp_process_macros_and_load(0, ulp_prog, &size);
  ulp_run(0);
}
String header;
String bpAdultCommand = "off";
String bpPediatricCommand = "off";
String bpAdultState = "off";
String bpPediatricState = "off";
String bpAdultPrevState = "off";
uint8_t handOverFromSpo2 = 0;
uint8_t displayMeasurement = 0, displayError = 0, displayPressure = 0;
// MovingAverage_uint16_t battPercentage;
// void MovingAverage_Clear16b(MovingAverage_uint16_t *averageStruct)
//{
//   uint8_t i;
//
//   for (i=0;i<NUMBER_OF_SAMPLES; i++)
//   {
//     averageStruct->InputBuffer[i] = 0;
//   }
//
//   averageStruct->ActualIndex = 0;
//   averageStruct->Result = 0;
//   averageStruct->sum = 0;
//   averageStruct->ValueThatGoesIn = 0;
//   averageStruct->ValueThatGoesOut = 0;
// }
//
// void MovingAverage_PushNewValue16b(MovingAverage_uint16_t *averageStruct,uint16_t newValue)
//{
//   averageStruct->ValueThatGoesIn = newValue;
//   averageStruct->ValueThatGoesOut = averageStruct->InputBuffer[averageStruct->ActualIndex];
//
//   averageStruct->InputBuffer[averageStruct->ActualIndex] = averageStruct->ValueThatGoesIn;
//
//   if (averageStruct->ActualIndex == (NUMBER_OF_SAMPLES-1))
//   {
//     averageStruct->ActualIndex = 0;
//   }
//   else
//   {
//     averageStruct->ActualIndex++;
//   }
//   averageStruct->sum = averageStruct->sum + averageStruct->ValueThatGoesIn - averageStruct->ValueThatGoesOut;
//
//   averageStruct->Result = (uint16_t)(averageStruct->sum/NUMBER_OF_SAMPLES);
// }

byte mac[6];
String mac2String(byte ar[])
{
  String s;
  s = "LS";
  for (byte i = 3; i < 6; ++i)
  {
    char buf[3];
    sprintf(buf, "%02X", ar[i]); // J-M-L: slight modification, added the 0 in the format for padding
    s += buf;
    // if (i < 5) s += ':';
  }
  return s;
}

#ifdef OTA
#ifdef SPO2EN
#if I005
#define VERNUM "I0.0.5"
#else
#define VERNUM "I0.0.4"
#endif
#else
#define VERNUM "0.0.6h"
#endif
#else
#define VERNUM "V0.0.5"
#endif
char statResponseString[100];
uint16_t statLen = 0;
void setup()////////////////////////////////////////////////////////////////////////////////
{

  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Suntech + Itec Module Start");
  Serial.println(VERNUM);
#ifdef ESP32_4M
  BPM_UART.begin(9600, SERIAL_8N1, BPM_TX_UC_RX, BPM_RX_UC_TX);
  SPO2_UART.begin(4800, SERIAL_8N1, SPO2_TX_UC_RX, SPO2_RX_UC_TX);
  Serial.println("ESP32");
#else
  BPM_UART.begin(9600);
  Serial.println("ESP32C3");
#endif
  pinMode(RESETSPO2, OUTPUT);
  StopSPO2();
  pinMode(LED_STATUS, OUTPUT);
  digitalWrite(LED_STATUS, LOW);

  WiFi.macAddress(mac);
  String bleDevId = mac2String(mac);
  String wifiMacString = WiFi.macAddress();
  char dnsVal[10] = {0};
  bleDevId.toCharArray(dnsVal, bleDevId.length() + 1);
  Serial.println(bleDevId);
  // ClearEEPROM();
  
  // ---------------------------------------------------------
  // 1-Minute Config Window with OTA
  // ---------------------------------------------------------
  // Must Initialize EEPROM first!
  EEPROM.begin(512); // Safe size for all config
  
  // Runs AP + WebServer for 60 seconds (blocking), then stops.
  RunSetupLoop();
  loadAppConfig(); // <--- ADD THIS LINE HERE
  
#ifndef HOME_NW
  EEPROM.begin(EEPROM_SIZE);
  Serial.print(F("\nStarting AutoConnect_ESP32_minimal on "));
  Serial.println(ARDUINO_BOARD);
  Serial.println(ESP_WIFIMANAGER_VERSION);
  Serial.println(dnsVal);
  ESP_WiFiManager ESP_wifiManager(dnsVal);
  ESP_wifiManager.autoConnect(dnsVal, "LifeSigns@1");
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.print(F("Connected. Local IP: "));
    Serial.println(WiFi.localIP());
  }
  else
  {
    Serial.println(ESP_wifiManager.getStatus(WiFi.status()));
  }
#else
  EEPROM.begin(EEPROM_SIZE2);
  // 1. ALWAYS try to scan for medical "LS_ABCDE" networks first (Required for UBIQVUE Mode)
  Serial.println("Scanning for medical LS_ABCDE networks...");
  CheckHomeNetwork();

  if (isHomeNetwork != true)
  {
    char espSSID[50] = {0}, espPw[50] = {0};
    String eepromSSIDStr, eepromPwStr;
    uint8_t ssidOffset = 100, pwOffset = 120;

    int readSSIDRet = readStringFromEEPROM(ssidOffset, &eepromSSIDStr);
    int readPWDRet = readStringFromEEPROM(pwOffset, &eepromPwStr);
    Serial.print(readSSIDRet);
    Serial.print('_');
    Serial.println(readPWDRet);
    eepromSSIDStr.toCharArray(espSSID, eepromSSIDStr.length() + 1);
    eepromPwStr.toCharArray(espPw, eepromPwStr.length() + 1);

      Serial.print("EEPROM SSID Read: ");
      Serial.println(eepromSSIDStr);
      
      bool connected = false;
// --- PRIORITY A: Try Saved Network (Your Custom SSID like 'net') ---
    if (eepromSSIDStr.length() > 0) {
        Serial.print("Priority A: Attempting Saved Network: ");
        Serial.println(eepromSSIDStr);
        WiFi.begin(espSSID, espPw);
        
        int retry = 0;
        while (WiFi.status() != WL_CONNECTED && retry < 25) { // ~12 seconds timeout
            delay(500);
            Serial.print(".");
            retry++;
        }

        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("\nSUCCESS: Connected to Saved Network!");
            connected = true;
        } else {
            Serial.println("\nSaved Network not found or failed.");
        }
    }

    // --- PRIORITY B: Try Hardcoded Backup (LSPL20) ONLY if Priority A failed ---
    if (!connected) {
        Serial.println("Priority B: Trying Hardcoded Backup (LSPL20)...");
        WiFi.begin("LSPL20", "LspL@#20");
        
        int retry = 0;
        while (WiFi.status() != WL_CONNECTED && retry < 20) {
            delay(500);
            Serial.print(".");
            retry++;
        }
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print(F("WiFi Connected! IP: "));
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nCRITICAL: All WiFi connection attempts failed.");
    }
  }
#endif

  if (MDNS.begin(dnsVal))
  {
    Serial.println("MDNS responder started");
    Serial.println(WiFi.localIP());
    Serial.println(dnsVal);
  }
  configTime(0, 0, ntpServer);
#ifdef OTA
  httpUpdater.setup(&httpServer, www_username, www_password);
  httpServer.begin();
#endif
  // Webserver to accept gateway configuration
  serverA.on("/", HTTP_GET, [](AsyncWebServerRequest * request)
  {

    int paramsNr = request->params();
    Serial.println(paramsNr);

    for (int i = 0; i < paramsNr; i++) {

      const AsyncWebParameter* p = request->getParam(i);
      //Serial.print("Param name: ");
      Serial.print(p->name());
      Serial.print(": ");
      Serial.println(p->value());
      Serial.println("------");
      if (p->name() == "passcode")
      {
        if (p->value() == www_password)
        {
          passCodeValid = 1;
        }
        else
        {
          passCodeValid = 0;
        }

      }
      if (p->name() == "getConfig")
      {
        gotStatusReq = 1;
        statStr = p->value();
        //gateway += " / spo2_data";

      }
      if (p->name() == "gateway")
      {
        gotGatewayIP = 1;
        gwStr = p->value();
        //gateway += " / spo2_data";

      }
      if (p->name() == "port")
      {
        gotGatewayPort = 1;
        prtStr = p->value();
      }
      if (p->name() == "cycleDuration")
      {
        gotCycleDuration = 1;
        cdStr = p->value();
      }
      if (p->name() == "ssid")
      {
        gotSsid = 1;
        ssidStr = p->value();
      }
      if (p->name() == "password")
      {
        gotPwd = 1;
        pwdStr = p->value();
      }
#ifdef SPO2EN
      if (p->name() == "bpCycleDuration")
      {
        gotBpCycleDuration = 1;
        bpCdStr = p->value();
      }
#else
      if (gotCycleDuration = 1)
      {
        gotBpCycleDuration = 1;
        bpCdStr = cdStr;
      }
#endif

    }
    if (passCodeValid && gotStatusReq)
    {
      GetGatewayDetails(&gateway, &port, &cycDur, &bpCycDur);
      Serial.println(gateway);
      Serial.println(port);
      if (! (gateway.length() > 0 && gateway.length() < 20))
      {
        gateway = DEFAULT_GATEWAY;
        Serial.print("Default Gateway: ");
        Serial.println(gateway);
      }
      gateway.toCharArray(statResponseString, gateway.length() + 1, 0);
      statLen = strlen(statResponseString);
      statResponseString[statLen] = ',';
      //Serial.println(statResponseString);
      if (!(port.length() > 0 && port.length() < 6))
      {
        Serial.println(port.length());
        port = DEFAULT_PORT;
        Serial.print("Default Port: ");
        Serial.println(port);
      }
      statLen = strlen(statResponseString);
      port.toCharArray(statResponseString + statLen, port.length() + 1, 0);
      statLen = strlen(statResponseString);
      statResponseString[statLen] = ',';
      // Serial.println(statResponseString);
#ifdef SPO2EN
      if (!(cycDur.length() > 0 && cycDur.length() < 10))
      {
        cycDur = DEFAULT_SPO2_CYCLEDURAIOTN;
      }
      statLen = strlen(statResponseString);
      cycDur.toCharArray(statResponseString + statLen, cycDur.length() + 1, 0);
      statLen = strlen(statResponseString);
      statResponseString[statLen] = ',';
      // Serial.println(statResponseString);
#endif
      if (!(bpCycDur.length() > 0 && bpCycDur.length() < 10))
      {
        bpCycDur = DEFAULT_BPM_CYCLEDURATION;
      }
      statLen = strlen(statResponseString);
      bpCycDur.toCharArray(statResponseString + statLen, bpCycDur.length() + 1, 0);
      //Serial.println(statResponseString);
      request->send(200, "text/plain", String(statResponseString) );
      for (uint8_t cI = 0; cI < 100; cI++)
      {
        statResponseString[cI] = 0;

      }
      gotStatusReq = 0;
    }

    else if (gotSsid && gotPwd && passCodeValid)
    {
      DisableWiFi();
      char ssid[50] = {0}, password[50] = {0};
      ssidStr.toCharArray(ssid, ssidStr.length() + 1);
      pwdStr.toCharArray(password, pwdStr.length() + 1);
      Serial.println("Pwd Len: ");
      Serial.println(pwdStr.length());
      WiFi.begin(ssid, password);
      uint8_t countConnectionTry = 0;
      while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.print(".");
        if (countConnectionTry > MAXRETRIES)
          ESP.restart();
        else
          countConnectionTry++;
      }
      Serial.println("Access Point Configured");
      request->send(200, "text/plain", "Access Point Configured!");
      delay(1000);
      gotSsid = 0;
      gotPwd = 0;
      //ESP.restart();

      //    server.end();
    }

    else if (gotGatewayIP && gotGatewayPort && passCodeValid && gotCycleDuration && gotBpCycleDuration && !gotStatusReq)
    {
      Serial.println("Gateway Configured");
      StoreGatewayDetails(gwStr, prtStr, cdStr, bpCdStr);
      request->send(200, "text/plain", "Gateway Configured!");
      GetGatewayDetails(&gateway, &port, &cycDur, &bpCycDur);
      cycleDuration = cycDur.toInt();
      bpCycleDuration = bpCycDur.toInt();
      bpCycleDuration /= cycleDuration;
      esp_sleep_enable_timer_wakeup(cycleDuration * 60 * uS_TO_S_FACTOR);
      cycleDuration -= 1; //reducing wait time to 0
      //    server.end();

      //    server.end();
    }
    else
      request->send(200, "text/plain", "message received");
  });

  passCodeValid = 0;

  // Initialising Json data for transfers
  doc["BLEDeviceID"] = bleDevId;

  spo2Data.add(127);
  prData.add(255);
  doc["SPO2Error"] = 0;
  doc["PlethCnt"] = 0;
  doc["BPSystolic"] = 404;
  doc["BPDiastolic"] = 404;
#ifdef SPO2EN
  doc["DeviceName"] = DEVNAME;
#else
  doc["DeviceName"] = DEVNAMENIBP;
#endif
  doc["DeviceMACAddress"] = wifiMacString;
#ifdef SPO2EN
  doc["BLEGatewayName"] = DEVNAME;
#else
  doc["BLEGatewayName"] = DEVNAMENIBP;
#endif
  doc["BLEGatewayFWVersion"] = VERNUM;
  doc["BLEDeviceBatteryInfo"] = 100;

  serverA.begin();
  Serial.println("HTTP server started");

  bpmState = BPM_NONE;
  spo2State = SPO2_NONE;
  // Create semaphore to inform us when the timer has fired
  timerSemaphore = xSemaphoreCreateBinary();

  pinMode(button1.PIN, INPUT_PULLUP);
  // attachInterruptArg(button1.PIN, isr, &button1, FALLING);
  //   pinMode(button2.PIN, INPUT_PULLUP);
  //   attachInterruptArg(button2.PIN, isr, &button2, FALLING);
  ResetBPModule();
  // digitalWrite(LED_STATUS, LOW);
  delay(3000);

  digitalWrite(LED_STATUS, HIGH);
  delay(4000);
  GetGatewayDetails(&gateway, &port, &cycDur, &bpCycDur);
  if (gateway.length() > 0 && gateway.length() < 16)
  {
    gotGatewayIP = 1;
    Serial.print("Gateway: ");
    Serial.println(gateway);
  }
  else
  {
    gotGatewayIP = 1;
    gateway = DEFAULT_GATEWAY;
  }
  if (port.length() > 0 && port.length() < 5)
  {
    gotGatewayPort = 1;
    Serial.print("Port: ");
    Serial.println(port);
  }
  else
  {
    gotGatewayPort = 1;
    port = DEFAULT_PORT;
  }
  if (cycDur.length() > 0 && cycDur.length() < 10)
  {
    // gotCycleDuration = 1;
    // Serial.print("Cycle Duration: ");
    // Serial.println(cycDur);
    if (cycDur.toInt() > 0 && cycDur.toInt() < 32000)
    {
      gotCycleDuration = 1;
      Serial.print("Cycle Duration: ");
      Serial.println(cycDur);
      cycleDuration = cycDur.toInt();
    }
  }
  else
  {
    gotCycleDuration = 1;
    cycDur = DEFAULT_SPO2_CYCLEDURAIOTN;
    cycleDuration = cycDur.toInt();
  }
  if (bpCycDur.length() > 0 && bpCycDur.length() < 10)
  {

    if (bpCycDur.toInt() > 0 && bpCycDur.toInt() < MAX_REPETITION_DURATION)
    {
      gotBpCycleDuration = 1;
      Serial.print("BP Cycle Duration: ");
      Serial.println(bpCycDur);
      bpCycleDuration = bpCycDur.toInt();
      bpCycleDuration /= cycleDuration;
    }
  }
  else
  {
    gotBpCycleDuration = 1;

    bpCycDur = DEFAULT_BPM_CYCLEDURATION;
    bpCycleDuration = bpCycDur.toInt();
    bpCycleDuration /= cycleDuration;
  }

#ifdef SPO2EN
  doc["SPO2CycleDuration"] = cycDur;
  doc["BPCycleDuration"] = bpCycDur;
#else
  doc["SPO2CycleDuration"] = 0;
  doc["BPCycleDuration"] = bpCycDur;
#endif
  digitalWrite(LED_STATUS, LOW);
  Serial.print("Cycle Duration: ");
  Serial.println(cycleDuration);
  if (cycleDuration > 0)
    cycleDuration -= 1;
  if (cycleDuration > 0)
    esp_sleep_enable_timer_wakeup(cycleDuration * 60 * uS_TO_S_FACTOR);
  gpio_wakeup_enable(GPIO_NUM_4, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  adc.attach(BATT_ADC);
  delay(500);
  battValue = GetBattValue();
  performBpTest = 1;  // enable BP start first 
  // MovingAverage_Clear16b(&battPercentage);
  //  Use 1st timer of 4 (counted from zero).
  //  Set 80 divider for prescaler (see ESP32 Technical Reference Manual for more
  //  info).
  timer = timerBegin(0, 80, true);

  // Attach onTimer function to our timer.
  timerAttachInterrupt(timer, &onTimer, true);

  // Set alarm to call onTimer function every second (value in microseconds).
  // Repeat the alarm (third parameter)
  timerAlarmWrite(timer, 1000000, true);
  // Start an alarm
  timerAlarmEnable(timer);
}

uint16_t GetBattValue(void)
{
  uint16_t battVal = 0;
  uint8_t battArrayIndex = 0;
  uint16_t battAdc = 0;

  for (battArrayIndex = 0; battArrayIndex < 5; battArrayIndex++)
  {
    // battAdc = (uint16_t)(analogRead(BATT_ADC) * 2800 / 4096);
    battAdc = (uint16_t)(adc.readVoltage() * 1000);

    if (battAdc > BATT_0)
    {
      battVal += (battAdc - BATT_0) * 100 / BATT_RANGE;
    }
    else
    {
      battVal = 0;
    }

    delay(100);
  }
  battVal /= 5;

  if (battVal > 100)
    battVal = 100;
  Serial.print("Battery: ");
  Serial.println(battAdc);

  return battVal;
}
void DisableWiFi(void)
{
  adc_power_off();
  WiFi.disconnect(true); // Disconnect from the network
  WiFi.mode(WIFI_OFF);   // Switch WiFi off
}

void print_wakeup_reason()
{
  esp_sleep_wakeup_cause_t wakeup_reason;

  wakeup_reason = esp_sleep_get_wakeup_cause();

  switch (wakeup_reason)
  {
    case ESP_SLEEP_WAKEUP_EXT0:
      Serial.println("Wakeup caused by external signal using RTC_IO");
      break;
    case ESP_SLEEP_WAKEUP_EXT1:
      Serial.println("Wakeup caused by external signal using RTC_CNTL");
      break;
    case ESP_SLEEP_WAKEUP_TIMER:
      Serial.println("Wakeup caused by timer");
      timerWakeup = 1;
      break;
    case ESP_SLEEP_WAKEUP_TOUCHPAD:
      Serial.println("Wakeup caused by touchpad");
      break;
    case ESP_SLEEP_WAKEUP_ULP:
      Serial.println("Wakeup caused by ULP program");
      break;
    case ESP_SLEEP_WAKEUP_GPIO:
      Serial.println("Wakeup caused by GPIO");
      gpioWakeup = 1;
      break;
    default:
      Serial.printf("Wakeup was not caused by deep sleep: % d\n", wakeup_reason);
      break;
  }
}
#ifdef HOME_NW
bool LoginHome()
{
  String authURL = GetAuthURL();
  bool loginSuccess = false;
  if (authURL != "fail")
  {
    accessToken = GetToken(authURL);
    // Serial.println(accessToken);
    if (accessToken != "fail")
    {
      loginSuccess = true;
      Serial.println("Login Successful!");
    }
  }

  return loginSuccess;
}

String GetAuthURL()
{
  HTTPClient http;
  StaticJsonDocument<500> resp;
  String authURL;

  //  uint8_t retryWifiReconnect = 0;
  char buf[100] = {0};
  String address = hUrlBase + "/api/v1/resources/auth";
  address.toCharArray(buf, address.length() + 1);
  Serial.println(buf);

  http.begin(buf);
  http.addHeader("Accept", "application/json,text/plain,*/*");
  http.addHeader("Content-Type", "application/json");
  http.addHeader("User-Agent", "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/81.0.4044.138 Safari/537.36");
  int httpCode = http.GET();
  int retryCount = 0;
  while (httpCode != HTTP_CODE_OK && retryCount < MAXRETRIES)
  {

    retryCount++;
    Serial.printf("[HTTP] GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
    delay(3000);
    httpCode = http.GET();
  }
  if (httpCode > 0)
  {
    // HTTP header has been send and Server response header has been handled
    Serial.printf("[HTTP] GET... code: %d\n", httpCode);

    // file found at server
    if (httpCode == HTTP_CODE_OK)
    {
      String payload = http.getString();
      // Serial.println(payload);
      deserializeJson(resp, payload);
      const char* respData = resp["data"];
      Serial.println(respData);
      authURL = respData;
    }
  }
  else
  {
    Serial.printf("[HTTP] GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
    authURL = "fail";
  }

  http.end();
  delay(1000);
  return authURL;
}

const char* GetToken(String url)
{
  HTTPClient http;
  // DynamicJsonDocument tResp(3000);
  StaticJsonDocument<3000> tResp;
  const char* token;

  //  uint8_t retryWifiReconnect = 0;
  char buf[100] = {0}; //"192.168.1.19";
  String address = url + "/auth/realms/lsdev/protocol/openid-connect/token";
  address.toCharArray(buf, address.length() + 1);
  Serial.println(buf);
  String payload = "client_id=InfinityRelayApp&username=" + hName;
  //Serial.println(payload);
  payload += "&password=" + hPasswd + "&grant_type=password";
  //const char* payload = "client_id=InfinityRelayApp&username=relay_app&password=Life@Relay&grant_type=password";
  Serial.println(payload);
  //delay(5000);
#if 1
  http.begin(buf);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  int httpCode = http.POST(payload);
  int retryCount = 0;
  //delay(3000);
  while (httpCode != HTTP_CODE_OK && retryCount < MAXRETRIES)
  {

    retryCount++;
    Serial.printf("[HTTP] POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
    delay(10000);
    httpCode = http.POST(payload);
  }
  if (httpCode > 0)
  {
    // HTTP header has been send and Server response header has been handled
    Serial.printf("[HTTP] POST... code: %d\n", httpCode);

    // file found at server
    if (httpCode == HTTP_CODE_OK)
    {
      String response = http.getString();
      // Serial.println(response);
      deserializeJson(tResp, response);
      const char* respData = tResp["access_token"];
      const char* respTType = tResp["token_type"];
      const char* respSession = tResp["session_state"];
      // Serial.println(resp);
      token = respData;
      // Serial.print("Token: ");
      // Serial.println(token);
      // Serial.print("Token Type: ");
      // Serial.println(respTType);
      // Serial.print("Session State: ");
      // Serial.println(respSession);
    }
    else
      token = "fail";
  }
  else
  {
    Serial.printf("[HTTP] POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
    token = "fail";
  }

  http.end();
#else
  token = "fail";
#endif
  delay(1000);
  return token;

}

void CheckHomeNetwork()
{
  Serial.println("scan start");
  int wifiLoopCnt = 5;
  while (wifiLoopCnt)
  {
    // WiFi.scanNetworks will return the number of networks found
    int n = WiFi.scanNetworks();

    Serial.println("scan done");
    if (n == 0) {
      Serial.println("no networks found");
    } else {
      Serial.print(n);
      Serial.println(" networks found");
      for (int i = 0; i < n; ++i) {
        Serial.print(i + 1);
        Serial.print(": ");
        Serial.print(WiFi.SSID(i));
        Serial.print(" (");
        Serial.print(WiFi.RSSI(i));
        Serial.print(")");
        Serial.println((WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? " " : "*");
        delay(10);
        // Print SSID and RSSI for each network found
        String ssidCheckStr = WiFi.SSID(i);
        if (ssidCheckStr.startsWith("LS_", 0))
        {
          ssidStr = ssidCheckStr;
          pwdStr = "copernicus";

          //          gotGatewayIP = 1;
          //          gotGatewayPort = 1;
          //          gotCycleDuration = 1;
          //          gotSsid = 1;
          //          gotPwd = 1;
          //          gotBpCycleDuration = 1;
          //          passCodeValid = 1;
          wifiLoopCnt = 1;


          DisableWiFi();
          char ssid[50], password[50];
          ssidStr.toCharArray(ssid, ssidStr.length() + 1);
          pwdStr.toCharArray(password, pwdStr.length() + 1);
          WiFi.begin(ssid, password);
          uint8_t status = 0;

          delay(WIFI_MULTI_1ST_CONNECT_WAITING_MS);
          int i = 0;
          while ( ( i++ < 20 ) && ( status != WL_CONNECTED ) )
          {
            status = WiFi.status();

            if ( status == WL_CONNECTED )
              break;
            else
              delay(WIFI_MULTI_CONNECT_WAITING_MS);
          }
          if (status == WL_CONNECTED)
          {
            Serial.print(F("Connected. Local IP: "));
            Serial.println(WiFi.localIP());
            Serial.println("Access Point Configured");
            delay(1000);
            gotSsid = 0;
            gotPwd = 0;
            isHomeNetwork = true;
            // gwStr = WiFi.gatewayIP().toString();
            // prtStr = DEFAULT_PORT;
            GetGatewayDetails(&gateway, &port, &cycDur, &bpCycDur);
            cdStr = cycDur;
            bpCdStr = bpCycDur;

            // StoreGatewayDetails(gwStr, prtStr, cdStr, bpCdStr);
            // GetGatewayDetails(&gateway, &port, &cycDur, &bpCycDur);
            cycleDuration = cycDur.toInt();
            bpCycleDuration = bpCycDur.toInt();
           // bpCycleDuration /= cycleDuration;
            Serial.println("Gateway Configured");
            esp_sleep_enable_timer_wakeup(cycleDuration * 60 * uS_TO_S_FACTOR);

            Serial.print(ssidStr);
            Serial.print(",");
            Serial.print(pwdStr);
            Serial.print(",");
            Serial.print(gwStr);
            Serial.print(",");
            Serial.print(prtStr);
            Serial.print(",");
            Serial.print(cdStr);
            Serial.print(",");
            Serial.println(bpCdStr);
            break;
          }


          // WiFi.begin(ssid, password);



          //ESP.restart();

          //    server.end();
          // if (LoginHome() == true)

        }

      }
    }
    Serial.println("");

    // Wait a bit before scanning again
    delay(5000);
    wifiLoopCnt--;
  }

}

void HttpSendHomeJson(void)
{
  HTTPClient http;
  StaticJsonDocument<500> resp;
  String authURL;

  //  uint8_t retryWifiReconnect = 0;
  char buf[100] = {0}; //"192.168.1.19";
#if I005
  String address = HOMEURL;
#else
  String address = hUrlBase + "/api/v1/resources/external-device/data";
#endif
  address.toCharArray(buf, address.length() + 1);
  Serial.println(buf);
  if (LoginHome() == true)
  {
    Serial.print("Access Token: ");
    Serial.println(accessToken);
    http.begin(buf);
    http.addHeader("Authorization", (const String) accessToken);
    http.addHeader("Accept", "application/json, text/plain, */*");
    http.addHeader("Content-Type", "application/json");
    http.addHeader("User-Agent", "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/81.0.4044.138 Safari/537.36");
    int httpCode = http.POST(jsonData);
    int retryCount = 0;
    while (httpCode != HTTP_CODE_OK && retryCount < MAXRETRIES)
    {
      retryCount++;
      Serial.printf("[HTTP] POST... code: % d\n", httpCode);
      delay(3000);
      httpCode = http.POST(jsonData);
    }
    if (httpCode > 0)
    {
      // HTTP header has been send and Server response header has been handled
      Serial.printf("[HTTP] POST... code: % d\n", httpCode);

      // file found at server
      if (httpCode == HTTP_CODE_OK)
      {
        String payload = http.getString();
        Serial.println(payload);
      }
    }
    else
    {
      Serial.printf("[HTTP] POST... failed, error: % s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
    delay(1000);
  }


}
void HttpSendHospJson(void)
{
  HTTPClient http;
  //  uint8_t retryWifiReconnect = 0;
  int httpPort = port.toInt();
  char buf[100] = {0}; //"192.168.1.19";
  String address = "http://" + gateway + ":" + port + "/spo2_data";

  address.toCharArray(buf, address.length() + 1);
  Serial.println(buf);

  //  while (WiFi.status() != WL_CONNECTED)
  //  {
  //
  //    WiFi.mode(WIFI_STA);
  //    WiFi.reconnect();
  //    delay(5000);
  //    retryWifiReconnect++;
  //    if (retryWifiReconnect > 5)
  //    {
  //      retryWifiReconnect = 0;
  //      break; // ESP.restart();
  //    }
  //
  //    // digitalWrite(LED_STATUS, LOW);
  //  }
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("WiFi connected");

    http.begin(buf);
    http.addHeader("Content-Type", "application/json");
    int httpCode = http.POST(jsonData);
    int retryCount = 0;
    while (httpCode != HTTP_CODE_OK && retryCount < MAXRETRIES)
    {

      retryCount++;
      Serial.printf("[HTTP] POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
      delay(3000);
      httpCode = http.POST(jsonData);
    }
    if (httpCode > 0)
    {
      // HTTP header has been send and Server response header has been handled
      Serial.printf("[HTTP] POST... code: %d\n", httpCode);

      // file found at server
      if (httpCode == HTTP_CODE_OK)
      {
        String payload = http.getString();
        Serial.println(payload);
      }
    }
    else
    {
      Serial.printf("[HTTP] POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();

    delay(1000);

#ifdef UDP_SEND
    // Create and send UDP packet
    Udp.beginPacket(serverIP, serverPort);
    doc["httpCode"] = httpCode;
    char jsonUdpData[5000] = {0};
    String jsonUdpStr;
    serializeJson(doc, jsonUdpStr);
    jsonUdpStr.toCharArray(jsonUdpData, jsonUdpStr.length() + 1);
    Serial.println(jsonUdpData);
    //    strcat(jsonUdpData, "{'httpCode:'" + httpCode + '}');
    Udp.write((uint8_t *)jsonUdpData, strlen(jsonUdpData));
    Udp.endPacket();
#endif
#ifdef WIFI_PARA

    wifiPar["bssid"] = WiFi.BSSIDstr();
    wifiPar["devid"] = dnsVal;
    wifiPar["rssid"] = WiFi.RSSI();
    wifiPar["httpCode"] = httpCode;
    serializeJson(wifiPar, wifiParData);
    char bufhttp[100] = {0};
    address = "http://ls.towerstay.com/api/bp/info";
    address.toCharArray(bufhttp, address.length() + 1);
    http.begin(bufhttp);
    http.addHeader("Content-Type", "application/json");
    Serial.println(wifiParData);
    httpCode = http.POST(wifiParData);
    if (httpCode > 0)
    {
      // HTTP header has been send and Server response header has been handled
      Serial.printf("[HTTPS] INFO POST... code: %d\n", httpCode);

      // file found at server
      if (httpCode == HTTP_CODE_OK)
      {
        String payload = http.getString();
        Serial.println(payload);
      }
    }
    else
    {
      Serial.printf("[HTTP] INFO POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();

    delay(1000);
    char bufhttp2[100] = {0};
    address = "http://ls.towerstay.com/api/bp/measure";
    address.toCharArray(bufhttp2, address.length() + 1);
    http.begin(bufhttp2);
    http.addHeader("Content-Type", "application/json");
    Serial.println(jsonData);
    httpCode = http.POST(jsonData);
    if (httpCode > 0)
    {
      // HTTP header has been send and Server response header has been handled
      Serial.printf("[HTTPS] MEASURE POST... code: %d\n", httpCode);

      // file found at server
      if (httpCode == HTTP_CODE_OK)
      {
        String payload = http.getString();
        Serial.println(payload);
      }
    }
    else
    {
      Serial.printf("[HTTP] MEASURE POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();

    delay(1000);
#endif
  }

}
void detectNetworkType() {
  String s = WiFi.SSID();
  if (s.startsWith("LS_"))        netType = NET_LS_VITALS;
  else if (s.startsWith("LSPL20")) netType = NET_LSPL20_MPR;
  else                             netType = NET_UNKNOWN;
}
void HttpSendJson(void)
{
  // 1. Detect if we are on LS_ or LSPL20
  detectNetworkType();
  // 1. Check if we are in NEXUS mode
  if (appMode == MODE_NEXUS) {
      Serial.println(">>> NEXUS MODE ACTIVE <<<");
      sendJsonToNexus(); // Direct push to your configured URL
  }
 // 2. Otherwise, run your existing UBIQVUE/HOME/HOSP logic
 // 3. UBIQVUE MODE LOGIC (Table Item 2)
  else if (appMode == MODE_UBIQVUE) {
      if (netType == NET_LS_VITALS) {
          Serial.println(">>> UBIQVUE MODE (LS_ABCDE): Using Auth Token...");
          HttpSendHomeJson(); // Existing Vitals Auth Logic
      } 
      else if (netType == NET_LSPL20_MPR) {
          Serial.println(">>> UBIQVUE MODE (LSPL20): Using Local IP/Port...");
          HttpSendHospJson(); // Existing Local IP Logic
      }
      else {
          Serial.println(">>> UBIQVUE ERROR: Not connected to a supported LS network.");
      }
  }
  DisableWiFi();
  // Changes to ensure no wait time for SpO2
  if (cycleDuration > 0)
  {
    Serial.println("Going to sleep now");
    Serial.flush();
    delay(1000);
    digitalWrite(LED_STATUS, HIGH);
    ulp_start();
    esp_light_sleep_start();
    ulp_stop();
    print_wakeup_reason();
    if (gpioWakeup)
    {
      gpioWakeup = 0;
      performBpTest = 1;
      checkBpDurationCnt = 0;
    }
    adc_power_on();
  }
  else
  {
    timerWakeup = 1;
  }
  if (timerWakeup)
  {
    timerWakeup = 0;
    checkBpDurationCnt++;
    if (checkBpDurationCnt == bpCycleDuration)
    {
      performBpTest = 1;
      checkBpDurationCnt = 0;
    }
  }
  pinMode(LED_STATUS, OUTPUT);

  digitalWrite(LED_STATUS, LOW);
  delay(1000);
  battValue = GetBattValue();
  delay(1000);
  // ResetSPO2Module();
  digitalWrite(LED_STATUS, HIGH);
}
#else
void HttpSendJson(void)
{
  HTTPClient http;
  //  uint8_t retryWifiReconnect = 0;
  int httpPort = port.toInt();
  char buf[100] = {0}; //"192.168.1.19";
  String address = "http://" + gateway + ":" + port + "/spo2_data";
  address.toCharArray(buf, address.length() + 1);
  Serial.println(buf);

  //  while (WiFi.status() != WL_CONNECTED)
  //  {
  //
  //    WiFi.mode(WIFI_STA);
  //    WiFi.reconnect();
  //    delay(5000);
  //    retryWifiReconnect++;
  //    if (retryWifiReconnect > 5)
  //    {
  //      retryWifiReconnect = 0;
  //      break; // ESP.restart();
  //    }
  //
  //    // digitalWrite(LED_STATUS, LOW);
  //  }
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("WiFi connected");

    http.begin(buf);
    http.addHeader("Content-Type", "application/json");
    int httpCode = http.POST(jsonData);
    int retryCount = 0;
    while (httpCode != HTTP_CODE_OK && retryCount < MAXRETRIES)
    {

      retryCount++;
      Serial.printf("[HTTP] POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
      delay(3000);
      httpCode = http.POST(jsonData);
    }
    if (httpCode > 0)
    {
      // HTTP header has been send and Server response header has been handled
      Serial.printf("[HTTP] POST... code: %d\n", httpCode);

      // file found at server
      if (httpCode == HTTP_CODE_OK)
      {
        String payload = http.getString();
        Serial.println(payload);
      }
    }
    else
    {
      Serial.printf("[HTTP] POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
    delay(1000);
  }
  DisableWiFi();
  // Changes to ensure no wait time for SpO2
  if (cycleDuration > 0)
  {
    Serial.println("Going to sleep now");
    Serial.flush();
    delay(1000);

    digitalWrite(LED_STATUS, HIGH);
    ulp_start();
    esp_light_sleep_start();
    ulp_stop();
    print_wakeup_reason();
    if (gpioWakeup)
    {
      gpioWakeup = 0;
      performBpTest = 1;
      checkBpDurationCnt = 0;
    }
    adc_power_on();
  }
  else
  {
    timerWakeup = 1;
  }
  if (timerWakeup)
  {
    timerWakeup = 0;
    checkBpDurationCnt++;
    if (checkBpDurationCnt == bpCycleDuration)
    {
      performBpTest = 1;
      checkBpDurationCnt = 0;
    }
  }



  pinMode(LED_STATUS, OUTPUT);

  digitalWrite(LED_STATUS, LOW);
  delay(1000);
  battValue = GetBattValue();
  delay(1000);
  // ResetSPO2Module();
  digitalWrite(LED_STATUS, HIGH);
}
#endif
uint8_t onceStart = 0, inflationStarted = 0;
uint16_t spo2TimeOutCnt = 0, bpmTimeOutCnt = 0, bpmPingTimeOutCnt = 0, getReadingTimeOut = 0;
uint8_t firstTime = 1;
uint16_t timerToStart = 0;
uint8_t startTest = 0, nextTestCheck = 0;
uint8_t ledState = HIGH;
void loop()
{
  // put your main code here, to run repeatedly:

  char errorVal[10];
  uint8_t retryWifiReconnect = 0;
  uint8_t epochGetCount = 0;
  unsigned long epochTempTime = 0;
  uint16_t incPleth = 0;
  if (spo2State == SPO2_NONE && bpmState == BPM_NONE)
  {
    if (nextTestCheck)
    {
      nextTestCheck = 0;
      timerToStart++;
      if (!firstTime) timerToStart = STARTDELAY + 1;
      Serial.print(".");
      ledState = (ledState == HIGH) ? LOW : HIGH;
      digitalWrite(LED_STATUS, ledState);
    }

    if (timerToStart > STARTDELAY)
    {
      timerToStart = 0;
      startTest = 1;
      ledState = LOW;
      digitalWrite(LED_STATUS, ledState);
    }
  }
  if ((WiFi.status() == WL_CONNECTED))
    //                if (!digitalRead(button1.PIN))
  {
#ifdef OTA
    httpServer.handleClient();
    // Serial.print(".");
#endif
    if (gotGatewayIP && gotGatewayPort && onceStart == 0)
    {
      onceStart = 1;
    }
    // digitalWrite(LED_STATUS, LOW);
  }
  else
  {
    // digitalWrite(LED_STATUS, HIGH);

    // WiFi.disconnect();
    // WiFi.reconnect();
    // delay(5000);
    //  connectMultiWiFi();
  }
  //  if (adcRead)
  //  {
  //    adcRead = 0;
  //    if (WiFi.status() != WL_CONNECTED)
  //    {
  //      battValue = GetBattValue();
  //    }
  //  }

  if (displayError || displayMeasurement)
  {
    digitalWrite(LED_STATUS, LOW);
#ifdef SPO2EN
    doc["SPO2CycleDuration"] = cycDur;
    doc["BPCycleDuration"] = bpCycDur;
#else
    doc["SPO2CycleDuration"] = 0;
    doc["BPCycleDuration"] = bpCycDur;
#endif
    while (WiFi.status() != WL_CONNECTED)
    {

      WiFi.mode(WIFI_STA);
      WiFi.reconnect();
      delay(5000);
      retryWifiReconnect++;
      if (retryWifiReconnect > 5)
      {
        retryWifiReconnect = 0;
        break; // ESP.restart();
      }

      // digitalWrite(LED_STATUS, LOW);
    }
    if (WiFi.status() == WL_CONNECTED)
    {
      Serial.println("WiFi connected");

      epochTime = getTime();
      epochTempTime = 0;
      epochGetCount = 0;
      while (!epochTempTime)
      {
        delay(5000);
        configTime(0, 0, ntpServer);
        epochTempTime = getTime();

        epochGetCount++;
        if (epochGetCount > 3)
          break;
      }
      if (!epochTempTime)
      {
        Serial.println("Epoch Reverted!");
        setTime(epochTime, 0);
      }
      else
      {
        /* code */
        Serial.println("Epoch updated!");
        epochTime = getTime();
      }

      jsonData = "";
      // prData.remove(0);
      // epochData.remove(0);

      if (spo2ResultValues.status)
      {
        Serial.print("Error: ");
        Serial.println(spo2ResultValues.status, HEX);
        doc["SPO2Error"] = spo2ResultValues.status;
        switch (spo2ResultValues.status)
        {
          case 1: doc["SPO2ErrMsg"] = "Sensor Unplugged"; break;
          case 2: doc["SPO2ErrMsg"] = "No finger in sensor, or sensor problem"; break;
          case 3: doc["SPO2ErrMsg"] = "Searching"; break;
          case 4: doc["SPO2ErrMsg"] = "Searching too long"; break;
          case 5: doc["SPO2ErrMsg"] = "Lost Pulse"; break;
          case 6: doc["SPO2ErrMsg"] = "Artifact"; break;
          default: break;
        }
#if 0
        if (spo2ResultValues.status & 0x02)
          doc["SPO2ErrMsg"] = "Sensor Unplugged";
        else if (spo2ResultValues.status & 0x04)
          doc["SPO2ErrMsg"] = "No finger in sensor, or sensor problem";
        else if (spo2ResultValues.status & 0x08)
          doc["SPO2ErrMsg"] = "Searching";
        else if (spo2ResultValues.status & 0x10)
          doc["SPO2ErrMsg"] = "Searching too long";
        else if (spo2ResultValues.status & 0x20)
          doc["SPO2ErrMsg"] = "Lost Pulse";
        else if (spo2ResultValues.status & 0x40)
          doc["SPO2ErrMsg"] = "Artifact";
#endif
        prData[0] = 255;
        spo2Data[0] = 127;
      }
      else
      {
        Serial.print("Spo2: ");
        Serial.println(spo2ResultValues.spo2Val);
        Serial.print("Pulse Rate: ");
        Serial.println(spo2ResultValues.hrVal);
        doc["SPO2Error"] = 0;
        doc["SPO2ErrMsg"] = "Valid Measuremnet";
        prData[0] = spo2ResultValues.hrVal;
        spo2Data[0] = spo2ResultValues.spo2Val;

        for (incPleth = 0; incPleth < plethCnt; incPleth++)
        {
#ifdef MULTISPLIT
          if (incPleth < 60)
            plethData01[incPleth] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 120)
            plethData02[incPleth - 60] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 180)
            plethData03[incPleth - 120] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 240)
            plethData04[incPleth - 180] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 300)
            plethData05[incPleth - 240] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 360)
            plethData06[incPleth - 300] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 420)
            plethData07[incPleth - 360] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 480)
            plethData08[incPleth - 420] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 540)
            plethData09[incPleth - 480] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 600)
            plethData10[incPleth - 540] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 660)
            plethData11[incPleth - 600] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 720)
            plethData12[incPleth - 660] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 780)
            plethData13[incPleth - 720] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 840)
            plethData14[incPleth - 780] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 900)
            plethData15[incPleth - 840] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 960)
            plethData16[incPleth - 900] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1020)
            plethData17[incPleth - 960] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1080)
            plethData18[incPleth - 1020] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1140)
            plethData19[incPleth - 1080] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1200)
            plethData20[incPleth - 1140] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1260)
            plethData21[incPleth - 1200] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1320)
            plethData22[incPleth - 1260] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1380)
            plethData23[incPleth - 1320] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1440)
            plethData24[incPleth - 1380] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1500)
            plethData25[incPleth - 1440] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1560)
            plethData26[incPleth - 1500] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1620)
            plethData27[incPleth - 1560] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1680)
            plethData28[incPleth - 1620] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1740)
            plethData29[incPleth - 1680] = spo2ResultValues.plethData[incPleth];
          else if (incPleth < 1800)
            plethData30[incPleth - 1740] = spo2ResultValues.plethData[incPleth];
#else
          plethData01[incPleth] = spo2ResultValues.plethData[incPleth];
#endif
        }

        doc["PlethCnt"] = plethData01.size();
      }
      if (displayError)
      {

        // prData[0] = 255;
        doc["BPSystolic"] = 404;
        doc["BPDiastolic"] = bpResultValues.errCode;
        if (battValue < 5)
          doc["BPErrMsg"] = "Battery Low";
        else
          switch (bpResultValues.errCode)
          {
            case 2: doc["BPErrMsg"] = "Artifact/Erractic oscillometric signal"; break;
            case 3: doc["BPErrMsg"] = "Out of range BP value"; break;
            case 4: doc["BPErrMsg"] = "Exceeded  measurement time limit"; break;
            case 10: doc["BPErrMsg"] = "BP Module Error"; break;
            case 85: doc["BPErrMsg"] = "Pneumatic blockage"; break;
            case 86: doc["BPErrMsg"] = "BP Reading terminated by user"; break;
            case 87: doc["BPErrMsg"] = "Inflate time out, Air leak or loose cuff"; break;
            case 88: doc["BPErrMsg"] = "Safety Timeout"; break;
            case 89: doc["BPErrMsg"] = "Cuff overpressure"; break;
            case 90: doc["BPErrMsg"] = "Power supply out of range or other hardware problem"; break;
            case 91: doc["BPErrMsg"] = "Protocol error"; break;
            case 92: doc["BPErrMsg"] = "MOSFET failure detection"; break;
            case 97: doc["BPErrMsg"] = "Transducer out of range"; break;
            case 99: doc["BPErrMsg"] = "EEPROM calibration data failure"; break;
            case 200: doc["BPErrMsg"] = "Communication Error"; break;
              break;


          }

        displayError = 0;
      }
      if (displayMeasurement && bpResultValues.sysVal == 0)
      {

        doc["BPSystolic"] = 404;
        doc["BPDiastolic"] = 3; // bpResultValues.errCode;
        if (battValue < 10)
          doc["BPErrMsg"] = "Battery Low";
        else
          doc["BPErrMsg"] = "Out of range BP value";
        displayMeasurement = 0;
      }
      else if (displayMeasurement)
      {
        doc["BPSystolic"] = bpResultValues.sysVal;
        doc["BPDiastolic"] = bpResultValues.diaVal;
        if (battValue < 10)
          doc["BPErrMsg"] = "Battery Low";
        else
          doc["BPErrMsg"] = "Valid Measuremnet";

#ifndef SPO2EN
        prData[0] = bpResultValues.prVal;
        doc["SPO2Error"] = 0;
#endif
        displayMeasurement = 0;
      }
      epochData[0] = epochTime;
      doc["BLEDeviceBatteryInfo"] = battValue;
      serializeJson(doc, jsonData);
      //    Serial.println(jsonData);
      //      Serial.print("connecting to ");
      //    Serial.println(gateway);
      // WiFiClient client;
      HttpSendJson();
      // WiFi.disconnect();
      // WiFi.mode(WIFI_OFF);
    }
  }

  // If Timer has fired
  if (xSemaphoreTake(timerSemaphore, 0) == pdTRUE)
  {
    uint32_t isrCount = 0, isrTime = 0;
    // Read the interrupt count and time
    portENTER_CRITICAL(&timerMux);
    isrCount = isrCounter;
    isrTime = lastIsrAt;
    portEXIT_CRITICAL(&timerMux);
    // Print it
    getPressureEn = 1;
    nextTestCheck = 1;
    adcRead = 1;
  }

  switch (spo2State)
  {
    case SPO2_NONE:
      if (bpmState == BPM_NONE)
        if (startTest)
        {
          startTest = 0;
          if (onceStart)
          {
            digitalWrite(LED_STATUS, LOW);
#ifdef SPO2EN
            spo2State = SPO2_MEASUREMENT_START;
            plethCnt = 0;
#else
            spo2ResultValues.hrVal = 255;
            spo2ResultValues.spo2Val = 127;
            spo2ResultValues.status = 0;
            spo2State = SPO2_MEASUREMENT_COMPLETE;
#endif
            // if (WiFi.status() == WL_CONNECTED)
            if (firstTime)
            {
              firstTime = 0;
              DisableWiFi();
            }
          }
        }
      break;
    case SPO2_MEASUREMENT_START:
      // if(spo2RecvdO)
      {
        delay(100);
        timerToStart = 0;
        spo2ResultValues.hrVal = 255;
        spo2ResultValues.spo2Val = 127;
        spo2State = SPO2_MEASUREMENT_ONGOING;
        // // Use 1st timer of 4 (counted from zero).
        // // Set 80 divider for prescaler (see ESP32 Technical Reference Manual for more
        // // info).
        // timer = timerBegin(0, 80, true);

        // // Attach onTimer function to our timer.
        // timerAttachInterrupt(timer, &onTimer, true);

        // // Set alarm to call onTimer function every second (value in microseconds).
        // // Repeat the alarm (third parameter)
        // timerAlarmWrite(timer, 1000000, true);
        // // Start an alarm
        // timerAlarmEnable(timer);
        StartSPO2();
        Serial.println("Processed SPO2 Start Command");
        spo2TimeOutCnt = 0;
        spo2RecvdO = 0;
        spo2RecvdCnt = 0;
        spo2RecvdK = 0;
      }
      // else
      // {
      //   delay(100);
      //   StartSPO2();
      // }
      break;
    case SPO2_MEASUREMENT_ONGOING /* constant-expression */:
      /* code */
      if (!digitalRead(button1.PIN))
      {
        delay(100);
        if (!digitalRead(button1.PIN))
        {
          StopSPO2();
          spo2AbortIssued = 1;
          // tft.drawString("ABORT", 120, INTYCOORD, GFXFF);
          button1.pressed = false;
        }
      }
      if (spo2AbortIssued == 1)
      {

        spo2AbortIssued = 0;
        spo2AbortClosure = 1;
      }
      if (spo2PacketRecvd)
      {
        spo2RecvdCnt++;
        spo2PacketRecvd = 0;
      }
      if (spo2RecvdCnt > SPO2CAPTURECNT)
      {
        spo2RecvdK = 1;
      }
      if (spo2RecvdK)
      {
        if (!spo2AbortClosure)
          GetSPO2Reading();
        else
        {

          spo2State = SPO2_MEASUREMENT_COMPLETE;
        }

        spo2RecvdK = 0;
      }
      if (spo2AbortClosure)
      {
        spo2State = SPO2_MEASUREMENT_COMPLETE;
      }
      if (spo2MeasEndDetect)
      {
        spo2MeasEndDetect = 0;
        spo2State = SPO2_MEASUREMENT_COMPLETE;
      }
      if (getPressureEn)
      {
        getPressureEn = 0;
        spo2TimeOutCnt++;
        // Serial.println(spo2TimeOutCnt);
      }
      if (spo2TimeOutCnt > SPO2TIMEOUTDURATION)
      {
        spo2TimeOutCnt = 0;
        spo2State = SPO2_MEASUREMENT_COMPLETE;
        spo2AbortClosure = 1;
      }

      break;

    case SPO2_MEASUREMENT_COMPLETE /* constant-expression */:
      /* code */
#ifdef SPO2EN
      if (spo2AbortClosure)
      {
        spo2AbortClosure = 0;
        Serial.println("SpO2 Aborted!");
      }
#endif
      spo2State = SPO2_NONE;
      handOverFromSpo2 = 1;
#ifdef SPO2EN
      StopSPO2();
      Serial.print("Spo2: ");
      Serial.println(spo2ResultValues.spo2Val);
      Serial.print("Pulse Rate: ");
      Serial.println(spo2ResultValues.hrVal);
      Serial.println("SPO2 Complete");
#endif
      break;
    default:
      break;
  }

  switch (bpmState)
  {
    case BPM_NONE /* constant-expression */:
      if (handOverFromSpo2) // Start BP once SPO2 Test is complete
      {
        handOverFromSpo2 = 0;
        if (performBpTest)
        {
          performBpTest = 0;
          delay(100);
          StartBP();
          bpmState = BPM_MEASUREMENT_START;
        }
        else
        {

          bpResultValues.sysVal = 404;
          bpResultValues.diaVal = 0;
          bpResultValues.mapVal = 0;
          bpResultValues.prVal = 0;
          bpResultValues.bpStatus = 0;
          bpResultValues.errCode = 200;
          bpmState = BPM_MEASUREMENT_COMPLETE;
        }
      }
      break;
    case BPM_MEASUREMENT_START /* constant-expression */:
      /* code */
      // if (recvdO)
      {
        delay(100);
        bpResultValues.sysVal = 0;
        bpResultValues.diaVal = 0;
        bpResultValues.mapVal = 0;
        bpResultValues.prVal = 0;
        bpResultValues.bpStatus = 0;
        bpResultValues.errCode = 10;
        displayPressure = 0;
        inflationStarted = 0;
        timerToStart = 0;
        bpmTimeOutCnt = 0;
        getReadingTimeOut = 0;
        getReadingFlag = 0;
        bpmState = BPM_MEASUREMENT_ONGOING;
        abortIssued = 0;
        abortClosure = 0;
        measEndDetect = 0;
        gotPressure = 0;
        Serial.println("Processed BP Start Command");
        recvdO = 0;
        recvdK = 0;
        // Use 1st timer of 4 (counted from zero).
        // Set 80 divider for prescaler (see ESP32 Technical Reference Manual for more
        // info).
        //      timer = timerBegin(0, 80, true);
        //
        //      // Attach onTimer function to our timer.
        //      timerAttachInterrupt(timer, &onTimer, true);
        //
        //      // Set alarm to call onTimer function every second (value in microseconds).
        //      // Repeat the alarm (third parameter)
        //      timerAlarmWrite(timer, 1000000, true);
        //      // Start an alarm
        //      timerAlarmEnable(timer);
      }
      break;
    case BPM_MEASUREMENT_ONGOING /* constant-expression */:
      /* code */
      if (!digitalRead(button1.PIN))
      {
        delay(100);
        if (!digitalRead(button1.PIN))
        {
          StopBP();
          abortIssued = 1;
          Serial.println("Abort Issued!");
          // tft.drawString("ABORT", 120, INTYCOORD, GFXFF);
          button1.pressed = false;
        }
      }
      if (abortIssued == 1 && recvdA)
      {

        abortIssued = 0;
        abortClosure = 1;
        Serial.println("Abort Acknowledged!");
      }
      if (recvdK)
      {
        if (!abortClosure)
          GetReading();
        else
        {

          bpmState = BPM_MEASUREMENT_COMPLETE;
        }

        recvdK = 0;
      }
      if (measEndDetect)
      {
        measEndDetect = 0;
        bpmState = BPM_MEASUREMENT_COMPLETE;
      }

      if (getPressureEn)
      {
        getPressureEn = 0;
        // GetPressure();
        // readPressure = 1;
        bpmTimeOutCnt++;
        if (getReadingFlag)
        {
          getReadingTimeOut++;
          Serial.print("Reading TimeOut Cnt: ");
          Serial.println(getReadingTimeOut);
          GetReading();
        }
        else
        {
          getReadingTimeOut = 0;
        }
      }
      if (getReadingTimeOut > BPMPINGTIMEOUTDURATION)
      {
        getReadingTimeOut = 0;
        bpmState = BPM_MEASUREMENT_COMPLETE;
        abortClosure = 1;
        Serial.println("No Reading!");
      }
      if (bpmTimeOutCnt > BPMTIMEOUTDURATION)
      {
        bpmTimeOutCnt = 0;
        //        bpmState = BPM_MEASUREMENT_COMPLETE;
        //        abortClosure = 1;

        GetReading();
      }
      if (gotPressure)
      {
        displayPressure = 1;
        gotPressure = 0;
        // Serial.print("Pressure: ");
        // Serial.println(pressureVal);
        if (pressureVal > 30)
        {
          inflationStarted = 1;
        }
        if (pressureVal < 15 && inflationStarted == 1)
        {
          GetReading();
          inflationStarted = 0;
        }
      }

      break;
    case BPM_MEASUREMENT_COMPLETE /* constant-expression */:
      /* code */
      displayPressure = 0;
      if (abortClosure)
      {
        abortClosure = 0;
        Serial.println("Aborted!");
        displayError = 1;
      }
      else
      {
        switch (bpResultValues.errCode)
        {
          case 0 /* constant-expression */:
            /* code */
            displayMeasurement = 1;
            break;
          case 1 /* constant-expression */:
            /* code */

            SetInflationHigh();
          default:
            displayError = 1;
            break;
        }
      }
      //    if (timer)
      //    {
      //      // Stop and free timer
      //      timerEnd(timer);
      //      timer = NULL;
      //    }
      bpmState = BPM_NONE;
      bpAdultState = "off";
      Serial.println(bpAdultState);
      bpPediatricState = "off";
      break;
    default:
      break;
  }
  RecvData();

  SPO2RecvData();
}
char rev[5];
void Parse(unsigned char a)
{
  static int i = 1000;
  int address;

  static unsigned char inp_arr[4];
  int j;
  static unsigned int perf;
  static int ncnt = 1000;
  uint8_t o2r, o2r_timer, rgain, igain, pi, signal, gbeep;
  // catch syncro bit
  if (a & 0x80)
    i = 0;
  // store data into temporary input array
  if (i < 4)
    inp_arr[i++] = a;
  // collected 4 bytes?
  if (i == 4)
  {
    // decode and display data
    // software revision or normal data?
    if (inp_arr[0] & 0x40)
    {
      // display software revision
      rev[0] = inp_arr[1];
      rev[1] = '.';
      rev[2] = inp_arr[2];
      rev[3] = inp_arr[3];
      rev[4] = 0;
    }
    else
    {
      // normal data
      // pulse/beep indicator
      if (inp_arr[0] & 1)
        gbeep = true;
      // slow data address
      address = inp_arr[0] & 0xe;
      // // pleth
      // DrawFirstGraph((int)inp_arr[1]);
      spo2ResultValues.plethData[plethCnt++] = inp_arr[1];
      // // bargraph
      // bargraph = inp_arr[2] & 0xf;
      // slow data
      switch (address)
      {
        case 0: /* SpO2 */
          spo2ResultValues.spo2Val = inp_arr[3];
          spo2PacketRecvd = 1; // Assuming spo2 value is updated once every second
          break;
        case 2: /* Rate */
          spo2ResultValues.hrVal = inp_arr[3];
          if (inp_arr[2] & 0x40)
            spo2ResultValues.hrVal |= 0x80;
          break;
        case 4: /* Signal level */
          signal = inp_arr[3];
          break;
        case 6: /* Flags */
          spo2ResultValues.status = inp_arr[3];
          break;
        case 8: /* Instantaneous SpO2 */
          if (inp_arr[3])
          {
            o2r = inp_arr[3];
            o2r_timer = 10;
          }
          break;
        case 10: /* rgain */
          rgain = inp_arr[3];
          break;
        case 12: /* igain */
          igain = inp_arr[3];
          break;
        case 14: // PI
          switch (inp_arr[3] & 0x30)
          {
            case 0x00:
              perf = inp_arr[3] & 0xf;
              ncnt++;
              break;
            case 0x10:
              perf |= ((inp_arr[3] & 0xf) << 4);
              ncnt++;
              break;
            case 0x20:
              perf |= ((inp_arr[3] & 0xf) << 8);
              ncnt++;
              break;
            case 0x30:
              perf |= ((inp_arr[3] & 0xf) << 12);
              // all the nibbles received?
              if (ncnt == 3)
                spo2ResultValues.pi = perf;
              ncnt = 0;
              break;
          }
          break;
        default:
          break;
      }
    }
    // wait for the next sync
    i = 1000;
  }
}
void SPO2RecvData()
{

  if (SPO2_UART.available() > 0)
  {
    spo2RecvByte = SPO2_UART.read();
    Parse(spo2RecvByte);
  }
}

void GetSPO2Reading(void)
{
  Serial.print("Revision: "); Serial.println(rev);
  spo2MeasEndDetect = 1;
}
void StartSPO2(void)
{
  ResetSPO2Module();
}
void StopSPO2()
{
  digitalWrite(RESETSPO2, LOW);
  delay(500);
}

void ResetSPO2Module()
{
  digitalWrite(RESETSPO2, LOW);
  delay(2000);
  digitalWrite(RESETSPO2, HIGH);
  delay(1000);
}
uint8_t packetLength = 0;
void SetInflation()
{
  uint8_t setInflateCommand[5] = {HOST_START_BYTE, INFLATE_COMM, INFLATE_DATA0, INFLATE_DATA1, INFLATE_CHKSUM};
  SendCommand(setInflateCommand, 5);
  while (!recvdO || !recvdK)
  {

    RecvData();
  }
  recvdO = 0;
  recvdK = 0;
}

void SetInflationHigh()
{
  uint8_t setInflateCommand[5] = {HOST_START_BYTE, INFLATE_COMM, INFLATE_DATA0, INFLATE_DATA1, INFLATE_CHKSUM};
  uint8_t setPaedInflateCommand[5] = {HOST_START_BYTE, PAED_INFLATE_COMM, PAED_INFLATE_DATA0, PAED_INFLATE_DATA1, PAED_INFLATE_CHKSUM};
  if (measureMode == ADULT)
    SendCommand(setInflateCommand, 5);
  else
    SendCommand(setPaedInflateCommand, 5);
  while (!recvdO || !recvdK)
  {

    RecvData();
  }
  recvdO = 0;
  recvdK = 0;
}

void ResetBPModule()
{
  uint32_t timeOut = 1000;
  StopBP();
  while ((!recvdO || !recvdK) && timeOut--)
  {

    RecvData();
    delay(1);
  }
  recvdO = 0;
  recvdK = 0;
}

void RecvData()
{

  if (BPM_UART.available() > 0)
  {
    recvByte = BPM_UART.read();
    // if (recvByte != 0x00 && recvByte != 0xFF)
    //  Serial.println(recvByte,HEX);
    if (recvByte == MOD_START_BYTE && !startByteRecvd)
    {
      startByteRecvd = 1;
      incRecv = 0;

      packetLength = 0;
    }
    // Serial.println(startByteRecvd,DEC);
    if (startByteRecvd)
    {
      modRespPacket[incRecv] = recvByte;

      if (incRecv == 1)
      {
        packetLength = modRespPacket[incRecv];
      }
      incRecv++;
      // Serial.println(incRecv,DEC);
      // Serial.println(packetLength,DEC);
    }
  }
  if (packetLength < MAXPACKETLEN && packetLength == incRecv && startByteRecvd)
  {
    if (!ChkSumCalc(modRespPacket))
    {
      if (modRespPacket[1] == MOD_START_RESP_PACKET_BYTE && modRespPacket[2] == MOD_PACKET_START_RESP_DATA_O)
        recvdO = 1;
      if (modRespPacket[1] == MOD_START_RESP_PACKET_BYTE && modRespPacket[2] == MOD_PACKET_COMP_RESP_DATA_K)
        recvdK = 1;
      if (modRespPacket[1] == MOD_START_RESP_PACKET_BYTE && modRespPacket[2] == MOD_ABORT_RESP_DATA_A)
        recvdA = 1;
      if (modRespPacket[1] == MOD_RESP_BP_PACKET_BYTES)
      {
        bpResultValues.bpStatus = modRespPacket[7];
        bpResultValues.sysVal = (uint16_t)(modRespPacket[3] << 8) + (uint16_t)(modRespPacket[2]);
        bpResultValues.diaVal = (uint16_t)(modRespPacket[5] << 8) + (uint16_t)(modRespPacket[4]);
        bpResultValues.prVal = (uint16_t)(modRespPacket[17] << 8) + (uint16_t)(modRespPacket[16]);
        bpResultValues.mapVal = (uint16_t)(modRespPacket[19] << 8) + (uint16_t)(modRespPacket[18]);
        bpResultValues.errCode = modRespPacket[20];
        measEndDetect = 1;
        getReadingFlag = 0;
      }
      if (modRespPacket[1] == MOD_RESP_CUFF_PRESSURE_PACKET_BYTE)
      {
        if (readPressure)
        {
          pressureVal = (uint16_t)(modRespPacket[3] << 8) + (uint16_t)(modRespPacket[2]);
          gotPressure = 1;
          readPressure = 0;
        }
      }
    }
    incRecv = 0;
    startByteRecvd = 0;
    packetLength = 0;
  }
  else if (packetLength > MAXPACKETLEN && packetLength < 255)
  {
    incRecv = 0;
    startByteRecvd = 0;
    packetLength = 0;
  }
}
void StartBP(void)
{
  uint8_t i = 0;
  uint8_t startBPCommand[3] = {HOST_START_BYTE, START_BP, START_BP_CHECKSUM};
  uint8_t startPaedBPCommand[3] = {HOST_START_BYTE, START_PAED_BP, START_PAED_BP_CHECKSUM};
  if (measureMode == ADULT)
    SendCommand(startBPCommand, 3);
  else
    SendCommand(startPaedBPCommand, 3);
}

void GetPressure(void)
{
  uint8_t GetPressureCommand[5] = {HOST_START_BYTE, GET_CUFF_PRESSURE_COMMAND, GET_CUFF_PRESSURE_DATA0, GET_CUFF_PRESSURE_DATA1, GET_CUFF_PRESSURE_CHKSUM};
  SendCommand(GetPressureCommand, 5);
}

void GetReading(void)
{
  uint8_t GetBPDataCommand[5] = {HOST_START_BYTE, GET_BP_COMMAND, GET_BP_DATA0, GET_BP_DATA1, GET_BP_CHKSUM};
  getReadingFlag = 1;
  SendCommand(GetBPDataCommand, 5);
}

void StopBP(void)
{
  uint8_t AbortBPCommand[5] = {HOST_START_BYTE, ABORT_BP_COMMAND, ABORT_BP_DATA0, ABORT_BP_DATA1, ABORT_BP_CHKSUM};
  SendCommand(AbortBPCommand, 5);
}
void SendCommand(uint8_t *suntechCommand, uint16_t length)
{
  for (int i = 0; i < length; i++)
    BPM_UART.write(suntechCommand[i]);
}

uint8_t ChkSumCalc(uint8_t *suntechRecvData)
{
  uint8_t chkSumVal = 0;
  for (int i = 0; i < suntechRecvData[1]; i++)
  {
    chkSumVal += suntechRecvData[i];
  }
  // Serial.println(chkSumVal);
  return chkSumVal;
}
void sendJsonToNexus() {
  configPrefs.begin("niso_cfg", true);
  // Get the URL saved from the "Nexus API URL" box in HTML
  String nexusUrl = configPrefs.getString("nexusUrl", ""); 
  configPrefs.end();

  if (nexusUrl.length() < 5) {
    Serial.println("❌ Nexus Error: URL is empty! Please check config page.");
    return;
  }

  HTTPClient http;
  http.begin(nexusUrl);
  http.addHeader("Content-Type", "application/json");

  int httpCode = http.POST(jsonData);

  if (httpCode > 0) {
    Serial.printf("[Nexus] SUCCESS! Code: %d\n", httpCode);
    Serial.println(http.getString());
  } else {
    Serial.printf("[Nexus] FAILED! Error: %s\n", http.errorToString(httpCode).c_str());
  }
  http.end();
}
