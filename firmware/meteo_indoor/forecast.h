#pragma once

// Прогноз погоди з OpenMeteo
struct Forecast {
  bool have;            // чи було хоч одне успішне оновлення
  unsigned long timeMs; // millis() останнього оновлення
  // зараз
  float temp;           // °C
  float feelsLike;      // відчувається як, °C
  int humidity;         // %
  float pressure;       // гПа на рівні моря
  int cloudCover;       // хмарність, %
  int code;             // код погоди WMO (0 = ясно, 3 = хмарно, 71 = сніг ...)
  float wind;           // вітер, м/с
  float gust;           // пориви, м/с
  int windDir;          // звідки дме, градуси
  // сьогодні
  int rainChance;       // ймовірність опадів, %
  float rainMm;         // опади, мм
  float uvMax;          // УФ-індекс (максимум)
  char sunrise[6];      // "07:52"
  char sunset[6];       // "15:56"
  float daylightHours;  // тривалість світлового дня
  // завтра
  float tomorrowMin;    // °C
  float tomorrowMax;    // °C
  int tomorrowCode;     // код погоди
  int tomorrowRainChance;
  float tomorrowRainMm;
  float tomorrowWindMax;
};

extern Forecast forecast;
extern bool forecastRequested;          // true = оновити при першій можливості

bool forecastFetch();                    // запит до OpenMeteo (1-2 с)
const char *weatherText(int code);       // код погоди -> текст
const char *windDirection(int degrees);  // градуси -> "Пн-Сх"
