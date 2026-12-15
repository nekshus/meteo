// ============================================================================
//  meteo_outdoor.ino - зовнішній блок метеостанції (ESP-12F + BME280)
//
//  Кожне пробудження з глибокого сну:
//    виміряти температуру, вологість, тиск і напругу батарей ->
//    надіслати пакет внутрішньому блоку (ESP-NOW) -> взяти з відповіді
//    інтервал -> знову заснути.
//  Після вставлення батарей або збою (холодний старт) спершу на 3 хв
//  вмикається мережа "meteo-ota-XXXXXX" для оновлення прошивки по Wi-Fi,
//  бо роз'єму для програмування на платі немає.
//
//  Плата: "Generic ESP8266 Module", Flash Size "4MB (FS:2MB OTA:~1019KB)".
//  Для пробудження з глибокого сну вивід GPIO16 з'єднаний з RST.
// ============================================================================
#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>
#include <espnow.h>
#include <Wire.h>
#include <Adafruit_BME280.h>
#include "config.h"
#include "meteo_proto.h"

// АЦП міряє напругу живлення самого чипа (вивід TOUT нікуди не під'єднаний)
ADC_MODE(ADC_VCC);

// Дані, які зберігаються в RTC-пам'яті між пробудженнями.
// RTC-пам'ять переживає глибокий сон, але не вимкнення живлення.
// Усі поля по 4 байти, бо RTC-пам'ять читається 32-бітними словами.
struct RtcState {
  uint32_t magic;       // RTC_MAGIC = дані справжні, а не сміття після ввімкнення
  uint32_t seq;         // номер наступного пакета
  uint32_t intervalS;   // інтервал, який задав внутрішній блок, с
  uint32_t channel;     // канал Wi-Fi, на якому внутрішній блок відповів востаннє
  uint32_t missed;      // скільки пакетів поспіль лишилися без відповіді
};

#define RTC_MAGIC  0x4D455432   // "MET2"
#define RTC_BLOCK  64           // блоки 0-31 стирає оновлення OTA, тому беремо 64

RtcState rtc;
Adafruit_BME280 bme;
MpReading reading;                // пакет, який надсилаємо
MpReply reply;                    // відповідь внутрішнього блоку
volatile bool gotReply = false;   // відповідь прийшла
uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};   // адреса "усім"

// Увімкнути / вимкнути світлодіод (він світиться при LOW)
void ledSet(bool on) {
  digitalWrite(PIN_LED, on ? LOW : HIGH);
}

// Прочитати стан з RTC-пам'яті; після ввімкнення живлення почати з нуля
void rtcLoad(bool powerOn) {
  ESP.rtcUserMemoryRead(RTC_BLOCK, (uint32_t *)&rtc, sizeof(rtc));
  if (powerOn || rtc.magic != RTC_MAGIC) {
    memset(&rtc, 0, sizeof(rtc));
    rtc.magic = RTC_MAGIC;
    rtc.intervalS = SLEEP_S;
    rtc.channel = ESPNOW_CHANNEL;
  }
}

// Зберегти стан і заснути; чип прокинеться через seconds с і почне з setup()
void goToSleep(uint32_t seconds) {
  ESP.rtcUserMemoryWrite(RTC_BLOCK, (uint32_t *)&rtc, sizeof(rtc));
  ledSet(false);
  Serial.printf("Сон %u с (працював %lu мс)\n", seconds, millis());
  Serial.flush();
  ESP.deepSleep((uint64_t)seconds * 1000000ULL);
}

// ---------------------------------------------------------------------------
//  Оновлення прошивки по Wi-Fi (OTA)
// ---------------------------------------------------------------------------

// Бібліотека ArduinoOTA викликає це, коли почалося завантаження прошивки
void onOtaStart() {
  Serial.println("OTA: завантаження почалося");
  ledSet(true);
}

// Бібліотека ArduinoOTA викликає це, коли завантаження не вдалося
void onOtaError(ota_error_t error) {
  Serial.printf("OTA: помилка %u\n", error);
}

// Вікно оновлення: власна мережа Wi-Fi + ArduinoOTA.
// Після вдалого оновлення бібліотека сама перезапускає чип.
void otaWindow() {
  char ssid[33];
  snprintf(ssid, sizeof(ssid), "%s%06X", OTA_AP_PREFIX, ESP.getChipId());
  WiFi.persistent(false);               // не записувати налаштування Wi-Fi у flash
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, OTA_AP_PASSWORD, OTA_AP_CHANNEL);
  Serial.printf("Мережа OTA \"%s\", IP %s\n", ssid, WiFi.softAPIP().toString().c_str());

  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart(onOtaStart);
  ArduinoOTA.onError(onOtaError);
  ArduinoOTA.begin();

  unsigned long start = millis();
  while (true) {
    ArduinoOTA.handle();
    ledSet(millis() % 1000 < 100);      // коротке блимання раз на секунду
    unsigned long sec = (millis() - start) / 1000;
    bool laptop = WiFi.softAPgetStationNum() > 0;   // хтось підключений до мережі
    if (sec >= OTA_WINDOW_MAX_S) break;
    if (sec >= OTA_WINDOW_S && !laptop) break;
    delay(10);
  }

  ArduinoOTA.end();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  ledSet(false);
  Serial.println("Вікно OTA закрито");
}

// ---------------------------------------------------------------------------
//  Вимірювання
// ---------------------------------------------------------------------------

