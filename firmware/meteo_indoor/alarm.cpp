// ============================================================================
//  alarm.cpp - будильник
//
//  Раз на секунду порівнюємо поточний час із часом будильника. Коли збігся -
//  показуємо окремий екран і граємо мелодію кожні 2 с.
//  S1 - відкласти на settings.snoozeMin хв, S2 або S3 - вимкнути.
//  Якщо ніхто не натиснув, через 5 хв дзвінок вимикається сам.
// ============================================================================
#include <Arduino.h>
#include <lvgl.h>
#include <time.h>
#include "settings.h"
#include "audio.h"
#include "alarm.h"
#include "src/ui/fonts.h"

static lv_obj_t *ringScreen, *ringTime;
static lv_obj_t *previousScreen;       // куди повернутися після дзвінка
static bool ringing = false;
static unsigned long ringStart = 0;    // коли почав дзвонити
static unsigned long lastSound = 0;    // коли востаннє грала мелодія
static time_t snoozeUntil = 0;         // 0 = відкладення немає
static int lastCheckedMinute = -1;     // щоб не спрацювати двічі за хвилину

void alarmBegin() {
  ringScreen = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(ringScreen, lv_color_hex(0x1B1408), 0);
  ringTime = lv_label_create(ringScreen);
  lv_obj_set_style_text_font(ringTime, &ui_font_clock_72, 0);
  lv_obj_set_style_text_color(ringTime, lv_color_hex(0xFFFFFF), 0);
  lv_obj_align(ringTime, LV_ALIGN_CENTER, 0, -30);
  lv_obj_t *hint = lv_label_create(ringScreen);
  lv_obj_set_style_text_font(hint, &ui_font_ui_16, 0);
  lv_obj_set_style_text_color(hint, lv_color_hex(0xFFB84D), 0);
  lv_label_set_text(hint, "Будильник!   S1 - відкласти,   S2 / S3 - вимкнути");
  lv_obj_align(hint, LV_ALIGN_CENTER, 0, 60);
}

bool alarmRinging() { return ringing; }

// Чи дзвонить будильник сьогодні (за налаштуванням днів)
static bool todayIsAlarmDay(int weekday) {      // weekday: 0 = неділя
  bool weekend = weekday == 0 || weekday == 6;
  if (settings.alarmDays == 1) return !weekend; // Пн-Пт
  if (settings.alarmDays == 2) return weekend;  // Сб-Нд
  return true;                                   // щодня
}

static void startRinging() {
  ringing = true;
  ringStart = millis();
  lastSound = 0;
  previousScreen = lv_screen_active();
  lv_label_set_text_fmt(ringTime, "%02d:%02d", settings.alarmHour, settings.alarmMinute);
  lv_screen_load(ringScreen);
}

static void stopRinging() {
  ringing = false;
  lv_screen_load(previousScreen);
}

void alarmLoop() {
  time_t now = time(NULL);
  struct tm t;
  localtime_r(&now, &t);
  if (t.tm_year < 120) return;                   // час ще не відомий (немає NTP)

  if (!ringing) {
    bool alarmTime = settings.alarmOn && t.tm_hour == settings.alarmHour &&
                     t.tm_min == settings.alarmMinute && todayIsAlarmDay(t.tm_wday);
    bool snoozeOver = snoozeUntil != 0 && now >= snoozeUntil;
    if ((alarmTime && t.tm_min != lastCheckedMinute) || snoozeOver) {
      snoozeUntil = 0;
      startRinging();
    }
    lastCheckedMinute = alarmTime ? t.tm_min : -1;
    return;
  }

  if (millis() - ringStart > 5 * 60 * 1000UL) { stopRinging(); return; }   // 5 хв - досить
  if (millis() - lastSound > 2000) {
    audioMelody(settings.alarmMelody);
    lastSound = millis();
  }
}

void alarmKey(Button b) {
  if (b == BTN_ALARM) {                          // відкласти
    snoozeUntil = time(NULL) + settings.snoozeMin * 60;
    stopRinging();
  } else if (b == BTN_OK || b == BTN_BACK || b == BTN_HOME) {
    snoozeUntil = 0;                             // вимкнути
    stopRinging();
  }
}
