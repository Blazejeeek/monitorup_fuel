// MonitorUp - warstwa sprzetowa KinCony B8M: piny, muteks I2C, PCF8575, ADS1115, 24C02, DS3231
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <freertos/semphr.h>

#define FW_VERSION "0.6.6-dev"
#define FW_NUM     66              // numer wersji: rejestr Modbus 0, info chmury, znacznik w obrazie (66 = 0.6.6)
#define FW_NUM_STR "66"            // ten sam numer jako tekst (znacznik MUFWTAG1 w cloud.cpp)
// Najstarsza wersja, do ktorej chmura moze cofnac program (pierwsza z obsluga chmury Zdalio). Podnosimy ja w nowym
// firmware, gdy starsza wersja ma luke bezpieczenstwa - cofniecie ponizej przejdzie wtedy tylko lokalnie albo przez USB.
#define FW_MIN     "0.6.0"
#define CLOUD_EN   0               // 0.6.6: chmura Zdalio wylaczona w wersji produkcyjnej (decyzja 01.12.2026); 1 = modul cloud.cpp aktywny
#define FW_MIN_NUM 60
#define HW_NAME    "MonitorUp B8M"   // nazwa plytki dla uzytkownika (0.6.4; PCB: KinCony B8M)
#define HW_VERSION "1.0"           // wersja sprzetu MonitorUp na tej plytce

#include <esp_task_wdt.h>
// Reset watchdoga tylko, gdy biezace zadanie jest zapisane (w setup() przed esp_task_wdt_add() bylby blad „task not found”)
inline void wdtFeed() { if (esp_task_wdt_status(NULL) == ESP_OK) esp_task_wdt_reset(); }

// ---------------- Piny (wg dokumentacji KinCony B8M) ----------------
#define I2C_SDA 8
#define I2C_SCL 18
#define ADDR_PCF8575 0x22
#define ADDR_ADS1115 0x48
#define ADDR_DS3231  0x68
#define ADDR_OLED    0x3C
#define ADDR_EEPROM  0x50
#define ETH_CS   42
#define ETH_INT  43
#define ETH_RST  44
#define ETH_SCK  1
#define ETH_MISO 41
#define ETH_MOSI 2
#define SD_MOSI 10
#define SD_SCK  11
#define SD_MISO 12
#define SD_CS   9
#define SD_CD   5
#define PIN_BTN_DOWNLOAD 0
#define ADS_FS_V 6.144f

// Muteks I2C: wszystkie uklady na jednej magistrali, pomiar i PWM w osobnych zadaniach
extern SemaphoreHandle_t i2cMux;
struct I2CLock {
  bool ok;
  I2CLock(uint32_t ms = 200) { ok = xSemaphoreTakeRecursive(i2cMux, pdMS_TO_TICKS(ms)) == pdTRUE; }
  ~I2CLock() { if (ok) xSemaphoreGiveRecursive(i2cMux); }
};

extern uint8_t outState;     // bit = 1 -> wyjscie wlaczone
extern uint8_t diState;      // bit = 1 -> wejscie aktywne (styk zwarty)
extern bool pcfOk;

struct RtcInfo { bool ok; bool osf; float temp; };
extern RtcInfo rtcInfo;

void hwInitI2C();
bool i2cPresent(uint8_t addr);
bool pcfWrite();
void setOutputs(uint8_t mask);
bool pcfRead();
int16_t adsReadChannel(uint8_t ch, bool &ok);
bool eeReadBlock(uint8_t addr, uint8_t *buf, uint16_t len);
bool eeWriteBlock(uint8_t addr, const uint8_t *data, uint16_t len);
time_t rtcReadEpoch();           // UTC, 0 = blad
bool rtcWriteEpoch(time_t utc);
