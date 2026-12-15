// ============================================================================
//  forecast.cpp - прогноз погоди з OpenMeteo (безкоштовно, без ключа)
//
//  Звичайний HTTP-запит; відповідь - JSON ~1.5 КБ, з нього беремо потрібні числа.
//  Запит блокує loop() на 1-2 с. Якщо саме тоді прийде пакет від зовнішнього
//  блоку, він залишиться без відповіді - блок просто надішле дані наступного разу.
// ============================================================================
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "forecast.h"

Forecast forecast;
bool forecastRequested = true;   // перше оновлення одразу після підключення до Wi-Fi

// Час зі строки "2026-12-14T07:52" -> "07:52"
static void copyTime(char *out, const char *isoTime) {
  if (isoTime == NULL || strlen(isoTime) < 16) { strcpy(out, "--:--"); return; }
  strncpy(out, isoTime + 11, 5);
  out[5] = 0;
}

bool forecastFetch() {
  char url[600];
  sprintf(url, "http://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
               "&current=temperature_2m,apparent_temperature,relative_humidity_2m,pressure_msl,"
               "cloud_cover,weather_code,wind_speed_10m,wind_direction_10m,wind_gusts_10m"
               "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_sum,"
               "precipitation_probability_max,wind_speed_10m_max,uv_index_max,sunrise,sunset,daylight_duration"
               "&wind_speed_unit=ms&timezone=auto&forecast_days=2",
          LATITUDE, LONGITUDE);

  HTTPClient http;
  http.begin(url);
  int code = http.GET();
  if (code != 200) {
    Serial.printf("Прогноз: помилка %d\n", code);
    http.end();
    return false;
  }
  JsonDocument json;
  DeserializationError error = deserializeJson(json, http.getString());
  http.end();
  if (error) {
    Serial.println("Прогноз: помилка JSON");
    return false;
  }

  JsonObject now = json["current"];
  JsonObject day = json["daily"];          // у кожному полі масив: [0] = сьогодні, [1] = завтра
  forecast.temp = now["temperature_2m"];
  forecast.feelsLike = now["apparent_temperature"];
  forecast.humidity = now["relative_humidity_2m"];
  forecast.pressure = now["pressure_msl"];
  forecast.cloudCover = now["cloud_cover"];
  forecast.code = now["weather_code"];
  forecast.wind = now["wind_speed_10m"];
  forecast.gust = now["wind_gusts_10m"];
  forecast.windDir = now["wind_direction_10m"];

  forecast.rainChance = day["precipitation_probability_max"][0];
  forecast.rainMm = day["precipitation_sum"][0];
  forecast.uvMax = day["uv_index_max"][0];
  copyTime(forecast.sunrise, day["sunrise"][0].as<const char *>());
  copyTime(forecast.sunset, day["sunset"][0].as<const char *>());
  forecast.daylightHours = (float)day["daylight_duration"][0] / 3600;   // секунди -> години

  forecast.tomorrowMin = day["temperature_2m_min"][1];
  forecast.tomorrowMax = day["temperature_2m_max"][1];
  forecast.tomorrowCode = day["weather_code"][1];
  forecast.tomorrowRainChance = day["precipitation_probability_max"][1];
  forecast.tomorrowRainMm = day["precipitation_sum"][1];
  forecast.tomorrowWindMax = day["wind_speed_10m_max"][1];

  forecast.have = true;
  forecast.timeMs = millis();
  Serial.printf("Прогноз: %.1f C, %s, вітер %.1f м/с, схід %s\n",
                forecast.temp, weatherText(forecast.code), forecast.wind, forecast.sunrise);
  return true;
}

// Коди погоди WMO (таблиця з документації OpenMeteo)
const char *weatherText(int code) {
  if (code == 0) return "Ясно";
  if (code <= 2) return "Мінлива хмарність";
  if (code == 3) return "Хмарно";
  if (code <= 48) return "Туман";
  if (code <= 57) return "Мряка";
  if (code <= 67) return "Дощ";
  if (code <= 77) return "Сніг";
  if (code <= 82) return "Злива";
  if (code <= 86) return "Снігопад";
  return "Гроза";
}

const char *windDirection(int degrees) {
  const char *names[] = {"Пн", "Пн-Сх", "Сх", "Пд-Сх", "Пд", "Пд-Зх", "Зх", "Пн-Зх"};
  return names[((degrees + 22) % 360) / 45];
}
