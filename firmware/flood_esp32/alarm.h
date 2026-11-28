#pragma once
enum WaterStatus { STATUS_OK, STATUS_WARN, STATUS_DANGER, STATUS_ERROR };  // ERROR = เซนเซอร์ผิดปกติ

WaterStatus statusOf(float level);
const char* statusName(WaterStatus s);
void alarmBegin();
void alarmUpdate(WaterStatus s);   // เรียกทุก READ_INTERVAL_MS