// Заповнити пакет: напруга батарей і показання BME280
void measure() {
  memset(&reading, 0, sizeof(reading));
  reading.magic = MP_MAGIC;
  reading.type = MP_READING;
  reading.version = MP_VERSION;
  reading.seq = rtc.seq++;
  reading.intervalS = rtc.intervalS;
  reading.vccMv = ESP.getVcc();         // мВ

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!bme.begin(BME_I2C_ADDR, &Wire)) {
    Serial.println("BME280 не знайдено");
    return;
  }
  // Режим FORCED: датчик робить одне вимірювання і сам засинає
  bme.setSampling(Adafruit_BME280::MODE_FORCED,
                  Adafruit_BME280::SAMPLING_X1,    // температура
                  Adafruit_BME280::SAMPLING_X1,    // тиск
                  Adafruit_BME280::SAMPLING_X1,    // вологість
                  Adafruit_BME280::FILTER_OFF);
  if (!bme.takeForcedMeasurement()) {
    Serial.println("BME280 не відповів");
    return;
  }
  float t = bme.readTemperature();      // °C
  float h = bme.readHumidity();         // %
  float p = bme.readPressure();         // Па
  reading.tempCenti = lroundf(t * 100); // 21.53 °C -> 2153
  reading.humCenti = lroundf(h * 100);
  reading.pressPa = lroundf(p);
  reading.flags |= MP_F_SENSOR_OK;
  Serial.printf("#%u  %.2f C  %.1f %%  %.2f гПа  %u мВ\n", reading.seq, t, h, p / 100, reading.vccMv);
}

// ---------------------------------------------------------------------------
//  Зв'язок із внутрішнім блоком (ESP-NOW)
// ---------------------------------------------------------------------------

// Бібліотека викликає це, коли приходить будь-який пакет ESP-NOW.
// Тут лише перевіряємо і копіюємо відповідь, решта - у sendReading().
void onReceive(uint8_t *mac, uint8_t *data, uint8_t len) {
  if (gotReply || len != sizeof(MpReply)) return;
  MpReply *r = (MpReply *)data;
  if (r->magic != MP_MAGIC || r->type != MP_REPLY) return;   // не наш пакет
  if (r->ackSeq != reading.seq) return;                      // відповідь на старий пакет
  memcpy(&reply, r, sizeof(reply));
  gotReply = true;
}

// Увімкнути радіо і ESP-NOW (до роутера не підключаємося)
bool espNowStart() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW: помилка запуску");
    return false;
  }
  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
  esp_now_register_recv_cb(onReceive);
  esp_now_add_peer(BROADCAST, ESP_NOW_ROLE_COMBO, 0, NULL, 0);
  return true;
}

// Надіслати пакет на каналі channel і до REPLY_WAIT_MS мс чекати відповіді
bool sendOnChannel(int channel, int attempt) {
  wifi_set_channel(channel);
  reading.attempt = attempt;
  gotReply = false;
  esp_now_send(BROADCAST, (uint8_t *)&reading, sizeof(reading));
  unsigned long start = millis();
  while (!gotReply && millis() - start < REPLY_WAIT_MS) delay(1);
  return gotReply;
}

// Надіслати показання: спершу на запам'ятованому каналі (кілька спроб),
// а якщо відповіді немає кілька разів поспіль - перебрати канали 1-13
bool sendReading() {
  if (!espNowStart()) return false;
  for (int i = 1; i <= SEND_TRIES; i++) {
    if (sendOnChannel(rtc.channel, i)) return true;
  }
  if (rtc.missed + 1 < SCAN_AFTER_MISSES) return false;

  Serial.println("Немає відповіді: перебір каналів 1-13");
  for (int ch = 1; ch <= 13; ch++) {
    if (ch != (int)rtc.channel && sendOnChannel(ch, SEND_TRIES + 1)) {
      rtc.channel = ch;
      return true;
    }
  }
  return false;
}

// Виконати те, що попросив внутрішній блок; повертає, скільки секунд спати
uint32_t applyReply() {
  if (reply.intervalS >= MIN_SLEEP_S && reply.intervalS <= MAX_SLEEP_S) {
    rtc.intervalS = reply.intervalS;
  }
  if (reply.command == MP_CMD_MEASURE && reply.arg > 0 && reply.arg <= MAX_SLEEP_S) {
    Serial.printf("Позачергове вимірювання через %u с\n", reply.arg);
    return reply.arg;
  }
  return rtc.intervalS;
}

// ---------------------------------------------------------------------------
void setup() {
  pinMode(PIN_LED, OUTPUT);
  ledSet(false);
  Serial.begin(115200);
  Serial.println();

  // Холодний старт = будь-який запуск, крім пробудження з глибокого сну
  // (вставили батареї, перезапуск після OTA, збій прошивки)
  uint32_t reason = ESP.getResetInfoPtr()->reason;
  bool coldBoot = reason != REASON_DEEP_SLEEP_AWAKE;
  rtcLoad(reason == REASON_DEFAULT_RST);
  Serial.printf("Зовнішній блок v%s, запуск: %s, канал %u\n",
                FW_VERSION, ESP.getResetReason().c_str(), rtc.channel);

  if (coldBoot) otaWindow();

  measure();
  if (coldBoot) reading.flags |= MP_F_COLD_BOOT;

  uint32_t sleepS = rtc.intervalS;
  if (sendReading()) {
    Serial.printf("Доставлено: канал %u, спроба %u\n", rtc.channel, reading.attempt);
    rtc.missed = 0;
    sleepS = applyReply();
  } else {
    Serial.println("Внутрішній блок не відповів");
    rtc.missed++;
  }
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);

  // Батареї сідають: вимірювати рідше
  if (reading.vccMv < LOW_BATT_MV && sleepS < LOW_BATT_SLEEP_S) sleepS = LOW_BATT_SLEEP_S;
  goToSleep(sleepS);
}

void loop() {
  // Сюди програма не доходить: setup() завжди закінчується глибоким сном
}
