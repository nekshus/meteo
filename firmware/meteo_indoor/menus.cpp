// ============================================================================
//  menus.cpp - усі меню станції
//
//  Кожне меню - масив рядків. Тип рядка визначає, що він робить
//  (див. menu.h). Нижче також дрібні функції для рядків-дій і рядків-
//  інформації (меню "Діагностика").
// ============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "settings.h"
#include "menus.h"
#include "audio.h"
#include "link.h"
#include "forecast.h"
#include "ino_network.h"
#include "buttons.h"

#define COUNT(array) (sizeof(array) / sizeof(array[0]))

static const char *const dayChoices[] = {"щодня", "Пн-Пт", "Сб-Нд"};
static const char *const tempChoices[] = {"°C", "°F"};
static const char *const pressChoices[] = {"гПа", "мм рт.ст."};
static const char *const clockChoices[] = {"24 год", "12 год"};

// ---------------------------------------------------------------------------
//  Дії
// ---------------------------------------------------------------------------
static void testSound() { audioMelody(settings.alarmMelody); }
static void beep() { audioTone(1000, 200); }
static void restart() { ESP.restart(); }
static void forgetWifi() { networkForget(); }

static void refreshOutdoor() {
  linkRequestMeasure();
  menuMessage("Запит надіслано: блок виконає його при наступному зв'язку");
}

static void refreshTime() {
  networkSyncTime();
  menuMessage(networkOnline() ? "Синхронізація часу..." : "Потрібен Wi-Fi");
}

static void refreshForecast() {
  forecastRequested = true;
  menuMessage(networkOnline() ? "Оновлення прогнозу..." : "Потрібен Wi-Fi");
}

// ---------------------------------------------------------------------------
//  Інформація (функція записує текст у out)
// ---------------------------------------------------------------------------
static void infoWifi(char *out) {
  if (networkOnline()) strcpy(out, settings.wifiName);
  else if (networkSetupMode()) strcpy(out, "налаштування");
  else strcpy(out, "немає");
}
static void infoIp(char *out) {
  strcpy(out, (networkOnline() ? WiFi.localIP() : WiFi.softAPIP()).toString().c_str());
}
static void infoChannel(char *out) { sprintf(out, "%d", WiFi.channel()); }
static void infoSignal(char *out) { sprintf(out, "%d дБм", networkOnline() ? WiFi.RSSI() : 0); }
static void infoSetupName(char *out) { strcpy(out, SETUP_AP_NAME); }
static void infoSetupPass(char *out) { strcpy(out, SETUP_AP_PASS); }
static void infoSetupPage(char *out) { strcpy(out, "192.168.4.1"); }

static void infoOutdoorAge(char *out) {
  if (!outdoor.have) strcpy(out, "ще не було");
  else sprintf(out, "%lu с тому", (millis() - outdoor.lastMs) / 1000);
}
static void infoOutdoorPackets(char *out) { sprintf(out, "%lu", outdoor.packets); }
static void infoOutdoorRssi(char *out) { sprintf(out, "%d дБм", outdoor.rssi); }
static void infoOutdoorBattery(char *out) { sprintf(out, "%d мВ", outdoor.batteryMv); }
static void infoOutdoorPressure(char *out) { sprintf(out, "%.1f гПа", outdoor.press); }

static void infoJoystick(char *out) { sprintf(out, "X %d  Y %d", joystickX(), joystickY()); }
static void infoButtons(char *out) {
  sprintf(out, "S1 %s  S2 %s  S3 %s", buttonDown(PIN_S1) ? "●" : "-",
          buttonDown(PIN_S2) ? "●" : "-", buttonDown(PIN_S3) ? "●" : "-");
}
static void infoMemory(char *out) { sprintf(out, "%u КБ вільно", ESP.getFreeHeap() / 1024); }
static void infoUptime(char *out) {
  unsigned long s = millis() / 1000;
  sprintf(out, "%lu год %lu хв", s / 3600, s / 60 % 60);
}
static void infoForecastAge(char *out) {
  if (!forecast.have) strcpy(out, "ще не було");
  else sprintf(out, "%lu хв тому", (millis() - forecast.timeMs) / 60000);
}
static void infoVersion(char *out) { strcpy(out, FW_VERSION); }

