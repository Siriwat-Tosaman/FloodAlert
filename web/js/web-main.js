// ---------- เปลี่ยนหน้า ----------
function route() {
  const ids = [...$('.page')].map(e => e.id), h = location.hash.slice(1);
  const p = ids.includes(h) ? h : 'home';   // hash ที่ไม่รู้จักให้กลับหน้าแรก
  $('.page').forEach(e => e.classList.toggle('on', e.id === p));
  $('nav a').forEach(a => a.classList.toggle('on', a.dataset.p === p));
}
window.addEventListener('hashchange', route);

// ---------- แสดงผล ----------
const graph = createLevelChart($('chart'));

function renderLog() {
  $('log').innerHTML = Flood.log.map(r =>
    `<tr><td>${fmtTime(r.t)}</td><td>${r.level.toFixed(1)} cm</td><td>${Flood.TXT[r.s]}</td></tr>`).join('');
}

Flood.onUpdate(({ changed }) => {
  const s = Flood.status, c = Flood.cfg, special = Flood.isSpecial();
  $('.sLvl').forEach(e => e.textContent = special ? '--' : Flood.level.toFixed(1));
  $('.sBadge').forEach(e => { e.className = 'badge sBadge ' + s; e.textContent = Flood.TXT[s]; });
  $('water').style.height = special ? '0%' : Math.min(Flood.level / c.H * 100, 100) + '%';
  $('mW').style.bottom = c.W / c.H * 100 + '%';
  $('mD').style.bottom = c.D / c.H * 100 + '%';
  $('.led').forEach((e, i) => e.classList.toggle('lit', ['ok', 'warn', 'danger'][i] === s));
  $('demoBox').style.display = c.mode === 'demo' ? '' : 'none';
  if (changed) renderLog();
});

// ---------- ปุ่มและฟอร์ม ----------
$('slider').oninput = e => Simulator.set(e.target.value);
$('simBtn').onclick = () => Simulator.flashFlood(v => $('slider').value = v);

$('saveBtn').onclick = () => {
  const c = SettingsForm.read(), err = SettingsForm.validate(c);
  if (err) return alert(err);
  Flood.saveConfig(c);
  $('saved').textContent = '✅ บันทึกแล้ว';
  setTimeout(() => $('saved').textContent = '', 2000);
};

$('csvBtn').onclick = () => downloadCSV('water-level.csv',
  [['date', 'time', 'level_cm'],
   ...Flood.hist.map(h => [h.t.toLocaleDateString('th-TH'), fmtTime(h.t), h.v.toFixed(1)])]);

// ---------- เริ่มทำงาน ----------
SettingsForm.fill(Flood.cfg);
route();
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);   // โหมดจริง: ยังไม่มีข้อมูลจนกว่าบอร์ดจะตอบ
Flood.start(ok => {
  graph.update();
  $('rate').textContent = Flood.rateValue().toFixed(1);
  $('upd').textContent = fmtTime(new Date());
  const c = Flood.cfg;
  $('modeTxt').textContent = c.mode === 'demo' ? 'จำลอง'
    : ok ? 'เชื่อมต่อ ' + c.ip : '⚠️ เชื่อมต่อ ' + c.ip + ' ไม่ได้';
});