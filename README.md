# Метеостанція з внутрішнім і зовнішнім блоками — прошивки

Курсова робота з дисципліни «Мікроконтролери та мікропроцесорна техніка», КПІ, група ПГ-41.
Автори: Вишняк М. І., Логвиненко Б. Д.

| Скетч | Блок | Плата в Arduino IDE |
|---|---|---|
| `firmware/meteo_indoor/` | внутрішній: ESP32-DevKitC V4 (WROOM-32U), дисплей ST7796S 320×480 (LVGL), джойстик, кнопки S1–S3, звук MAX98357A; прогноз Open-Meteo, час pool.ntp.org | «ESP32 Dev Module», розмітка «Minimal SPIFFS (1.9MB APP with OTA)» |
| `firmware/meteo_outdoor/` | зовнішній: ESP-12F (ESP8266) + BME280 на батареях, ESP-NOW, глибокий сон, оновлення по OTA | «Generic ESP8266 Module», Flash Size «4MB (FS:2MB OTA:~1019KB)» |

Файл `meteo_proto.h` (формат пакетів між блоками) однаковий в обох скетчах.
Файли `src/ui/*` головного екрана згенеровано в EEZ Studio.

## Бібліотеки

Пакети плат esp32 4.0.0 і esp8266 3.1.2; LVGL 9.6.0, ArduinoJson 7.4.3, Adafruit BME280 2.3.0 (+ Adafruit Unified Sensor, Adafruit BusIO).