// ---------------------------------------------------------------------------
//  Меню
// ---------------------------------------------------------------------------
static Row alarmRows[] = {
  rowOnOff("Увімкнено", &settings.alarmOn),
  rowNumber("Година", &settings.alarmHour, 0, 23, 1, ""),
  rowNumber("Хвилини", &settings.alarmMinute, 0, 59, 1, ""),
  rowChoice("Дні", &settings.alarmDays, dayChoices, 3),
  rowChoice("Мелодія", &settings.alarmMelody, melodyNames, MELODY_COUNT),
  rowNumber("Гучність", &settings.volume, 0, 100, 10, " %"),
  rowNumber("Відкласти на", &settings.snoozeMin, 1, 30, 1, " хв"),
  rowAction("Перевірити звук", testSound),
};
static Menu alarmMenu = {"Будильник", alarmRows, COUNT(alarmRows)};

static Row timerRows[] = {
  rowNumber("Зовнішній блок", &settings.outdoorSec, 60, 1800, 60, " с"),
  rowNumber("Прогноз", &settings.forecastMin, 15, 240, 15, " хв"),
  rowNumber("Синхронізація часу", &settings.ntpHours, 1, 24, 1, " год"),
};
static Menu timerMenu = {"Таймери", timerRows, COUNT(timerRows)};

static Row refreshRows[] = {
  rowAction("Зовнішній блок", refreshOutdoor),
  rowAction("Час (NTP)", refreshTime),
  rowAction("Прогноз", refreshForecast),
};
static Menu refreshMenu = {"Оновити зараз", refreshRows, COUNT(refreshRows)};

static Row wifiRows[] = {
  rowInfo("Мережа", infoWifi),
  rowInfo("IP-адреса", infoIp),
  rowInfo("Налаштування: мережа", infoSetupName),
  rowInfo("пароль", infoSetupPass),
  rowInfo("сторінка", infoSetupPage),
  rowAction("Забути мережу", forgetWifi),
};
static Menu wifiMenu = {"Wi-Fi", wifiRows, COUNT(wifiRows)};

static Row displayRows[] = {
  rowChoice("Температура", &settings.fahrenheit, tempChoices, 2),
  rowChoice("Тиск", &settings.mmHg, pressChoices, 2),
  rowChoice("Годинник", &settings.clock12, clockChoices, 2),
};
static Menu displayMenu = {"Відображення", displayRows, COUNT(displayRows)};

static Row diagRows[] = {
  rowInfo("Джойстик", infoJoystick),
  rowInfo("Кнопки", infoButtons),
  rowInfo("Зовн.: останній пакет", infoOutdoorAge),
  rowInfo("Зовн.: пакетів", infoOutdoorPackets),
  rowInfo("Зовн.: сигнал", infoOutdoorRssi),
  rowInfo("Зовн.: батарея", infoOutdoorBattery),
  rowInfo("Зовн.: тиск (сирий)", infoOutdoorPressure),
  rowInfo("Wi-Fi: канал", infoChannel),
  rowInfo("Wi-Fi: сигнал", infoSignal),
  rowInfo("Прогноз оновлено", infoForecastAge),
  rowInfo("Пам'ять", infoMemory),
  rowInfo("Час роботи", infoUptime),
  rowAction("Звук: біп", beep),
  rowAction("Перезапуск", restart),
};
static Menu diagMenu = {"Діагностика", diagRows, COUNT(diagRows)};

static Row aboutRows[] = {
  rowInfo("Версія прошивки", infoVersion),
  rowInfo("Час роботи", infoUptime),
};
static Menu aboutMenu = {"Про пристрій", aboutRows, COUNT(aboutRows)};

static Row mainRows[] = {
  rowSubmenu("Будильник", &alarmMenu),
  rowSubmenu("Таймери", &timerMenu),
  rowSubmenu("Оновити зараз", &refreshMenu),
  rowSubmenu("Wi-Fi", &wifiMenu),
  rowSubmenu("Відображення", &displayMenu),
  rowSubmenu("Діагностика", &diagMenu),
  rowSubmenu("Про пристрій", &aboutMenu),
};
Menu mainMenu = {"Меню", mainRows, COUNT(mainRows)};
