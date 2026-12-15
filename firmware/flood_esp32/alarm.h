// alarm.h จำแนกสถานะแจ้งเตือน 4 ระดับ เงื่อนไขน้ำขึ้นเร็ว และสถานะเครื่องขัดข้อง (Fault)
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
void alarmUpdate(WaterStatus s); // เรียกทุกรอบของ loop() เพื่อคุมจังหวะไฟกะพริบและเสียงให้แม่นยำ
