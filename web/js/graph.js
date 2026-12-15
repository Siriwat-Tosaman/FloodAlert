// graph.js — วาดกราฟแนวโน้มระดับน้ำพร้อมเส้นประเกณฑ์ทั้ง 3 เส้น (เฝ้าระวัง W, เตือนภัย D, วิกฤต C)
function createLevelChart(canvas, maxPoints = 240) {
  if (!canvas || typeof Chart === 'undefined') {
    return {
      resize() {},
      update() {
        if (!canvas) return;
        const ctx = canvas.getContext('2d');
        if (!ctx) return;
        const w = canvas.clientWidth || 300;
        const h = canvas.clientHeight || 200;
        canvas.width = w;
        canvas.height = h;
        ctx.clearRect(0, 0, w, h);
        ctx.fillStyle = '#475569';
        ctx.font = '13px sans-serif';
        ctx.fillText('ไม่พบไลบรารีกราฟ (ตรวจสอบไฟล์ js/chart.umd.js) • ข้อมูลสะสม ' + Flood.hist.length + ' จุด', 12, 24);
      }
    };
  }

  const chart = new Chart(canvas, {
    type: 'line',
    data: {
      labels: [],
      datasets: [
        {
          label: 'ระดับน้ำ (cm)',
          data: [],
          borderColor: '#0284c7',
          backgroundColor: 'rgba(2, 132, 199, 0.14)',
          borderWidth: 2.5,
          fill: true,
          tension: 0.28,
          pointRadius: 0
        },
        {
          label: 'เฝ้าระวัง (W)',
          data: [],
          borderColor: '#ca8a04',
          borderWidth: 1.6,
          borderDash: [6, 4],
          pointRadius: 0,
          fill: false
        },
        {
          label: 'เตือนภัย (D)',
          data: [],
          borderColor: '#ea580c',
          borderWidth: 1.6,
          borderDash: [6, 4],
          pointRadius: 0,
          fill: false
        },
        {
          label: 'วิกฤต (C)',
          data: [],
          borderColor: '#dc2626',
          borderWidth: 1.8,
          borderDash: [4, 3],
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
          labels: {
            boxWidth: 14,
            font: { family: '"IBM Plex Sans Thai", "Prompt", sans-serif', size: 12 }
          }
        }
      },
      scales: {
        y: {
          min: 0,
          suggestedMax: 40,
          title: { display: true, text: 'ระดับน้ำ (cm)' }
        },
        x: {
          ticks: { maxTicksLimit: 6 }
        }
      }
    }
  });

  return {
    resize() {
      chart.resize();
    },
    update() {
      const h = Flood.hist.slice(-maxPoints);
      const d = chart.data;
      const c = Flood.cfg;
      d.labels = h.map(p => fmtTime(p.t));
      d.datasets[0].data = h.map(p => +p.v.toFixed(1));
      d.datasets[1].data = h.map(() => c.W);
      d.datasets[2].data = h.map(() => c.D);
      d.datasets[3].data = h.map(() => c.C);
      chart.options.scales.y.suggestedMax = Math.max(c.C + 10, 40);
      chart.update();
    }
  };
}
