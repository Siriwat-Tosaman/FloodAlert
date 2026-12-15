// web-main.js ควบคุมหน้าเว็บ 5 หน้า ถังน้ำ 3 เส้นเกณฑ์ และไฟ LED จำลอง 4 ระดับ + สถานะเครื่องขัดข้อง
function route() {
  const ids = [...$('.page')].map(e => e.id), h = location.hash.slice(1);
  const p = ids.includes(h) ? h : 'home';
  $('.page').forEach(e => e.classList.toggle('on', e.id === p));
  $('nav a').forEach(a => a.classList.toggle('on', a.dataset.p === p));
}
window.addEventListener('hashchange', route);

const graph = createLevelChart($('chart'));

function renderLog() {
  $('log').innerHTML = Flood.log.map(r =>
    `<tr><td>${fmtTime(r.t)}</td><td>${r.level.toFixed(1)} cm</td><td>${Flood.TXT[r.s]}${r.rapid ? ' ⚡' : ''}</td></tr>`).join('');
}

function updateLeds(s) {
  const [g, y, r] = [...$('.led')];
  [g, y, r].forEach(el => el.className = el.className.replace(/\b(lit|fast-blink|alt-a|alt-b)\b/g, '').trim());
  if (s === 'normal')   g.classList.add('lit');
  if (s === 'watch')    y.classList.add('lit');
  if (s === 'warning')  r.classList.add('lit');
  if (s === 'critical') r.classList.add('lit', 'fast-blink');
  if (s === 'fault')    { y.classList.add('alt-a'); r.classList.add('alt-b'); }
}

Flood.onUpdate(({ changed }) => {
  const s = Flood.status, c = Flood.cfg, special = Flood.isSpecial();
  $('.sLvl').forEach(e => e.textContent = special ? '--' : Flood.level.toFixed(1));
  $('.sBadge').forEach(e => { e.className = 'badge sBadge ' + s; e.textContent = Flood.TXT[s]; });
  $('rapidTxt').style.display = Flood.rapid && !special ? 'inline-block' : 'none';

  $('water').style.height = special ? '0%' : Math.min(Flood.level / c.H * 100, 100) + '%';
  $('mW').style.bottom = (c.W / c.H * 100) + '%';
  $('mD').style.bottom = (c.D / c.H * 100) + '%';
  $('mC').style.bottom = (c.C / c.H * 100) + '%';
  $('slider').max = Simulator.maxLevel();

  updateLeds(s);
  $('demoBox').style.display = c.mode === 'demo' ? '' : 'none';
  if (changed) renderLog();
});

$('slider').oninput = e => Simulator.set(e.target.value);
$('simBtn').onclick = () => Simulator.flashFlood(v => $('slider').value = v);

$('saveBtn').onclick = () => {
  const c = SettingsForm.read(), err = SettingsForm.validate(c);
  if (err) return alert(err);
  Flood.saveConfig(c);
  SettingsForm.fill(Flood.cfg);
  $('saved').textContent = '✅ บันทึกแล้ว';
  setTimeout(() => $('saved').textContent = '', 2000);
};

// ส่งออกข้อมูล CSV สูงสุด 720 จุด พร้อมวันที่ เวลา ระดับน้ำ อัตราน้ำขึ้น และสถานะ
$('csvBtn').onclick = () => downloadCSV('floodalert-history.csv',
  [['date', 'time', 'level_cm', 'rate_cm_min', 'status'],
   ...Flood.hist.map(h => [h.t.toLocaleDateString('th-TH'), fmtTime(h.t), h.v.toFixed(1), (h.r || 0).toFixed(1), h.s])]);

SettingsForm.fill(Flood.cfg);
route();
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);
Flood.start(ok => {
  graph.update();
  $('rate').textContent = Flood.rateValue().toFixed(1);
  $('upd').textContent = fmtTime(new Date());
  const c = Flood.cfg;
  $('modeTxt').textContent = c.mode === 'demo' ? 'จำลอง'
    : ok ? 'เชื่อมต่อ ' + c.ip : '⚠️ เชื่อมต่อ ' + c.ip + ' ไม่ได้';
});
