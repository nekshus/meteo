// ============================================================================
//  meteo_indoor.ino - внутрішній блок метеостанції (ESP32)
//
//  Файли:
//    display   - дисплей ST7796S + LVGL
//    buttons   - джойстик і кнопки S1-S3
//    home      - головний екран (зроблений у EEZ Studio, src/ui)
//    menu      - універсальний екран-список; menus - усі меню
//    link      - зв'язок із зовнішнім блоком (ESP-NOW)
//    ino_network - Wi-Fi, точний час, сторінка налаштування
//    forecast  - прогноз погоди (OpenMeteo)
//    alarm     - будильник; audio - звук
//    settings  - налаштування у flash
//
//  Плата: "ESP32 Dev Module", Partition Scheme "Minimal SPIFFS (1.9MB APP with OTA)"
// ============================================================================
#include <lvgl.h>
#include "config.h"
#include "settings.h"
#include "display.h"
#include "buttons.h"
#include "home.h"
#include "menu.h"
#include "menus.h"
#include "link.h"
#include "ino_network.h"
#include "forecast.h"
#include "alarm.h"
#include "audio.h"

bool inMenu = false;            // true = показується меню, false = головний екран

// Що робити з натиснутою кнопкою
void handleButton(Button b) {
  if (alarmRinging()) {         // будильник має пріоритет
    alarmKey(b);
    return;
  }
  if (inMenu) {
    inMenu = menuKey(b);
    if (!inMenu) homeShow();
    return;
  }
  // головний екран
  if (b == BTN_OK) {
    inMenu = true;
    menuOpen(&mainMenu);
  } else if (b == BTN_ALARM) {   // S1: швидко увімкнути / вимкнути будильник
    settings.alarmOn = !settings.alarmOn;
    settingsSave();
  } else if (b == BTN_LEFT || b == BTN_RIGHT) {   // сторінки прогнозу
    homeKey(b);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nМетеостанція, внутрішній блок, v" FW_VERSION);

  settingsLoad();
  audioBegin();
  buttonsBegin();
  displayBegin();
  homeBegin();
  menuBegin();
  alarmBegin();
  homeUpdate();
  homeShow();
  lv_timer_handler();           // намалювати екран до підключення до Wi-Fi

  networkBegin();               // до 15 с, якщо мережа збережена
  linkBegin();                  // ESP-NOW після Wi-Fi
  audioTone(1000, 100);         // "запустився"
}

void loop() {
  networkLoop();
  linkLoop();

  Button b = buttonsRead();
  if (b != BTN_NONE) handleButton(b);

  alarmLoop();

  // Раз на секунду: оновити написи на екрані
  static unsigned long lastScreen = 0;
  if (millis() - lastScreen >= 1000) {
    lastScreen = millis();
    if (inMenu) menuRefresh();
    else homeUpdate();
  }

  // Прогноз: одразу після запуску, потім кожні settings.forecastMin хв
  static unsigned long lastForecast = 0;
  if (networkOnline() && (forecastRequested || millis() - lastForecast >= settings.forecastMin * 60000UL)) {
    forecastRequested = false;
    lastForecast = millis();
    if (!forecastFetch()) lastForecast -= (settings.forecastMin - 5) * 60000UL;   // помилка: ще раз через 5 хв
  }

  // Точний час: кожні settings.ntpHours год
  static unsigned long lastTimeSync = 0;
  if (millis() - lastTimeSync >= settings.ntpHours * 3600000UL) {
    lastTimeSync = millis();
    networkSyncTime();
  }

  // Команди з монітора порту: s = стан, b = біп
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 's') Serial.printf("Wi-Fi: %s, пакетів: %lu, пам'ять: %u\n",
                                networkOnline() ? "так" : "ні", outdoor.packets, ESP.getFreeHeap());
    if (c == 'b') audioTone(1000, 200);
  }

  lv_timer_handler();           // LVGL малює зміни
  delay(5);
}
