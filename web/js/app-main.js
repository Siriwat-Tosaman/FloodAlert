// ---------- แท็บด้านล่าง ----------
$('nav button').forEach(b => b.onclick = () => {
  $('nav button').forEach(x => x.classList.toggle('on', x === b));
  $('.scr').forEach(s => s.classList.toggle('on', s.id === 's-' + b.dataset.s));
});

// ---------- การแจ้งเตือน (สั่น + เด้งบนหน้าจอ) ----------
function notify(s) {
  if (navigator.vibrate) navigator.vibrate(s === 'danger' ? [500, 200, 500, 200, 500] : [300]);
  if ('Notification' in window && Notification.permission === 'granted') {
    const body = s === 'fault' ? 'ตรวจสอบเซนเซอร์' : 'ระดับน้ำ ' + Flood.level.toFixed(1) + ' cm';
    try { new Notification('FloodAlert: ' + Flood.TXT[s], { body }); }
    catch (e) { /* Chrome บน Android ใช้ new Notification ไม่ได้ ข้ามไป ยังมีการสั่นและรายการแจ้งเตือนในแอป */ }
  }
}
$('notiBtn').onclick = () => {
  if (!('Notification' in window)) return $('notiBtn').textContent = '❌ เครื่องนี้ไม่รองรับ';
  Notification.requestPermission().then(p =>
    $('notiBtn').textContent = p === 'granted' ? '✅ เปิดการแจ้งเตือนแล้ว' : '❌ ไม่ได้รับอนุญาต');
};

// ---------- แสดงผล ----------
const graph = createLevelChart($('chart'), 120);

function renderLog() {
  $('log').innerHTML = Flood.log.map(x =>
    `<div class="item" style="border-color:${Flood.COLOR[x.s]}"><b>${Flood.TXT[x.s]}</b><br>
     <small>${fmtTime(x.t)} • ระดับน้ำ ${x.level.toFixed(1)} cm</small></div>`).join('');
}

Flood.onUpdate(({ changed, prev }) => {
  const s = Flood.status, c = Flood.cfg, g = $('gauge'), special = Flood.isSpecial();
  $('lvl').textContent = special ? '--' : Flood.level.toFixed(1);
  g.style.setProperty('--p', special ? 0 : Math.min(Flood.level / c.H * 100, 100));
  g.style.setProperty('--c', Flood.COLOR[s]);
  $('st').className = 'st ' + s;
  $('st').textContent = Flood.TXT[s];
  $('demo').style.display = c.mode === 'demo' ? '' : 'none';
  if (changed) {
    if (prev && Flood.RANK[s] > Flood.RANK[prev]) notify(s); // เตือนเฉพาะตอนสถานะแย่ลง
    renderLog();
  }
});

// ---------- ปุ่มและฟอร์ม ----------
$('sl').oninput = e => Simulator.set(e.target.value);
$('simBtn').onclick = () => Simulator.flashFlood(v => $('sl').value = v);
$('saveBtn').onclick = () => {
  const c = SettingsForm.read(), err = SettingsForm.validate(c);
  if (err) return alert(err);
  Flood.saveConfig(c); alert('บันทึกแล้ว');
};

// ---------- เริ่มทำงาน ----------
SettingsForm.fill(Flood.cfg);
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);   // โหมดจริง: ยังไม่มีข้อมูลจนกว่าบอร์ดจะตอบ
Flood.start(ok => {
  graph.update();
  $('rate').textContent = Flood.rateValue().toFixed(1) + ' cm/นาที';
  $('upd').textContent = fmtTime(new Date());
  $('conn').textContent = Flood.cfg.mode === 'demo' ? '● โหมดจำลอง'
    : ok ? '● ' + Flood.cfg.ip : '⚠️ ออฟไลน์';
});