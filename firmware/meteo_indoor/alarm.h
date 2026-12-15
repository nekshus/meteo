#pragma once
#include "buttons.h"

void alarmBegin();           // створити екран будильника
void alarmLoop();            // перевірити час, грати мелодію (викликати в loop)
bool alarmRinging();         // чи дзвонить зараз
void alarmKey(Button b);     // S1 = відкласти, S2/S3 = вимкнути
