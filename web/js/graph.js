// สร้างกราฟระดับน้ำพร้อมเส้นเกณฑ์เตือน
function createLevelChart(canvas, maxPoints = 240) {
  if (typeof Chart === 'undefined') return { update() {} };   // ไม่มีไลบรารีกราฟ ให้ส่วนอื่นยังทำงานต่อได้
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