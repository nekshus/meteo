// ============================================================================
//  link.cpp - зв'язок із зовнішнім блоком по ESP-NOW
//
//  Зовнішній блок прокидається, надсилає пакет MpReading і ~40 мс чекає
//  відповіді MpReply: у ній інтервал вимірювань і, можливо, команда.
//  Функція onReceive() викликається бібліотекою Wi-Fi в іншому потоці, тому
//  вона лише копіює пакет, а вся робота - у linkLoop().
// ============================================================================
#include <WiFi.h>
#include <esp_now.h>
#include <math.h>
#include "config.h"
#include "settings.h"
#include "meteo_proto.h"
#include "link.h"

Outdoor outdoor;

static volatile bool received = false;   // є новий пакет
static MpReading packet;                 // сам пакет
static uint8_t senderMac[6];             // MAC-адреса зовнішнього блоку
static int senderRssi = 0;
static bool measureRequested = false;

// Викликається бібліотекою при отриманні будь-якого ESP-NOW пакета
static void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (received || len != sizeof(MpReading)) return;
  memcpy(&packet, data, sizeof(packet));
  if (packet.magic != MP_MAGIC || packet.type != MP_READING) return;   // не наш пакет
  memcpy(senderMac, info->src_addr, 6);
  senderRssi = info->rx_ctrl->rssi;
  received = true;
}

void linkBegin() {
  memset(&outdoor, 0, sizeof(outdoor));
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW: помилка запуску");
    return;
  }
  esp_now_register_recv_cb(onReceive);
}

void linkRequestMeasure() { measureRequested = true; }
bool linkRequestPending() { return measureRequested; }

// Відповідь: який інтервал використовувати і чи є команда
static void sendReply() {
  MpReply reply;
  memset(&reply, 0, sizeof(reply));
  reply.magic = MP_MAGIC;
  reply.type = MP_REPLY;
  reply.version = MP_VERSION;
  reply.ackSeq = packet.seq;
  reply.intervalS = settings.outdoorSec;
  if (measureRequested) {
    reply.command = MP_CMD_MEASURE;
    reply.arg = 5;                       // виміряти ще раз через 5 с
    measureRequested = false;
  }
  if (!esp_now_is_peer_exist(senderMac)) {
    esp_now_peer_info_t peer;
    memset(&peer, 0, sizeof(peer));
    memcpy(peer.peer_addr, senderMac, 6);
    peer.channel = 0;                    // 0 = той самий канал, що зараз
    peer.ifidx = WiFi.status() == WL_CONNECTED ? WIFI_IF_STA : WIFI_IF_AP;
    esp_now_add_peer(&peer);
  }
  esp_now_send(senderMac, (uint8_t *)&reply, sizeof(reply));
}

// Тиск на рівні моря (барометрична формула), щоб збігався з прогнозами
static float seaLevel(float hpa, float tempC) {
  float h = ALTITUDE_M;
  return hpa * pow(1.0 - 0.0065 * h / (tempC + 0.0065 * h + 273.15), -5.257);
}

void linkLoop() {
  if (!received) return;
  sendReply();                           // спершу відповідаємо - блок чекає лише 40 мс

  outdoor.have = true;
  outdoor.lastMs = millis();
  outdoor.packets++;
  outdoor.rssi = senderRssi;
  outdoor.batteryMv = packet.vccMv;
  outdoor.sensorOk = packet.flags & MP_F_SENSOR_OK;
  if (outdoor.sensorOk) {
    outdoor.temp = packet.tempCenti / 100.0;
    outdoor.hum = packet.humCenti / 100.0;
    outdoor.press = packet.pressPa / 100.0;
    outdoor.pressSea = seaLevel(outdoor.press, outdoor.temp);
  }
  Serial.printf("Зовн. блок #%u: %.1f C, %.0f %%, %.1f гПа, %d мВ, %d дБм\n",
                packet.seq, outdoor.temp, outdoor.hum, outdoor.pressSea, outdoor.batteryMv, outdoor.rssi);
  received = false;
}
