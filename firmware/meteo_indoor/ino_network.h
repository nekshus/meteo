#pragma once

void networkBegin();       // підключитися до домашнього Wi-Fi або увімкнути налаштування
void networkLoop();        // обслуговувати сторінку налаштування
bool networkOnline();      // чи є домашній Wi-Fi
bool networkSetupMode();   // чи відкрита мережа налаштування
void networkSyncTime();    // запросити час у NTP-сервера
void networkForget();      // забути мережу і перезапуститися
