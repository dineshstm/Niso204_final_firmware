#ifndef USERDEFS
#define USERDEFS
#define SPO2EN
#define I005 0
#if I005
#define DEV 1
#if DEV
#define HOMEURL "https://dev-gateway.lifesigns.us/api/v1/public/external-device/niso/data"
#else
//#define HOMEURL " https://qa-api-gw.lifesigns.us/api/v1/public/external-device/niso/data"
#define HOMEURL "https://qa-testing-api-gw.lifesigns.us/api/v1/public/external-device/niso/data"
#endif
#endif
#define DEVNAME "NISO204"
#define DEVNAMENIBP "NISO204-NIBP"
#define DBG Serial
#define ESP32_4M
#ifdef ESP32_4M
#define V2
#ifdef V2
#define BPM_UART Serial1
#define SPO2_UART Serial2
#else
#define BPM_UART Serial2 //wrong wiring to revert to Serial 1 for new board
#define SPO2_UART Serial1//wrong wiring to revert to Serial 2 for new board
#endif
#define LED_STATUS 13
#define LED_BATTLOW 27
#define RESETSPO2 26
#define RESETBPM 25
#define MAINBUTTON 4
#define BATT_ADC 36 //ADC1_CHANNEL_0
#else
#define BPM_UART Serial1
#define SPO2_UART Serial1
#define MAINBUTTON 3
#define LEDORANGE 0
#endif
#ifdef V2
#define BPM_RX_UC_TX 21 //prev 18 //wrong wiring to revert to 21 for new board
#define BPM_TX_UC_RX 22 //prev 19 //wrong wiring to revert to 22 for new board
#define SPO2_RX_UC_TX 16 //wrong wiring to revert to 16 for new board
#define SPO2_TX_UC_RX 17 //wrong wiring to revert to 17 for new board
#else
#define BPM_RX_UC_TX 16 //prev 18 //wrong wiring to revert to 21 for new board
#define BPM_TX_UC_RX 17 //prev 19 //wrong wiring to revert to 22 for new board
#define SPO2_RX_UC_TX 21 //wrong wiring to revert to 16 for new board
#define SPO2_TX_UC_RX 22 //wrong wiring to revert to 17 for new board
#endif
#define POWER_ON 14
#define POWEROFF_TIME 5
#define RESIDUAL_WAIT 2
#define POWERON_TIME 1
#define MAXPACKETLEN 30

#define EEPROM_SIZE 100
#define EEPROM_SIZE2 150
#define CYCLE_DURATION 1440
#define MAX_REPETITION_DURATION 1500
#define MAXRETRIES 3
#define STARTDELAY 60
#define uS_TO_S_FACTOR 1000000ULL /* Conversion factor for micro seconds to seconds */
#define TIME_TO_SLEEP 60       /* Time ESP32 will go to sleep (in seconds) */

#define BATT_100 2680
#define BATT_0 2040
#define BATT_RANGE (BATT_100-BATT_0)

#define SPO2_START_BYTE 0x80
#define HRMASK_HIGH 0x03

#define SPO2TIMEOUTDURATION 180
#define BPMTIMEOUTDURATION 180
#define BPMPINGTIMEOUTDURATION 3

#define SPO2CAPTURECNT 225 // 30s: 225, 32s: 240

#define LOWSYS 75
#define HIGHSYS 200
#define LOWDIA 35
#define HIGHDIA 150
#define MINSYSDIADIFF 20
#define SYSDIFF 10
#define DIADIFF 10


#define DEFAULT_WIFI_SSID "LSPL20"
#define DEFAULT_WIFI_PASSWD "LspL@#20"
#define DEFAULT_GATEWAY "10.45.245.10"
#define DEFAULT_PORT "8084"
#define DEFAULT_SPO2_CYCLEDURAIOTN "13"
#define DEFAULT_BPM_CYCLEDURATION "52"

#define AP_SSID_PREFIX "LS_NISO_"
#define AP_PASSWORD "Lifesigns@2025"

#define PLETH

#define HOME_NW

#define UDP_SEND_
#define WIFI_PARA_

#define WIFI_MULTI_1ST_CONNECT_WAITING_MS 800L
#define WIFI_MULTI_CONNECT_WAITING_MS 500L

typedef enum
{
  BPM_NONE,
  BPM_MEASUREMENT_START,
  BPM_MEASUREMENT_ONGOING,
  BPM_MEASUREMENT_COMPLETE
} BPM_MEASUREMENT_STATE;

typedef enum
{
  SPO2_NONE,
  SPO2_MEASUREMENT_START,
  SPO2_MEASUREMENT_ONGOING,
  SPO2_MEASUREMENT_COMPLETE
} SPO2_MEASUREMENT_STATE;
typedef enum
{
  NONE,
  ADULT,      // Measure ADULT BP
  PAEDIATRIC, // Measure Paediatric BP
  NEONATAL    // Measure Neonatal BP
} BPM_MEASUREMENT_MODE;

typedef struct
{
  uint16_t sysVal;
  uint16_t diaVal;
  uint16_t mapVal;
  uint16_t prVal;
  uint8_t bpStatus;
  uint8_t errCode;
} BP_RESULTS_STRUCT;
typedef struct
{
  uint8_t hrVal;
  uint8_t spo2Val;
  uint16_t pi;
  uint8_t status;
  uint8_t plethData[2000];
} SPO2_RESULTS_STRUCT;

#define NUMBER_OF_SAMPLES 5
typedef struct
{
  uint32_t sum;
  uint16_t InputBuffer[NUMBER_OF_SAMPLES];
  uint8_t ActualIndex;
  uint16_t ValueThatGoesOut;
  uint16_t ValueThatGoesIn;
  uint16_t Result;
} MovingAverage_uint16_t;

typedef enum
{
  BPM_ERROR_OK,
  BPM_ERROR_NOT_ENOUGH_INFLATING_PRESSURE,
  BPM_ERROR_HIGH_PRESSURE,
  BPM_ERROR_SENSOR_NOK,
  BPM_ERROR_SYSTOLIC_NOT_FOUND,
  BPM_ERROR_DIASTOLIC_NOT_FOUND,
  BPM_ERROR_PATIENT_MOVED_ARM,
  BPM_ERROR_AIR_LEAKAGE,
  BPM_ERROR_NOT_FOUND,

  BPM_ERROR_ARRAY_IS_FULL
} Bpm_ErrorCodes_e;

#endif // USERDEFS
