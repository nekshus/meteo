// ============================================================================
//  settings.cpp - збереження налаштувань у flash через бібліотеку Preferences
//  Вся структура зберігається одним блоком байтів під ключем "s".
// ============================================================================
#include <Arduino.h>
#include <Preferences.h>
#include "settings.h"

Settings settings;
static Preferences prefs;

// Значення за замовчуванням (перший запуск)
static void setDefaults() {
  memset(&settings, 0, sizeof(settings));
  settings.alarmOn = 0;
  settings.alarmHour = 7;
  settings.alarmMinute = 30;
  settings.alarmDays = 1;
  settings.alarmMelody = 0;
  settings.volume = 60;
  settings.snoozeMin = 5;
  settings.outdoorSec = 180;
  settings.forecastMin = 60;
  settings.ntpHours = 6;
}

void settingsLoad() {
  setDefaults();
  prefs.begin("meteo", true);   // true = лише читання
  // Читаємо, тільки якщо розмір збігається (інакше структура змінилася)
  if (prefs.getBytesLength("s") == sizeof(settings)) {
    prefs.getBytes("s", &settings, sizeof(settings));
  }
  prefs.end();
}

void settingsSave() {
  prefs.begin("meteo", false);
  prefs.putBytes("s", &settings, sizeof(settings));
  prefs.end();
}
