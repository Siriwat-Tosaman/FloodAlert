// app-main.js — ควบคุมหน้าเว็บแอปมือถือ 4 แท็บ มาตรวัดวงกลม การสั่นแจ้งเตือน และส่งออก CSV (v4.1)
const graph = createLevelChart(byId('chart'), 210);
let prevSeverity = 0;

const GAUGE_COLORS = {
  normal:   '#16a34a',
  watch:    '#d97706',
  warning:  '#ea580c',
  critical: '#dc2626',
  fault:    '#64748b',
  unknown:  '#94a3b8'
};

qsa('.app-bottom-nav button').forEach(btn => {
  btn.addEventListener('click', () => {
    const target = btn.dataset.s;
    qsa('.app-bottom-nav button').forEach(b => b.classList.toggle('on', b === btn));
    qsa('.scr').forEach(scr => scr.classList.toggle('on', scr.id === 's-' + target));
    if (target === 'graph') {
      requestAnimationFrame(() => {
        graph.resize();
        graph.update();
      });
    }
  });
});

function renderAppLog() {
  const wrap = byId('log');
  if (Flood.log.length === 0) {
    wrap.innerHTML = '<div class="box app-muted-p" style="text-align:center">ยังไม่มีประวัติการแจ้งเตือน</div>';
    return;
  }

  wrap.innerHTML = Flood.log.slice(0, 30).map(r => {
    const lvlTxt = r.level == null ? '--' : r.level.toFixed(1) + ' cm';
    const note = r.rapid
      ? 'น้ำขึ้นเร็ว (ยกระดับ +1 ขั้น)'
      : (r.s === 'fault' ? 'ตรวจสอบหัววัดและสายสัญญาณ' : 'เปลี่ยนระดับตามเกณฑ์');
    return `<div class="box" style="margin-bottom:10px">
      <div class="row" style="margin-bottom:6px">
        <span class="status-badge sm status-${r.s}">${STATUS_ICON[r.s] || ''}<span>${Flood.TXT[r.s]}</span></span>
        <span class="num" style="font-size:12.5px;color:#64748b">${fmtTime(r.t)}</span>
      </div>
      <div class="row">
        <span style="font-size:13.5px;color:#475569">${note}</span>
        <strong class="num">${lvlTxt}</strong>
      </div>
    </div>`;
  }).join('');
}

function triggerPhoneAlert(s) {
  const rank = Flood.RANK[s] ?? 0;
  if (rank > prevSeverity && rank >= 1) {
    if (navigator.vibrate) {
      navigator.vibrate(s === 'critical' ? [300, 120, 300, 120, 400] : [200, 100, 200]);
    }
    if ('Notification' in window && Notification.permission === 'granted') {
      const body = s === 'fault'
        ? 'เซนเซอร์อัลตราโซนิกขัดข้อง กรุณาตรวจสอบสายสัญญาณ'
        : `ระดับน้ำปัจจุบัน ${Flood.level.toFixed(1)} cm (${Flood.TXT[s]})`;
      try { new Notification('FloodAlert แจ้งเตือนระดับน้ำ', { body }); } catch {}
    }
  }
  prevSeverity = Math.max(0, rank);
}

Simulator.onStateChange = running => {
  byId('simBtn').textContent = running ? '\u23F9 หยุดจำลอง' : '\u25B6 น้ำท่วมฉับพลัน';
};

Flood.onUpdate(({ changed }) => {
  const s = Flood.status || 'normal';
  const c = Flood.cfg;
  const special = Flood.isSpecial();
  const maxL = Simulator.maxLevel();

  byId('lvl').textContent = special ? '--' : Flood.level.toFixed(1);
  const stEl = byId('st');
  stEl.className = 'status-badge lg status-' + s;
  stEl.innerHTML = (STATUS_ICON[s] || '') + '<span>' + Flood.TXT[s] + '</span>';

  byId('rapidTxt').classList.toggle('show', Flood.rapid && !special);

  qsa('.js-w-txt').forEach(e => { e.textContent = c.W; });
  qsa('.js-d-txt').forEach(e => { e.textContent = c.D; });
  qsa('.js-c-txt').forEach(e => { e.textContent = c.C; });

  const pct = special ? 100 : Math.min(100, Math.max(0, (Flood.level / maxL) * 100));
  const col = GAUGE_COLORS[s] || '#16a34a';
  byId('gauge').style.background = `conic-gradient(${col} ${pct * 3.6}deg, #e2e8f0 0deg)`;

  byId('sl').max = maxL;
  byId('appMaxLbl').textContent = maxL;
  if (!special) byId('sl').value = Flood.level;

  byId('demo').style.display = c.mode === 'demo' ? '' : 'none';
  byId('faultBtn').textContent = s === 'fault' ? 'คืนสถานะเซนเซอร์ปกติ' : 'ทดสอบเซนเซอร์ขัดข้อง (Fault)';

  if (changed) {
    renderAppLog();
    triggerPhoneAlert(s);
  }
});

byId('sl').addEventListener('input', e => Simulator.set(e.target.value));
byId('simBtn').addEventListener('click', () => {
  Simulator.flashFlood(v => { byId('sl').value = v; });
});
byId('resetBtn').addEventListener('click', () => Simulator.set(0));
byId('faultBtn').addEventListener('click', () => {
  Simulator.stop();
  if (Flood.status === 'fault') Flood.setLevel(0);
  else Flood.setState('fault');
});

byId('notiBtn').addEventListener('click', async () => {
  if (!('Notification' in window)) {
    alert('เบราว์เซอร์นี้ไม่รองรับการแจ้งเตือนผ่านระบบ');
    return;
  }
  const perm = await Notification.requestPermission();
  byId('notiBtn').textContent = perm === 'granted'
    ? 'เปิดรับการแจ้งเตือนแล้ว'
    : 'ไม่ได้รับสิทธิ์การแจ้งเตือน';
});

byId('saveBtn').addEventListener('click', () => {
  const fb = byId('formFeedback');
  const c = SettingsForm.read();
  const err = SettingsForm.validate(c);
  if (err) return showFormFeedback(fb, 'error', err);

  Flood.saveConfig(c);
  SettingsForm.fill(Flood.cfg);
  graph.update();
  showFormFeedback(fb, 'ok', 'บันทึกค่าตั้งเรียบร้อยแล้ว');
});

byId('defaultBtn').addEventListener('click', () => {
  const d = Config.defaults;
  Flood.saveConfig({ ...d });
  SettingsForm.fill(Flood.cfg);
  graph.update();
  showFormFeedback(
    byId('formFeedback'),
    'ok',
    `คืนค่าเริ่มต้น (H=${d.H}, W=${d.W}, D=${d.D}, C=${d.C} cm) แล้ว`
  );
});

byId('csvBtn').addEventListener('click', () => Flood.exportCSV());

SettingsForm.fill(Flood.cfg);
renderAppLog();
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);

Flood.start(ok => {
  graph.update();
  byId('rate').textContent = Flood.rateValue().toFixed(1) + ' cm/นาที';
  byId('upd').textContent = fmtTime(new Date());

  const conn = byId('conn');
  if (Flood.cfg.mode === 'demo') {
    conn.textContent = '\u25CF โหมดจำลอง';
    conn.classList.remove('offline');
  } else if (ok) {
    conn.textContent = '\u25CF ออนไลน์';
    conn.classList.remove('offline');
    SettingsForm.fill(Flood.cfg);
  } else {
    conn.textContent = '\u25CF ออฟไลน์';
    conn.classList.add('offline');
  }
});
