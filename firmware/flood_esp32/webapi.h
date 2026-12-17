#pragma once
#include <Arduino.h>
#include "config.h"

struct LiveState {
  float      levelCm;
  float      distCm;
  float      rateCmMin;
  StatusCode status;
  bool       rapid;
  bool       hasReading;
};

extern LiveState liveState;

void webInit(void (*onSettingsChanged)());
void webTick();
