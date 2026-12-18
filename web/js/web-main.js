// web-main.js — ควบคุมหน้าเว็บไซต์หลัก 5 หน้า ถังน้ำจำลอง ไฟ LED 3 ดวง และการส่งออกไฟล์ CSV (v4.1)
const graph = createLevelChart(byId('chart'), 240);

function route() {
  const pages = qsa('.web-page');
  const ids = pages.map(e => e.id);
  const h = location.hash.slice(1);
  const p = ids.includes(h) ? h : 'home';

  pages.forEach(e => e.classList.toggle('on', e.id === p));
  qsa('.nav-tab').forEach(a => a.classList.toggle('on', a.dataset.p === p));

  if (p === 'hist') {
    requestAnimationFrame(() => {
      graph.resize();
      graph.update();
    });
  }
}
window.addEventListener('hashchange', route);

function updateLeds(s) {
  const g = byId('ledG');
  const y = byId('ledY');
  const r = byId('ledR');
  [g, y, r].forEach(el => {
    el.className = el.className.replace(/\b(lit|fast-blink|alt-a|alt-b)\b/g, '').trim();
  });

  if (s === 'normal')   g.classList.add('lit');
  if (s === 'watch')    y.classList.add('lit');
  if (s === 'warning')  r.classList.add('lit');
  if (s === 'critical') r.classList.add('lit', 'fast-blink');
  if (s === 'fault') {
    y.classList.add('alt-a');
    r.classList.add('alt-b');
  }
  byId('buzzerDesc').textContent = 'บัซเซอร์ (GPIO 14): ' + (Flood.BUZZER_TXT[s] || '-');
}

function renderLog() {
  const tbody = byId('log');
  if (Flood.log.length === 0) {
    tbody.innerHTML = '<tr><td colspan="4" class="empty-state">ยังไม่มีประวัติการเปลี่ยนสถานะ</td></tr>';
    return;
  }

  tbody.innerHTML = Flood.log.map(r => {
    const lvlTxt = r.level == null ? '--' : r.level.toFixed(1);
    const noteTxt = r.rapid
      ? 'น้ำขึ้นเร็ว (ยกระดับ +1 ขั้น)'
      : (r.s === 'fault' ? 'ตรวจสอบสายสัญญาณและหัววัด' : 'ตามเกณฑ์ระดับน้ำ');
    return `<tr>
      <td class="num">${fmtTime(r.t)}</td>
      <td class="text-right num"><strong>${lvlTxt}</strong></td>
      <td><span class="status-badge sm status-${r.s}">${STATUS_ICON[r.s] || ''}<span>${Flood.TXT[r.s]}</span></span></td>
      <td class="log-note">${noteTxt}</td>
    </tr>`;
  }).join('');
}

Simulator.onStateChange = running => {
  byId('simBtn').textContent = running ? '\u23F9 หยุดการจำลอง' : '\u25B6 จำลองน้ำท่วมฉับพลัน';
};

