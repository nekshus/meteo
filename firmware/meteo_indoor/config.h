// ============================================================================
//  config.h - усі піни та значення за замовчуванням в одному місці
// ============================================================================
#pragma once

#define FW_VERSION      "1.0"

// --- Дисплей ST7796S 480x320 (SPI) ---------------------------------------
#define PIN_LCD_SCK     18
#define PIN_LCD_MOSI    19
#define PIN_LCD_MISO    5
#define PIN_LCD_CS      23
#define PIN_LCD_DC      21      // на модулі підписаний "RS"
#define PIN_LCD_RST     22
#define LCD_SPI_HZ      20000000

// --- Джойстик і кнопки ------------------------------------------------------
#define PIN_JOY_X       39      // аналоговий вхід (АЦП1)
#define PIN_JOY_Y       36      // аналоговий вхід (АЦП1)
#define PIN_JOY_PWR     13      // живлення джойстика (вихід, завжди HIGH)
#define PIN_S1          0       // верхня кнопка: будильник
#define PIN_S2          2       // передня верхня: OK
#define PIN_S3          15      // передня нижня: назад (утримати 1 с - головний екран)

// --- Звук: підсилювач MAX98357A (I2S) --------------------------------------
#define PIN_I2S_BCLK    27
#define PIN_I2S_LRC     14
#define PIN_I2S_DOUT    26
#define PIN_AMP_SD      33      // HIGH = підсилювач увімкнений

// --- Мережа ------------------------------------------------------------------
#define SETUP_AP_NAME   "meteo-setup"     // мережа станції для налаштування Wi-Fi
#define SETUP_AP_PASS   "meteo1234"       // мінімум 8 символів
#define ESPNOW_CHANNEL  1                 // канал, коли домашнього Wi-Fi немає
#define TZ_INFO         "EET-2EEST,M3.5.0/3,M10.5.0/4"   // Київ, з літнім часом
#define NTP_SERVER      "pool.ntp.org"

// --- Місце станції (для прогнозу і тиску на рівні моря) ---------------------
#define LATITUDE        50.45
#define LONGITUDE       30.52
#define ALTITUDE_M      170
