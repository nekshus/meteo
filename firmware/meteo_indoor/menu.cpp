// ============================================================================
//  menu.cpp - універсальний екран-список
//
//  Екран створюється один раз: заголовок, 7 рядків, підказка внизу.
//  Коли змінюється меню або курсор, функція draw() просто переписує тексти.
//  Відкриті меню зберігаються у стеку (як "назад" у браузері).
// ============================================================================
#include <Arduino.h>
#include <lvgl.h>
#include "menu.h"
#include "settings.h"
#include "src/ui/fonts.h"

#define VISIBLE_ROWS 7
#define ROW_HEIGHT   36
#define MAX_DEPTH    5

static lv_obj_t *screen, *titleLabel, *footerLabel;
static lv_obj_t *rowBox[VISIBLE_ROWS], *rowName[VISIBLE_ROWS], *rowValue[VISIBLE_ROWS];

static Menu *stack[MAX_DEPTH];      // відкриті меню
static int cursor[MAX_DEPTH];       // вибраний рядок у кожному з них
static int depth = 0;               // 0 = меню закрите
static bool changed = false;        // чи змінювали налаштування
static unsigned long messageUntil = 0;

// ---------------------------------------------------------------------------
//  Створення рядків
// ---------------------------------------------------------------------------
static Row emptyRow(const char *text, RowType type) {
  Row r;
  memset(&r, 0, sizeof(r));
  r.text = text;
  r.type = type;
  r.step = 1;
  r.unit = "";
  return r;
}

Row rowSubmenu(const char *text, Menu *submenu) { Row r = emptyRow(text, ROW_SUBMENU); r.submenu = submenu; return r; }
Row rowOnOff(const char *text, int *value) { Row r = emptyRow(text, ROW_ONOFF); r.value = value; r.max = 1; return r; }
Row rowAction(const char *text, void (*action)()) { Row r = emptyRow(text, ROW_ACTION); r.action = action; return r; }
Row rowInfo(const char *text, void (*info)(char *out)) { Row r = emptyRow(text, ROW_INFO); r.info = info; return r; }

Row rowNumber(const char *text, int *value, int min, int max, int step, const char *unit) {
  Row r = emptyRow(text, ROW_NUMBER);
  r.value = value; r.min = min; r.max = max; r.step = step; r.unit = unit;
  return r;
}

Row rowChoice(const char *text, int *value, const char *const *choices, int count) {
  Row r = emptyRow(text, ROW_CHOICE);
  r.value = value; r.choices = choices; r.max = count - 1;
  return r;
}

// ---------------------------------------------------------------------------
//  Малювання
// ---------------------------------------------------------------------------
static lv_obj_t *makeLabel(lv_obj_t *parent, const lv_font_t *font, int x, int y, int w) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_width(l, w);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  return l;
}

// Текст значення рядка (права колонка)
static void valueText(Row &r, char *out) {
  out[0] = 0;
  switch (r.type) {
    case ROW_ONOFF:   strcpy(out, *r.value ? "Так" : "Ні"); break;
    case ROW_NUMBER:  sprintf(out, "%d%s", *r.value, r.unit); break;
    case ROW_CHOICE:  strcpy(out, r.choices[*r.value]); break;
    case ROW_SUBMENU: strcpy(out, "›"); break;
    case ROW_INFO:    r.info(out); break;
    case ROW_ACTION:  break;
  }
}

