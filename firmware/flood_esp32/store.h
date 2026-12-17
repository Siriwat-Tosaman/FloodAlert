#pragma once
#include <Arduino.h>

struct AppConfig {
  float H;
  float W;
  float D;
  float C;
};

extern AppConfig cfg;

void storeLoad();
bool storeSave(float h, float w, float d, float c);
