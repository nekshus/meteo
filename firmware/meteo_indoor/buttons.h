#pragma once

// Що натиснув користувач (одна подія на одне натискання)
enum Button {
  BTN_NONE,
  BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT,   // джойстик
  BTN_OK,      // S2
  BTN_BACK,    // S3 коротко
  BTN_HOME,    // S3 утримання 1 с
  BTN_ALARM    // S1
};

void buttonsBegin();
Button buttonsRead();          // викликати в кожному loop()

// Для меню "Діагностика"
int joystickX();
int joystickY();
bool buttonDown(int pin);
