// app-main.js ควบคุมเว็บแอปบนสมาร์ทโฟนสำหรับระบบแจ้งเตือน 4 ระดับ
$('nav button').forEach(b => b.onclick = () => {
  $('nav button').forEach(x => x.classList.toggle('on', x === b));
  $('.scr').forEach(s => s.classList.toggle('on', s.id === 's-' + b.dataset.s));
});

function notify(s) {
  if (navigator.vibrate) {
    navigator.vibrate(s === 'critical' ? [500, 150, 500, 150, 500] : s === 'warning' ? [350, 150, 350] : [250]);
  }
  if ('Notification' in window && Notification.permission === 'granted') {
    const body = s === 'fault' ? 'กรุณาตรวจสอบเซนเซอร์และสายสัญญาณ' : 'ระดับน้ำ ' + Flood.level.toFixed(1) + ' cm';
    try { new Notification('FloodAlert: ' + Flood.TXT[s], { body }); } catch (e) {}
  }
}

$('notiBtn').onclick = () => {
  if (!('Notification' in window)) return $('notiBtn').textContent = '❌ เครื่องนี้ไม่รองรับ';
  Notification.requestPermission().then(p =>
    $('notiBtn').textContent = p === 'granted' ? '✅ เปิดการแจ้งเตือนแล้ว' : '❌ ไม่ได้รับอนุญาต');
};

const graph = createLevelChart($('chart'), 120);

function renderLog() {
  $('log').innerHTML = Flood.log.map(x =>
    `<div class="item" style="border-color:${Flood.COLOR[x.s]}"><b>${Flood.TXT[x.s]}${x.rapid ? ' ⚡' : ''}</b><br>
     <small>${fmtTime(x.t)} • ระดับน้ำ ${x.level.toFixed(1)} cm</small></div>`).join('');
}

Flood.onUpdate(({ changed, prev }) => {
  const s = Flood.status, c = Flood.cfg, g = $('gauge'), special = Flood.isSpecial();
  $('lvl').textContent = special ? '--' : Flood.level.toFixed(1);
  g.style.setProperty('--p', special ? 0 : Math.min(Flood.level / c.H * 100, 100));
  g.style.setProperty('--c', Flood.COLOR[s]);
  $('st').className = 'st ' + s;
  $('st').textContent = Flood.TXT[s];
  $('rapidTxt').style.display = Flood.rapid && !special ? 'block' : 'none';
  $('sl').max = Simulator.maxLevel();
  $('demo').style.display = c.mode === 'demo' ? '' : 'none';
  if (changed) {
    if (prev && Flood.RANK[s] > Flood.RANK[prev]) notify(s);
    renderLog();
  }
});

$('sl').oninput = e => Simulator.set(e.target.value);
$('simBtn').onclick = () => Simulator.flashFlood(v => $('sl').value = v);
$('saveBtn').onclick = () => {
  const c = SettingsForm.read(), err = SettingsForm.validate(c);
  if (err) return alert(err);
  Flood.saveConfig(c);
  SettingsForm.fill(Flood.cfg);
  alert('บันทึกค่าตั้งแล้ว');
};

SettingsForm.fill(Flood.cfg);
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);
Flood.start(ok => {
  graph.update();
  $('rate').textContent = Flood.rateValue().toFixed(1) + ' cm/นาที';
  $('upd').textContent = fmtTime(new Date());
  $('conn').textContent = Flood.cfg.mode === 'demo' ? '● โหมดจำลอง'
    : ok ? '● ' + Flood.cfg.ip : '⚠️ ออฟไลน์';
});