static void draw() {
  Menu *m = stack[depth - 1];
  int cur = cursor[depth - 1];
  int first = cur >= VISIBLE_ROWS ? cur - VISIBLE_ROWS + 1 : 0;   // прокрутка
  lv_label_set_text(titleLabel, m->title);
  for (int i = 0; i < VISIBLE_ROWS; i++) {
    int index = first + i;
    if (index >= m->count) { lv_obj_add_flag(rowBox[i], LV_OBJ_FLAG_HIDDEN); continue; }
    lv_obj_remove_flag(rowBox[i], LV_OBJ_FLAG_HIDDEN);
    char value[48];
    valueText(m->rows[index], value);
    lv_label_set_text(rowName[i], m->rows[index].text);
    lv_label_set_text(rowValue[i], value);
    bool selected = index == cur;
    lv_obj_set_style_bg_color(rowBox[i], lv_color_hex(selected ? 0x0284C7 : 0x0C131C), 0);
  }
  if (millis() > messageUntil) lv_label_set_text(footerLabel, "S2 OK    S3 назад    джойстик: вибір / зміна");
}

void menuBegin() {
  screen = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(screen, lv_color_hex(0x0C131C), 0);
  titleLabel = makeLabel(screen, &ui_font_ui_16, 14, 10, 450);
  for (int i = 0; i < VISIBLE_ROWS; i++) {
    rowBox[i] = lv_obj_create(screen);
    lv_obj_remove_style_all(rowBox[i]);
    lv_obj_set_style_bg_opa(rowBox[i], LV_OPA_COVER, 0);
    lv_obj_set_pos(rowBox[i], 0, 40 + i * ROW_HEIGHT);
    lv_obj_set_size(rowBox[i], 480, ROW_HEIGHT);
    rowName[i] = makeLabel(rowBox[i], &ui_font_ui_16, 14, 8, 250);
    rowValue[i] = makeLabel(rowBox[i], &ui_font_ui_16, 270, 8, 196);
    lv_obj_set_style_text_align(rowValue[i], LV_TEXT_ALIGN_RIGHT, 0);
  }
  footerLabel = makeLabel(screen, &ui_font_ui_13, 14, 298, 450);
  lv_obj_set_style_text_color(footerLabel, lv_color_hex(0x7E92A8), 0);
}

void menuOpen(Menu *menu) {
  depth = 1;
  stack[0] = menu;
  cursor[0] = 0;
  draw();
  lv_screen_load(screen);
}

void menuRefresh() {
  if (depth > 0) draw();
}

void menuMessage(const char *text) {
  lv_label_set_text(footerLabel, text);
  messageUntil = millis() + 2000;
}

// ---------------------------------------------------------------------------
//  Кнопки
// ---------------------------------------------------------------------------
// Змінити значення рядка на dir (-1 або +1)
static void change(Row &r, int dir) {
  if (r.type == ROW_ONOFF || r.type == ROW_CHOICE) {
    *r.value = *r.value + dir;                           // по колу
    if (*r.value > r.max) *r.value = 0;
    if (*r.value < 0) *r.value = r.max;
  } else if (r.type == ROW_NUMBER) {
    *r.value = constrain(*r.value + dir * r.step, r.min, r.max);
  } else {
    return;
  }
  changed = true;
}

// Закрити поточне меню; якщо змінювали налаштування - зберегти
static void goBack() {
  depth--;
  if (changed) { settingsSave(); changed = false; }
}

bool menuKey(Button b) {
  if (depth == 0) return false;
  Menu *m = stack[depth - 1];
  int &cur = cursor[depth - 1];
  Row &r = m->rows[cur];

  switch (b) {
    case BTN_UP:    cur = (cur + m->count - 1) % m->count; break;
    case BTN_DOWN:  cur = (cur + 1) % m->count; break;
    case BTN_LEFT:  change(r, -1); break;
    case BTN_RIGHT: change(r, +1); break;
    case BTN_OK:
      if (r.type == ROW_SUBMENU && depth < MAX_DEPTH) { stack[depth] = r.submenu; cursor[depth] = 0; depth++; }
      else if (r.type == ROW_ACTION) r.action();
      else change(r, +1);
      break;
    case BTN_BACK: goBack(); break;
    case BTN_HOME: while (depth > 0) goBack(); break;
    default: break;
  }
  if (depth > 0) draw();
  return depth > 0;
}
