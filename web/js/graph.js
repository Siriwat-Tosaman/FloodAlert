// graph.js วาดกราฟระดับน้ำพร้อมเส้นประเกณฑ์ทั้ง 3 เส้น (เฝ้าระวัง W, เตือนภัย D, วิกฤต C)
function createLevelChart(canvas, maxPoints = 240) {
  if (typeof Chart === 'undefined') return { update() {} };
  const chart = new Chart(canvas, {
    type: 'line',
    data: {
      labels: [],
      datasets: [
        { label: 'ระดับน้ำ (cm)', data: [], borderColor: '#0b5ed7', backgroundColor: '#0b5ed722', fill: true, tension: .3, pointRadius: 0 },
        { label: 'เฝ้าระวัง (W)', data: [], borderColor: '#eab308', borderDash: [6, 4], pointRadius: 0 },
        { label: 'เตือนภัย (D)',  data: [], borderColor: '#ea580c', borderDash: [6, 4], pointRadius: 0 },
        { label: 'วิกฤต (C)',     data: [], borderColor: '#dc2626', borderDash: [4, 3], pointRadius: 0 }
      ]
    },
    options: { animation: false, scales: { y: { min: 0 }, x: { ticks: { maxTicksLimit: 6 } } } }
  });
  return {
    update() {
      const h = Flood.hist.slice(-maxPoints), d = chart.data, c = Flood.cfg;
      d.labels = h.map(p => fmtTime(p.t));
      d.datasets[0].data = h.map(p => p.v);
      d.datasets[1].data = h.map(() => c.W);
      d.datasets[2].data = h.map(() => c.D);
      d.datasets[3].data = h.map(() => c.C);
      chart.update();
    }
  };
}
