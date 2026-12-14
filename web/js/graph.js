// graph.js  กราฟระดับน้ำย้อนหลังพร้อมเส้นเกณฑ์เตือน ใช้ไลบรารี Chart.js (js/chart.umd.js เก็บไว้ในเครื่อง ไม่ต้องต่ออินเทอร์เน็ต)
// สร้างกราฟระดับน้ำพร้อมเส้นเกณฑ์เตือน
<<<<<<< HEAD
// สร้างกราฟบน canvas ที่ส่งเข้ามา แล้วคืนออบเจกต์ที่มีเมธอด update() ไว้เรียกวาดใหม่
// maxPoints = จำนวนจุดล่าสุดที่แสดง (เว็บ 90, แอป 60)
function createLevelChart(canvas, maxPoints = 90) {
=======
function createLevelChart(canvas, maxPoints = 240) {
>>>>>>> aa445544418533b5e97eaedde01115dd7c31ce16
  if (typeof Chart === 'undefined') return { update() {} };   // ไม่มีไลบรารีกราฟ ให้ส่วนอื่นยังทำงานต่อได้
  // กราฟเส้น 3 เส้น: ระดับน้ำ (น้ำเงิน มีพื้นที่ใต้เส้น), เส้นประเหลือง = เกณฑ์เฝ้าระวัง, เส้นประแดง = เกณฑ์อันตราย
  // ปิดแอนิเมชัน (animation: false) เพราะอัปเดตถี่ทุก 2 วินาที
  const chart = new Chart(canvas, {
    type: 'line',
    data: { labels: [], datasets: [
      { label: 'ระดับน้ำ (cm)', data: [], borderColor: '#0b5ed7', backgroundColor: '#0b5ed722', fill: true, tension: .3, pointRadius: 0 },
      { label: 'เฝ้าระวัง', data: [], borderColor: '#eab308', borderDash: [6, 4], pointRadius: 0 },
      { label: 'อันตราย',  data: [], borderColor: '#dc2626', borderDash: [6, 4], pointRadius: 0 }
    ]},
    options: { animation: false, scales: { y: { min: 0 }, x: { ticks: { maxTicksLimit: 6 } } } }
  });
  return {
    // ดึงข้อมูลล่าสุดจาก Flood.hist มาใส่กราฟ (เส้นเกณฑ์ใช้ค่า W และ D ปัจจุบัน) แล้ววาดใหม่
    update() {
      const h = Flood.hist.slice(-maxPoints), d = chart.data;
      d.labels = h.map(p => fmtTime(p.t));
      d.datasets[0].data = h.map(p => p.v);
      d.datasets[1].data = h.map(() => Flood.cfg.W);
      d.datasets[2].data = h.map(() => Flood.cfg.D);
      chart.update();
    }
  };
}