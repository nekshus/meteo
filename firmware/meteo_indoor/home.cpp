// ============================================================================
//  home.cpp - головний екран
//
//  Сам екран (розташування, кольори, шрифти) зроблений у EEZ Studio і лежить
//  у src/ui. Тут ми лише раз на секунду записуємо текст у його написи:
//  objects.clock_text, objects.out_temp_text і т.д.
// ============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <lvgl.h>
#include <time.h>
#include "settings.h"
#include "link.h"
#include "forecast.h"
#include "ino_network.h"
#include "home.h"
#include "src/ui/ui.h"

static const char *weekdays[] = {"неділя", "понеділок", "вівторок", "середа", "четвер", "пʼятниця", "субота"};
static const char *weekdaysShort[] = {"Нд", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"};
static const char *months[] = {"січня", "лютого", "березня", "квітня", "травня", "червня",
                               "липня", "серпня", "вересня", "жовтня", "листопада", "грудня"};

void homeBegin() { ui_init(); }
void homeShow() { lv_screen_load(objects.main); }

// Записати текст у напис (форматування як у printf)
static void setText(lv_obj_t *label, const char *format, ...) {
  char text[96];
  va_list args;
  va_start(args, format);
  vsnprintf(text, sizeof(text), format, args);
  va_end(args);
  lv_label_set_text(label, text);
}

// Число з комою замість крапки: 20.4 -> "20,4"
static void decimal(char *out, float value) {
  sprintf(out, "%.1f", value);
  char *dot = strchr(out, '.');
  if (dot) *dot = ',';
}

static float convertTemp(float c) { return settings.fahrenheit ? c * 9 / 5 + 32 : c; }

// Годинник, дата, стан Wi-Fi і будильника
static void updateTop() {
  time_t now = time(NULL);
  struct tm t;
  localtime_r(&now, &t);
  if (t.tm_year < 120) {                                   // час ще невідомий
    setText(objects.clock_text, "--:--");
    setText(objects.date_text, networkOnline() ? "отримання часу..." : "час: потрібен Wi-Fi");
  } else {
    int hour = settings.clock12 ? (t.tm_hour + 11) % 12 + 1 : t.tm_hour;
    setText(objects.clock_text, "%02d:%02d", hour, t.tm_min);
    setText(objects.date_text, "%s, %d %s", weekdays[t.tm_wday], t.tm_mday, months[t.tm_mon]);
  }

  // будильник стоїть першим: якщо рядок задовгий, обрізається назва мережі, а не час
  char alarm[40] = "";
  if (settings.alarmOn) sprintf(alarm, "будильник %02d:%02d  ", settings.alarmHour, settings.alarmMinute);
  if (networkOnline()) setText(objects.status_text, "%sWi-Fi %s", alarm, settings.wifiName);
  else if (networkSetupMode()) setText(objects.status_text, "%sналаштуйте Wi-Fi: меню", alarm);
  else setText(objects.status_text, "%sнемає Wi-Fi", alarm);
}

// Картка "Надворі": дані від зовнішнього блоку
static void updateOutdoor() {
  bool stale = outdoor.have && millis() - outdoor.lastMs > 30 * 60 * 1000UL;   // 30 хв без пакетів
  if (stale) lv_obj_add_state(objects.out_age_text, LV_STATE_CHECKED);         // червоний колір
  else lv_obj_remove_state(objects.out_age_text, LV_STATE_CHECKED);

  if (!outdoor.have || !outdoor.sensorOk) {
    setText(objects.out_age_text, outdoor.have ? "помилка датчика" : "очікування");
    setText(objects.out_temp_text, "—");
    setText(objects.out_hum_text, "—");
    setText(objects.out_press_text, "—");
    setText(objects.out_trend_text, "");
    return;
  }
  int minutes = (millis() - outdoor.lastMs) / 60000;
  if (stale) setText(objects.out_age_text, "немає зв'язку");
  else if (minutes == 0) setText(objects.out_age_text, "щойно");
  else setText(objects.out_age_text, "%d хв тому", minutes);

  setText(objects.out_temp_text, "%d°", (int)round(convertTemp(outdoor.temp)));
  setText(objects.out_hum_text, "%d%%", (int)round(outdoor.hum));
  if (settings.mmHg) {
    setText(objects.out_press_text, "%d", (int)round(outdoor.pressSea * 0.750062));
    setText(objects.out_trend_text, "мм рт.ст.");
  } else {
    setText(objects.out_press_text, "%d", (int)round(outdoor.pressSea));
    setText(objects.out_trend_text, "гПа");
  }
}

// ---------------------------------------------------------------------------
//  Картка "Прогноз": кілька сторінок, перемикаються джойстиком вліво/вправо.
//  На картці три рядки: назва, велике значення і підпис праворуч.
// ---------------------------------------------------------------------------
#define PAGE_COUNT 4
static const char *pageNames[PAGE_COUNT] = {"Прогноз", "Зараз", "Сонце", "Завтра"};
static int page = 0;

// Перемкнути сторінку: вправо - наступна, вліво - попередня
void homeKey(Button b) {
  if (b == BTN_RIGHT) page = (page + 1) % PAGE_COUNT;
  if (b == BTN_LEFT) page = (page + PAGE_COUNT - 1) % PAGE_COUNT;
  homeUpdate();
}

static int whole(float value) { return (int)round(value); }

static void updateForecast() {
  time_t now = time(NULL);
  struct tm t;
  localtime_r(&now, &t);
  const char *tomorrow = weekdaysShort[(t.tm_wday + 1) % 7];
  setText(objects.fc_header_text, "%s %d/%d", pageNames[page], page + 1, PAGE_COUNT);

  if (!forecast.have) {
    setText(objects.summary_text, networkOnline() ? "прогноз: очікування" : "прогноз: немає Wi-Fi");
    setText(objects.fc_row1_label, ""); setText(objects.fc_wind_text, "—"); setText(objects.fc_wind_side_text, "");
    setText(objects.fc_row2_label, ""); setText(objects.fc_precip_text, "—"); setText(objects.fc_precip_side_text, "");
    setText(objects.fc_tomorrow_label, ""); setText(objects.fc_tomorrow_text, "—");
    return;
  }
  setText(objects.summary_text, "%s, %d°", weatherText(forecast.code), whole(convertTemp(forecast.temp)));
  char mm[12];

  switch (page) {
    case 0:   // основне: вітер, опади, завтра
      setText(objects.fc_row1_label, "Вітер");
      setText(objects.fc_wind_text, "%d", whole(forecast.wind));
      setText(objects.fc_wind_side_text, "м/с, %s\nпориви %d", windDirection(forecast.windDir), whole(forecast.gust));
      setText(objects.fc_row2_label, "Опади сьогодні");
      setText(objects.fc_precip_text, "%d%%", forecast.rainChance);
      decimal(mm, forecast.rainMm);
      setText(objects.fc_precip_side_text, "%s мм", mm);
      setText(objects.fc_tomorrow_label, "Завтра, %s", tomorrow);
      setText(objects.fc_tomorrow_text, "%d° / %d°", whole(convertTemp(forecast.tomorrowMin)),
              whole(convertTemp(forecast.tomorrowMax)));
      break;

    case 1:   // зараз: як відчувається, вологість, хмарність
      setText(objects.fc_row1_label, "Відчувається");
      setText(objects.fc_wind_text, "%d°", whole(convertTemp(forecast.feelsLike)));
      setText(objects.fc_wind_side_text, "фактично\n%d°", whole(convertTemp(forecast.temp)));
      setText(objects.fc_row2_label, "Вологість");
      setText(objects.fc_precip_text, "%d%%", forecast.humidity);
      if (settings.mmHg) setText(objects.fc_precip_side_text, "%d мм рт.ст.", whole(forecast.pressure * 0.750062));
      else setText(objects.fc_precip_side_text, "%d гПа", whole(forecast.pressure));
      setText(objects.fc_tomorrow_label, "Хмарність: %s", weatherText(forecast.code));
      setText(objects.fc_tomorrow_text, "%d%%", forecast.cloudCover);
      break;

    case 2:   // сонце: схід, захід, УФ-індекс
      setText(objects.fc_row1_label, "Схід сонця");
      setText(objects.fc_wind_text, "%s", forecast.sunrise);
      setText(objects.fc_wind_side_text, "");
      setText(objects.fc_row2_label, "Захід сонця");
      setText(objects.fc_precip_text, "%s", forecast.sunset);
      setText(objects.fc_precip_side_text, "день %d год\n%d хв", (int)forecast.daylightHours,
              (int)(forecast.daylightHours * 60) % 60);
      setText(objects.fc_tomorrow_label, "УФ-індекс (макс.)");
      setText(objects.fc_tomorrow_text, "%d", whole(forecast.uvMax));
      break;

    case 3:   // завтра: вітер, опади, погода
      setText(objects.fc_row1_label, "Вітер завтра");
      setText(objects.fc_wind_text, "%d", whole(forecast.tomorrowWindMax));
      setText(objects.fc_wind_side_text, "м/с\n(максимум)");
      setText(objects.fc_row2_label, "Опади завтра");
      setText(objects.fc_precip_text, "%d%%", forecast.tomorrowRainChance);
      decimal(mm, forecast.tomorrowRainMm);
      setText(objects.fc_precip_side_text, "%s мм", mm);
      setText(objects.fc_tomorrow_label, "%s: %s", tomorrow, weatherText(forecast.tomorrowCode));
      setText(objects.fc_tomorrow_text, "%d° / %d°", whole(convertTemp(forecast.tomorrowMin)),
              whole(convertTemp(forecast.tomorrowMax)));
      break;
  }
}

void homeUpdate() {
  updateTop();
  updateOutdoor();
  updateForecast();
}
