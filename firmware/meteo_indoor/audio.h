#pragma once

extern const char *const melodyNames[];   // назви мелодій для меню
#define MELODY_COUNT 3

void audioBegin();
void audioTone(int hz, int ms);     // один тон з гучністю з налаштувань
void audioMelody(int number);       // зіграти мелодію (~1-2 с)
