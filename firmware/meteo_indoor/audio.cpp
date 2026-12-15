// ============================================================================
//  audio.cpp - звук через підсилювач MAX98357A (інтерфейс I2S)
//
//  ESP32 обчислює синусоїду і надсилає числа (семпли) підсилювачу.
//  Гучність = множник амплітуди. Між звуками підсилювач вимкнений (SD = LOW),
//  щоб не шипів.
// ============================================================================
#include <Arduino.h>
#include <ESP_I2S.h>
#include "config.h"
#include "settings.h"
#include "audio.h"

#define SAMPLE_RATE 16000

static I2SClass i2s;

const char *const melodyNames[MELODY_COUNT] = {"Біп", "Тривога", "Мелодія"};

// Мелодія = масив нот {частота Гц, тривалість мс}; частота 0 = пауза
struct Note { int hz; int ms; };
static const Note beep[]   = {{1000, 150}, {0, 100}, {1000, 150}, {0, 100}, {1000, 150}};
static const Note siren[]  = {{800, 250}, {1200, 250}, {800, 250}, {1200, 250}};
static const Note melody[] = {{523, 200}, {659, 200}, {784, 200}, {1047, 400}};

void audioBegin() {
  pinMode(PIN_AMP_SD, OUTPUT);
  digitalWrite(PIN_AMP_SD, LOW);
  i2s.setPins(PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DOUT);
  i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
}

void audioTone(int hz, int ms) {
  if (hz == 0) { delay(ms); return; }                 // пауза
  float amplitude = 20000.0 * settings.volume / 100;  // гучність
  int total = SAMPLE_RATE * ms / 1000;                // скільки семплів
  int16_t samples[2 * 128];                           // пари: лівий і правий канал
  digitalWrite(PIN_AMP_SD, HIGH);                     // увімкнути підсилювач
  for (int done = 0; done < total; done += 128) {
    for (int i = 0; i < 128; i++) {
      int16_t value = amplitude * sin(2 * PI * hz * (done + i) / SAMPLE_RATE);
      samples[2 * i] = value;                         // лівий
      samples[2 * i + 1] = value;                     // правий
    }
    i2s.write((uint8_t *)samples, sizeof(samples));
  }
  digitalWrite(PIN_AMP_SD, LOW);                      // вимкнути
}

static void play(const Note *notes, int count) {
  for (int i = 0; i < count; i++) audioTone(notes[i].hz, notes[i].ms);
}

void audioMelody(int number) {
  if (number == 0) play(beep, 5);
  if (number == 1) play(siren, 4);
  if (number == 2) play(melody, 4);
}
