// sensor.h  ส่วนอ่านเซนเซอร์อัลตราโซนิก (HC-SR04 / JSN-SR04T) ฟังก์ชันที่ไฟล์อื่นเรียกใช้ได้
#pragma once
void  sensorBegin();
float readDistanceCm();   // คืนค่า -1 ถ้าอ่านไม่ได้
