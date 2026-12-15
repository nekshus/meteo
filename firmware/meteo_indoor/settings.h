// ============================================================================
//  settings.h - усі налаштування користувача, зберігаються у flash
// ============================================================================
#pragma once

struct Settings {
  // будильник
  int alarmOn;          // 0 / 1
  int alarmHour;        // 0..23
  int alarmMinute;      // 0..59
  int alarmDays;        // 0 = щодня, 1 = Пн-Пт, 2 = Сб-Нд
  int alarmMelody;      // 0..2 (див. audio.cpp)
  int volume;           // 0..100 %
  int snoozeMin;        // хвилин відкладення
  // таймери
  int outdoorSec;       // як часто вимірює зовнішній блок, с
  int forecastMin;      // як часто оновлювати прогноз, хв
  int ntpHours;         // як часто синхронізувати час, год
  // відображення
  int fahrenheit;       // 0 = °C, 1 = °F
  int mmHg;             // 0 = гПа, 1 = мм рт.ст.
  int clock12;          // 0 = 24 год, 1 = 12 год
  // Wi-Fi
  char wifiName[33];
  char wifiPass[65];
};

extern Settings settings;

void settingsLoad();    // прочитати з flash (або взяти значення за замовчуванням)
void settingsSave();    // записати у flash
