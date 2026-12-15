// app-main.js — ควบคุมเว็บแอปบนสมาร์ตโฟน มาตรวัดวงกลม การสั่นแจ้งเตือน และ Web Notification
const graph = createLevelChart(byId('chart'), 120);

qsa('.app-bottom-nav button').forEach(b => {
  b.addEventListener('click', () => {
    const tab = b.dataset.s;
    qsa('.app-bottom-nav button').forEach(x => x.classList.toggle('on', x === b));
    qsa('.scr').forEach(s => s.classList.toggle('on', s.id === 's-' + tab));
    if (tab === 'graph') {
      requestAnimationFrame(() => {
        graph.resize();
        graph.update();
      });
    }
  });
});

function notify(s) {
  if (navigator.vibrate) {
    try {
      navigator.vibrate(
        s === 'critical' ? [500, 150, 500, 150, 500]
        : s === 'warning' ? [350, 150, 350]
        : [250]
      );
    } catch {}
  }
  if ('Notification' in window && Notification.permission === 'granted') {
    const body = s === 'fault'
      ? 'กรุณาตรวจสอบเซนเซอร์และสายสัญญาณ'
      : 'ระดับน้ำ ' + Flood.level.toFixed(1) + ' cm';
    try {
      new Notification('FloodAlert: ' + Flood.TXT[s], { body });
    } catch {}
  }
}

byId('notiBtn').addEventListener('click', () => {
  const btn = byId('notiBtn');
  if (!('Notification' in window)) {
    btn.textContent = 'เครื่องนี้ไม่รองรับ Web Notification';
    return;
  }
  Notification.requestPermission().then(p => {
    btn.textContent = p === 'granted' ? 'เปิดการแจ้งเตือนเรียบร้อยแล้ว' : 'ไม่ได้รับอนุญาตให้แจ้งเตือน';
  }).catch(() => {
    btn.textContent = 'ไม่สามารถขอสิทธิ์แจ้งเตือนในเบราว์เซอร์นี้ได้';
  });
});

function renderLog() {
  const box = byId('log');
  if (Flood.log.length === 0) {
    box.innerHTML = '<div class="box empty-state">ยังไม่มีรายการแจ้งเตือน</div>';
    return;
  }

  box.innerHTML = Flood.log.map(x => {
    const lvlTxt = x.level == null ? 'ไม่มีค่าระดับน้ำ' : `ระดับน้ำ ${x.level.toFixed(1)} cm`;
    const rapidTag = x.rapid ? ' &bull; น้ำขึ้นเร็ว' : '';
    return `<div class="item" style="border-left-color:${Flood.COLOR[x.s]}">
      <div class="item-title">${Flood.TXT[x.s]}</div>
      <div class="item-meta num">${fmtTime(x.t)} &bull; ${lvlTxt}${rapidTag}</div>
    </div>`;
  }).join('');
}

Simulator.onStateChange = running => {
  byId('simBtn').textContent = running ? '\u23F9 หยุดจำลอง' : '\u25B6 น้ำท่วมฉับพลัน';
};

Flood.onUpdate(({ changed, prev }) => {
  const s = Flood.status || 'normal';
  const c = Flood.cfg;
  const g = byId('gauge');
  const special = Flood.isSpecial();

  byId('lvl').textContent = special ? '--' : Flood.level.toFixed(1);
  g.style.setProperty('--p', special ? 0 : Math.min((Flood.level / c.H) * 100, 100));
  g.style.setProperty('--c', Flood.COLOR[s]);

  qsa('.js-w-txt').forEach(e => { e.textContent = c.W; });
  qsa('.js-d-txt').forEach(e => { e.textContent = c.D; });
  qsa('.js-c-txt').forEach(e => { e.textContent = c.C; });

  const stEl = byId('st');
  stEl.className = 'status-badge lg status-' + s;
  stEl.innerHTML = (STATUS_ICON[s] || '') + '<span>' + Flood.TXT[s] + '</span>';

  byId('rapidTxt').classList.toggle('show', Flood.rapid && !special);

  byId('sl').max = Simulator.maxLevel();
  if (!special) byId('sl').value = Flood.level;

  byId('demo').style.display = c.mode === 'demo' ? '' : 'none';
  byId('faultBtn').textContent = s === 'fault' ? 'คืนสถานะเซนเซอร์ปกติ' : 'ทดสอบเซนเซอร์ขัดข้อง (Fault)';

  if (changed) {
    if (prev && Flood.RANK[s] > Flood.RANK[prev]) notify(s);
    renderLog();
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

byId('csvBtn').addEventListener('click', () => Flood.exportCSV());

byId('saveBtn').addEventListener('click', () => {
  const fb = byId('formFeedback');
  const c = SettingsForm.read();
  const err = SettingsForm.validate(c);
  if (err) return showFormFeedback(fb, 'error', err);

  Flood.saveConfig(c);
  SettingsForm.fill(Flood.cfg);
  showFormFeedback(fb, 'ok', 'บันทึกค่าตั้งและซิงก์กับระบบเรียบร้อยแล้ว');
});

byId('defaultBtn').addEventListener('click', () => {
  Flood.saveConfig({ ...Config.defaults });
  SettingsForm.fill(Flood.cfg);
  showFormFeedback(byId('formFeedback'), 'ok', 'คืนค่าเริ่มต้น (H=90, W=10, D=20, C=30 cm) แล้ว');
});

SettingsForm.fill(Flood.cfg);
renderLog();
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);

Flood.start(ok => {
  graph.update();
  byId('rate').textContent = Flood.rateValue().toFixed(1) + ' cm/นาที';
  byId('upd').textContent = fmtTime(new Date());

  const c = Flood.cfg;
  if (c.mode === 'demo') {
    byId('conn').textContent = '\u25CF โหมดจำลอง';
  } else if (ok) {
    byId('conn').textContent = '\u25CF ' + c.ip;
    SettingsForm.fill(c);
  } else {
    byId('conn').textContent = '\u26A0 ออฟไลน์';
  }
});
