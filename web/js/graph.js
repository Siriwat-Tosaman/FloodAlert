// graph.js — กราฟแนวโน้มระดับน้ำเทียบเส้นเกณฑ์ W, D, C ปรับสเกลแกน Y อัตโนมัติตามโมเดล
function createLevelChart(canvasEl, heightPx) {
  if (!canvasEl || typeof Chart === 'undefined') {
    return { update() {}, resize() {} };
  }
  if (heightPx) canvasEl.parentElement.style.minHeight = heightPx + 'px';

  const dashLong = Array.of(6, 4);
  const dashShort = Array.of(4, 4);

  const chart = new Chart(canvasEl.getContext('2d'), {
    type: 'line',
    data: {
      labels: [],
      datasets: [
        {
          label: 'ระดับน้ำ (cm)',
          data: [],
          borderColor: '#0284c7',
          backgroundColor: 'rgba(2, 132, 199, 0.12)',
          borderWidth: 2.5,
          pointRadius: 0,
          tension: 0.25,
          fill: true
        },
        {
          label: 'เฝ้าระวัง (W)',
          data: [],
          borderColor: '#d97706',
          borderWidth: 1.5,
          borderDash: dashLong,
          pointRadius: 0,
          fill: false
        },
        {
          label: 'เตือนภัย (D)',
          data: [],
          borderColor: '#ea580c',
          borderWidth: 1.5,
          borderDash: dashLong,
          pointRadius: 0,
          fill: false
        },
        {
          label: 'วิกฤต (C)',
          data: [],
          borderColor: '#dc2626',
          borderWidth: 1.8,
          borderDash: dashShort,
          pointRadius: 0,
          fill: false
        }
      ]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      animation: false,
      interaction: { mode: 'index', intersect: false },
      plugins: {
        legend: {
          position: 'top',
          labels: { usePointStyle: true, boxWidth: 10, font: { family: "'IBM Plex Sans Thai', sans-serif", size: 12 } }
        }
      },
      scales: {
        x: {
          ticks: { maxTicksLimit: 7, font: { family: "'JetBrains Mono', monospace", size: 11 } },
          grid: { display: false }
        },
        y: {
          min: 0,
          suggestedMax: 12,
          title: { display: true, text: 'ระดับน้ำ (cm)', font: { family: "'IBM Plex Sans Thai', sans-serif", size: 12 } },
          ticks: { font: { family: "'JetBrains Mono', monospace", size: 11 } }
        }
      }
    }
  });

  return {
    update() {
      const pts = Flood.hist.slice(-90);
      const c = Flood.cfg;
      const n = pts.length;
      const [dsLevel, dsW, dsD, dsC] = chart.data.datasets;

      chart.data.labels = pts.map(p => fmtTime(p.t));
      dsLevel.data = pts.map(p => p.v);
      dsW.data = Array(n).fill(c.W);
      dsD.data = Array(n).fill(c.D);
      dsC.data = Array(n).fill(c.C);
      dsW.label = `เฝ้าระวัง (${c.W} cm)`;
      dsD.label = `เตือนภัย (${c.D} cm)`;
      dsC.label = `วิกฤต (${c.C} cm)`;

      chart.options.scales.y.suggestedMax = Math.max(Math.ceil(c.C * 1.3), 12);
      chart.update('none');
    },
    resize() {
      chart.resize();
    }
  };
}
