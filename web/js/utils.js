// ฟังก์ชันช่วยที่ใช้ทั่วทั้งโปรเจกต์
const $  = id  => document.getElementById(id);
const $ = sel => document.querySelectorAll(sel);
const fmtTime = d => d.toLocaleTimeString('th-TH');

function downloadCSV(filename, rows) {
  const text = '\ufeff' + rows.map(r => r.join(',')).join('\n'); // \ufeff ให้ Excel อ่านภาษาไทยได้
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([text], { type: 'text/csv' }));
  a.download = filename;
  a.click();
}