// ============================================================================
//  display.cpp - дисплей ST7796S через SPI + бібліотека LVGL
//
//  LVGL малює картинку шматками по 40 рядків у буфер, а функція sendPixels()
//  передає кожен шматок на дисплей. Сам драйвер ST7796 вже є в LVGL - нам
//  треба лише дві функції: відправити команду і відправити пікселі.
// ============================================================================
#include <Arduino.h>
#include <SPI.h>
#include <lvgl.h>
#include "config.h"
#include "display.h"

static SPIClass lcdSpi(VSPI);

// Команда: DC = 0 під час байта команди, DC = 1 під час параметрів
static void sendCommand(lv_display_t *disp, const uint8_t *cmd, size_t cmdSize,
                        const uint8_t *param, size_t paramSize) {
  lcdSpi.beginTransaction(SPISettings(LCD_SPI_HZ, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_LCD_CS, LOW);
  digitalWrite(PIN_LCD_DC, LOW);
  lcdSpi.writeBytes(cmd, cmdSize);
  digitalWrite(PIN_LCD_DC, HIGH);
  if (paramSize > 0) lcdSpi.writeBytes(param, paramSize);
  digitalWrite(PIN_LCD_CS, HIGH);
  lcdSpi.endTransaction();
}

// Пікселі: дисплей чекає старший байт кольору першим, тому міняємо байти місцями
static void sendPixels(lv_display_t *disp, const uint8_t *cmd, size_t cmdSize,
                       uint8_t *pixels, size_t size) {
  lv_draw_sw_rgb565_swap(pixels, size / 2);
  sendCommand(disp, cmd, cmdSize, pixels, size);
  lv_display_flush_ready(disp);   // повідомляємо LVGL, що шматок відправлено
}

static uint32_t tickMs() { return millis(); }

void displayBegin() {
  pinMode(PIN_LCD_CS, OUTPUT);
  pinMode(PIN_LCD_DC, OUTPUT);
  pinMode(PIN_LCD_RST, OUTPUT);
  digitalWrite(PIN_LCD_CS, HIGH);

  // Апаратне скидання дисплея
  digitalWrite(PIN_LCD_RST, LOW);
  delay(20);
  digitalWrite(PIN_LCD_RST, HIGH);
  delay(150);

  lcdSpi.begin(PIN_LCD_SCK, PIN_LCD_MISO, PIN_LCD_MOSI, -1);

  lv_init();
  lv_tick_set_cb(tickMs);

  // Дисплей фізично 320x480, повертаємо на 270° щоб отримати 480x320
  lv_display_t *disp = lv_st7796_create(320, 480, LV_LCD_FLAG_BGR, sendCommand, sendPixels);
  lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_270);

  // Буфер на 40 рядків: 480 * 40 * 2 байти = 38 КБ
  static uint8_t buffer[480 * 40 * 2];
  lv_display_set_buffers(disp, buffer, NULL, sizeof(buffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
}
