// utils.js  ฟังก์ชันช่วยขนาดเล็กที่ทุกไฟล์ใช้ร่วมกัน
// ต้องโหลดเป็นไฟล์แรก (ก่อน config.js และไฟล์อื่น) เพราะไฟล์อื่นเรียกใช้ $ และ fmtTime
// ฟังก์ชันช่วยที่ใช้ทั่วทั้งโปรเจกต์
// $('id') ดึง element เดียวด้วย id   |   $('.class') หรือ $('nav a') ดึงหลาย element ด้วย selector
const $ = s => /[.#\s\[>:]/.test(s) ? document.querySelectorAll(s) : document.getElementById(s);
// แปลงเวลา (ออบเจกต์ Date) เป็นข้อความเวลาแบบไทย เช่น 14:32:05 ใช้แสดงในตารางและแกนเวลาของกราฟ
const fmtTime = d => d.toLocaleTimeString('th-TH');

// สร้างไฟล์ CSV แล้วสั่งดาวน์โหลดผ่านเบราว์เซอร์ (ไม่ต้องใช้เซิร์ฟเวอร์)
// filename = ชื่อไฟล์, rows = อาเรย์ของแถว เช่น [['time','level_cm'], ['14:32:05','12.3']]
function downloadCSV(filename, rows) {
  const text = '\ufeff' + rows.map(r => r.join(',')).join('\n'); // \ufeff ให้ Excel อ่านภาษาไทยได้
  const a = document.createElement('a');
  const url = URL.createObjectURL(new Blob([text], { type: 'text/csv' }));
  a.href = url;
  a.download = filename;
  document.body.appendChild(a);
  a.click();
  a.remove();
  // คืนหน่วยความจำ ไม่ให้รั่วเมื่อกดหลายครั้ง (หน่วงนิดหนึ่งให้เบราว์เซอร์เริ่มดาวน์โหลดก่อน)
  setTimeout(() => URL.revokeObjectURL(url), 1000);
}