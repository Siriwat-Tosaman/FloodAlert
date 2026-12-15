// alarm.h จำแนกสถานะแจ้งเตือน 4 ระดับ พร้อมแถบกันแกว่งและตัวคุมจังหวะแม่นยำ
#pragma once

enum WaterStatus {
  STATUS_NORMAL = 0,
  STATUS_WATCH,
  STATUS_WARNING,
  STATUS_CRITICAL,
  STATUS_FAULT
};

WaterStatus classifyStatus(float level, float rate);
const char* statusName(WaterStatus s);
void alarmBegin();
void alarmUpdate(WaterStatus s);
