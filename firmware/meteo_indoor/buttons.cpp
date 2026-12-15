// ============================================================================
//  buttons.cpp - джойстик і три кнопки -> події BTN_...
//
//  Джойстик: два потенціометри, АЦП дає 0..4095, у спокої ~1900.
//  Відхилення за поріг = напрям. Утримання повторює подію (зручно для чисел).
//  Джойстик у корпусі повернутий, тому напрями визначені за вимірами:
//    X високий = вгору, X низький = вправо, Y високий = вниз, Y низький = вліво.
//  Кнопки замикають пін на GND (внутрішня підтяжка до 3.3 В).
// ============================================================================
#include <Arduino.h>
#include "config.h"
#include "buttons.h"

#define LOW_LIMIT    900     // нижче - джойстик відхилений
#define HIGH_LIMIT   3200    // вище - джойстик відхилений
#define REPEAT_FIRST 500     // мс до першого повтору
#define REPEAT_NEXT  150     // мс між повторами
#define DEBOUNCE     30      // мс захисту від брязкоту
#define HOLD_TIME    1000    // мс утримання S3 = "додому"

static Button stickHeld = BTN_NONE;   // напрям, який зараз утримується
static unsigned long stickNext = 0;   // коли надіслати повтор

void buttonsBegin() {
  pinMode(PIN_JOY_PWR, OUTPUT);
  digitalWrite(PIN_JOY_PWR, HIGH);    // живлення джойстика
  pinMode(PIN_S1, INPUT_PULLUP);
  pinMode(PIN_S2, INPUT_PULLUP);
  pinMode(PIN_S3, INPUT_PULLUP);
}

int joystickX() { return analogRead(PIN_JOY_X); }
int joystickY() { return analogRead(PIN_JOY_Y); }
bool buttonDown(int pin) { return digitalRead(pin) == LOW; }

// Напрям джойстика зараз (без повторів)
static Button stickDirection() {
  int x = joystickX();
  int y = joystickY();
  if (x > HIGH_LIMIT) return BTN_UP;
  if (x < LOW_LIMIT)  return BTN_RIGHT;
  if (y > HIGH_LIMIT) return BTN_DOWN;
  if (y < LOW_LIMIT)  return BTN_LEFT;
  return BTN_NONE;
}

// Кнопка натиснута стабільно довше DEBOUNCE мс? Подія лише на початку натискання.
static bool pressed(int pin, bool &wasDown, unsigned long &since) {
  bool down = buttonDown(pin);
  if (down && !wasDown) since = millis();
  bool event = down && wasDown && since != 0 && millis() - since >= DEBOUNCE;
  if (event) since = 0;            // одна подія на одне натискання
  wasDown = down;
  return event;
}

Button buttonsRead() {
  static bool s1Down = false, s2Down = false;
  static unsigned long s1Since = 0, s2Since = 0;
  if (pressed(PIN_S1, s1Down, s1Since)) return BTN_ALARM;
  if (pressed(PIN_S2, s2Down, s2Since)) return BTN_OK;

  // S3: коротко = назад (подія при відпусканні), довго = додому
  static unsigned long s3Start = 0;
  static bool s3LongSent = false;
  if (buttonDown(PIN_S3)) {
    if (s3Start == 0) { s3Start = millis(); s3LongSent = false; }
    if (!s3LongSent && millis() - s3Start >= HOLD_TIME) { s3LongSent = true; return BTN_HOME; }
  } else if (s3Start != 0) {
    bool shortPress = !s3LongSent && millis() - s3Start >= DEBOUNCE;
    s3Start = 0;
    if (shortPress) return BTN_BACK;
  }

  // Джойстик: подія при відхиленні, потім повтори, поки утримується
  Button dir = stickDirection();
  if (dir != stickHeld) {
    stickHeld = dir;
    stickNext = millis() + REPEAT_FIRST;
    return dir;                    // BTN_NONE, якщо джойстик відпустили
  }
  if (dir != BTN_NONE && millis() >= stickNext) {
    stickNext = millis() + REPEAT_NEXT;
    return dir;
  }
  return BTN_NONE;
}
