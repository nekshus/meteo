#pragma once

// Останні дані від зовнішнього блоку
struct Outdoor {
  bool have;                 // чи був хоч один пакет
  bool sensorOk;             // чи відповів датчик BME280
  unsigned long lastMs;      // millis() останнього пакета
  float temp;                // °C
  float hum;                 // %
  float press;               // гПа на висоті станції
  float pressSea;            // гПа, приведений до рівня моря
  int batteryMv;             // напруга батарей, мВ
  int rssi;                  // сила сигналу, дБм
  unsigned long packets;     // пакетів з моменту запуску
};

extern Outdoor outdoor;

void linkBegin();            // запуск ESP-NOW (після Wi-Fi)
void linkLoop();             // обробити отриманий пакет і відповісти
void linkRequestMeasure();   // попросити позачергове вимірювання
bool linkRequestPending();   // чи чекає запит на відправку
