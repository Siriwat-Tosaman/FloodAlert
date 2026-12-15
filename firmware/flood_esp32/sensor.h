// sensor.h อ่านเซนเซอร์อัลตราโซนิกแบบไม่บล็อกซีพียูด้วยอินเทอร์รัปต์ขา ECHO
#pragma once

void  sensorBegin();
bool  sensorPoll(float &distOut, float rawOut[5] = nullptr); // คืน true ทุกๆ ~500 ms เมื่อเก็บครบ 5 ค่า
float readDistanceCm(float rawOut[5] = nullptr);             // ฟังก์ชันสำรองกรณีเรียกแบบเดิม
