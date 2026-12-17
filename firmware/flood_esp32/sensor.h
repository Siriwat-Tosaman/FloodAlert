#pragma once
#include <Arduino.h>
#include "config.h"

void sensorInit();
bool sensorPoll(float &outMedianDistCm, float outRaw5[PING_COUNT]);
