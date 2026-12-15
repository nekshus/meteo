// ============================================================================
//  ino_network.cpp - домашній Wi-Fi, точний час (NTP) і налаштування мережі
//
//  Налаштування: якщо мережа не збережена або не підключається, станція
//  відкриває власну мережу SETUP_AP_NAME. Телефон підключається до неї,
//  відкриває 192.168.4.1 і бачить форму з двома полями: назва і пароль.
// ============================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <esp_wifi.h>
#include "config.h"
#include "settings.h"
#include "ino_network.h"

static WebServer server(80);
static bool setupMode = false;

// Сторінка з формою
static void showForm() {
  server.send(200, "text/html; charset=utf-8",
    "<html><body><h2>Wi-Fi метеостанції</h2>"
    "<form method='POST' action='/save'>"
    "Назва мережі:<br><input name='name'><br>"
    "Пароль:<br><input name='pass' type='password'><br><br>"
    "<input type='submit' value='Зберегти'>"
    "</form></body></html>");
}

// Збереження: записуємо у налаштування і перезапускаємось
static void saveForm() {
  strncpy(settings.wifiName, server.arg("name").c_str(), sizeof(settings.wifiName) - 1);
  strncpy(settings.wifiPass, server.arg("pass").c_str(), sizeof(settings.wifiPass) - 1);
  settingsSave();
  server.send(200, "text/html; charset=utf-8", "<html><body>Збережено. Станція перезапускається.</body></html>");
  delay(1000);
  ESP.restart();
}

static void startSetup() {
  WiFi.softAP(SETUP_AP_NAME, SETUP_AP_PASS, ESPNOW_CHANNEL);
  server.on("/", showForm);
  server.on("/save", HTTP_POST, saveForm);
  server.begin();
  setupMode = true;
  Serial.printf("Налаштування Wi-Fi: мережа %s, сторінка http://%s\n",
                SETUP_AP_NAME, WiFi.softAPIP().toString().c_str());
}

void networkBegin() {
  WiFi.mode(WIFI_AP_STA);
  if (strlen(settings.wifiName) > 0) {
    Serial.printf("Підключення до %s", settings.wifiName);
    WiFi.begin(settings.wifiName, settings.wifiPass);
    for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) {   // до 15 с
      delay(500);
      Serial.print(".");
    }
    Serial.println();
  }
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.mode(WIFI_STA);                  // власна мережа не потрібна
    Serial.printf("Wi-Fi: %s, IP %s, канал %d\n", settings.wifiName,
                  WiFi.localIP().toString().c_str(), WiFi.channel());
    configTzTime(TZ_INFO, NTP_SERVER);    // час з інтернету
  } else {
    setenv("TZ", TZ_INFO, 1);             // часовий пояс знадобиться пізніше
    tzset();
    startSetup();
  }
  esp_wifi_set_ps(WIFI_PS_NONE);          // без енергозбереження, інакше ESP-NOW губить пакети
}

void networkLoop() {
  if (setupMode) server.handleClient();
}

bool networkOnline() { return WiFi.status() == WL_CONNECTED; }
bool networkSetupMode() { return setupMode; }

void networkSyncTime() {
  if (networkOnline()) configTzTime(TZ_INFO, NTP_SERVER);
}

void networkForget() {
  settings.wifiName[0] = 0;
  settings.wifiPass[0] = 0;
  settingsSave();
  ESP.restart();
}
