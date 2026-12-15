// sensor.h ส่วนอ่านเซนเซอร์อัลตราโซนิกและคืนค่าดิบ 5 ครั้งสำหรับการทดลองที่ 4
#pragma once
void  sensorBegin();
float readDistanceCm(float rawOut[5] = nullptr); // คืนค่า -1 ถ้าอ่านค่าในเกณฑ์ได้น้อยกว่า 3 ครั้ง
