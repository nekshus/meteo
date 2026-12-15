// ============================================================================
//  menu.h - один універсальний екран-список, як у старих телефонах.
//  Кожне меню - це заголовок + масив рядків. Рядки бувають шести типів.
// ============================================================================
#pragma once
#include "buttons.h"

enum RowType {
  ROW_SUBMENU,   // відкриває інше меню
  ROW_ONOFF,     // Так / Ні
  ROW_NUMBER,    // число з межами і кроком
  ROW_CHOICE,    // вибір із кількох текстів
  ROW_ACTION,    // виконує функцію
  ROW_INFO       // лише показує значення (для діагностики)
};

struct Menu;

struct Row {
  const char *text;             // назва рядка
  RowType type;
  int *value;                   // ONOFF, NUMBER, CHOICE: яке налаштування змінюємо
  int min, max, step;           // NUMBER (для CHOICE: max = кількість - 1)
  const char *unit;             // NUMBER: " хв", " %"
  const char *const *choices;   // CHOICE: тексти варіантів
  void (*action)();             // ACTION: що виконати
  Menu *submenu;                // SUBMENU: яке меню відкрити
  void (*info)(char *out);      // INFO: функція пише значення у out
};

struct Menu {
  const char *title;
  Row *rows;
  int count;
};

// Функції для зручного створення рядків
Row rowSubmenu(const char *text, Menu *submenu);
Row rowOnOff(const char *text, int *value);
Row rowNumber(const char *text, int *value, int min, int max, int step, const char *unit);
Row rowChoice(const char *text, int *value, const char *const *choices, int count);
Row rowAction(const char *text, void (*action)());
Row rowInfo(const char *text, void (*info)(char *out));

void menuBegin();                    // створити екран (один раз)
void menuOpen(Menu *menu);           // показати меню
bool menuKey(Button b);              // обробити кнопку; false = меню закрито
void menuRefresh();                  // оновити значення (раз на секунду)
void menuMessage(const char *text);  // повідомлення внизу екрана на 2 с