Flood.onUpdate(({ changed }) => {
  const s = Flood.status || 'normal';
  const c = Flood.cfg;
  const special = Flood.isSpecial();

  qsa('.sLvl').forEach(e => { e.textContent = special ? '--' : Flood.level.toFixed(1); });
  byId('dist').textContent = special ? '--' : Math.max(0, c.H - Flood.level).toFixed(1);

  qsa('.js-h-txt').forEach(e => { e.textContent = c.H; });
  qsa('.js-w-txt').forEach(e => { e.textContent = c.W; });
  qsa('.js-d-txt').forEach(e => { e.textContent = c.D; });
  qsa('.js-c-txt').forEach(e => { e.textContent = c.C; });
  qsa('.js-d-minus').forEach(e => { e.textContent = Math.max(0, c.D - 0.1).toFixed(1); });
  qsa('.js-c-minus').forEach(e => { e.textContent = Math.max(0, c.C - 0.1).toFixed(1); });

  qsa('.sBadge').forEach(e => {
    e.className = 'status-badge lg sBadge status-' + s;
    e.innerHTML = (STATUS_ICON[s] || '') + '<span>' + Flood.TXT[s] + '</span>';
  });

  byId('rapidTxt').classList.toggle('show', Flood.rapid && !special);

  byId('water').style.height = special ? '0%' : Math.min((Flood.level / c.H) * 100, 100) + '%';
  const bz = byId('blindZone');
  if (bz) bz.style.height = Math.min((3 / c.H) * 100, 50) + '%';
  byId('mW').style.bottom = (c.W / c.H) * 100 + '%';
  byId('mD').style.bottom = (c.D / c.H) * 100 + '%';
  byId('mC').style.bottom = (c.C / c.H) * 100 + '%';

  const maxL = Simulator.maxLevel();
  byId('slider').max = maxL;
  byId('webMaxLbl').textContent = maxL;
  byId('webTickMax').textContent = maxL + ' cm';
  if (!special) byId('slider').value = Flood.level;

  byId('demoBox').style.display = c.mode === 'demo' ? '' : 'none';
  byId('faultBtn').textContent = s === 'fault' ? 'คืนสถานะเซนเซอร์ปกติ' : 'ทดสอบเซนเซอร์ขัดข้อง (Fault)';

  updateLeds(s);
  if (changed) renderLog();
});

byId('slider').addEventListener('input', e => Simulator.set(e.target.value));
byId('simBtn').addEventListener('click', () => {
  Simulator.flashFlood(v => { byId('slider').value = v; });
});
byId('resetBtn').addEventListener('click', () => Simulator.set(0));
byId('faultBtn').addEventListener('click', () => {
  Simulator.stop();
  if (Flood.status === 'fault') Flood.setLevel(0);
  else Flood.setState('fault');
});

byId('saveBtn').addEventListener('click', () => {
  const fb = byId('formFeedback');
  const c = SettingsForm.read();
  const err = SettingsForm.validate(c);
  if (err) return showFormFeedback(fb, 'error', err);

  Flood.saveConfig(c);
  SettingsForm.fill(Flood.cfg);
  graph.update();
  showFormFeedback(fb, 'ok', 'บันทึกการตั้งค่าและซิงก์เกณฑ์ทั้งระบบเรียบร้อยแล้ว');
});

byId('defaultBtn').addEventListener('click', () => {
  const d = Config.defaults;
  Flood.saveConfig({ ...d });
  SettingsForm.fill(Flood.cfg);
  graph.update();
  showFormFeedback(
    byId('formFeedback'),
    'ok',
    `คืนค่าเริ่มต้นชุดแบบจำลอง (H=${d.H}, W=${d.W}, D=${d.D}, C=${d.C} cm) แล้ว`
  );
});

byId('csvBtn').addEventListener('click', () => Flood.exportCSV());

SettingsForm.fill(Flood.cfg);
route();
renderLog();
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);

Flood.start(ok => {
  graph.update();
  byId('rate').textContent = Flood.rateValue().toFixed(1);
  byId('upd').textContent = fmtTime(new Date());

  const c = Flood.cfg;
  const dot = byId('globalDot');
  if (c.mode === 'demo') {
    dot.classList.remove('offline');
    byId('modeTxt').textContent = 'จำลอง (Demo)';
    byId('globalConnText').textContent = `FloodAlert v4.1 • โหมดจำลอง (H=${c.H}, W=${c.W}, D=${c.D}, C=${c.C} cm)`;
  } else if (ok) {
    dot.classList.remove('offline');
    byId('modeTxt').textContent = 'เชื่อมต่อ ' + c.ip;
    byId('globalConnText').textContent = `FloodAlert v4.1 • เชื่อมต่อ ESP32 (${c.ip})`;
    SettingsForm.fill(c);
  } else {
    dot.classList.add('offline');
    byId('modeTxt').textContent = 'ออฟไลน์ (' + c.ip + ')';
    byId('globalConnText').textContent = `FloodAlert v4.1 • ไม่สามารถเชื่อมต่อ ${c.ip}`;
  }
});
