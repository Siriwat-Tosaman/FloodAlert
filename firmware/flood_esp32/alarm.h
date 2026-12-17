#pragma once
#include <Arduino.h>
#include "config.h"

void alarmInit();
void alarmResetLatch();
StatusCode alarmEvaluate(float levelCm, float rateCmMin, bool isFault, bool &outRapid);
void alarmTick(StatusCode st);
const char* statusToStr(StatusCode st);
