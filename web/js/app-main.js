// app-main.js  ตัวควบคุมแอปมือถือ (app.html) ทำหน้าที่: สลับแท็บ, แจ้งเตือน, อัปเดตหน้าจอเมื่อข้อมูลเปลี่ยน, ผูกปุ่ม, เริ่มวงจรดึงข้อมูล
// ใช้ Flood ตัวเดียวกับเว็บ จึงแสดงสถานะตรงกัน
// ---------- แท็บด้านล่าง ----------
// สลับแท็บด้านล่าง: ไฮไลต์ปุ่มที่กด และแสดงหน้า (id s-ชื่อแท็บ) ที่ตรงกัน
$('nav button').forEach(b => b.onclick = () => {
  $('nav button').forEach(x => x.classList.toggle('on', x === b));
  $('.scr').forEach(s => s.classList.toggle('on', s.id === 's-' + b.dataset.s));
});

// ---------- การแจ้งเตือน (สั่น + เด้งบนหน้าจอ) ----------
// แจ้งเตือนเมื่อสถานะแย่ลง: สั่นมือถือ (Android; อันตรายสั่นยาวกว่า) และเด้งการแจ้งเตือนบนหน้าจอถ้าผู้ใช้อนุญาตไว้
// ถ้าเบราว์เซอร์ไม่รองรับ new Notification (เช่น Chrome บน Android) จะข้ามไปเฉยๆ ไม่ทำให้โปรแกรมพัง
function notify(s) {
  if (navigator.vibrate) navigator.vibrate(s === 'danger' ? [500, 200, 500, 200, 500] : [300]);
  if ('Notification' in window && Notification.permission === 'granted') {
    const body = s === 'fault' ? 'ตรวจสอบเซนเซอร์' : 'ระดับน้ำ ' + Flood.level.toFixed(1) + ' cm';
    try { new Notification('FloodAlert: ' + Flood.TXT[s], { body }); }
    catch (e) { /* Chrome บน Android ใช้ new Notification ไม่ได้ ข้ามไป ยังมีการสั่นและรายการแจ้งเตือนในแอป */ }
  }
}
// ปุ่ม 'เปิดการแจ้งเตือน': ขออนุญาตแจ้งเตือนจากเบราว์เซอร์ แล้วแสดงผลลัพธ์บนปุ่ม
$('notiBtn').onclick = () => {
  if (!('Notification' in window)) return $('notiBtn').textContent = '❌ เครื่องนี้ไม่รองรับ';
  Notification.requestPermission().then(p =>
    $('notiBtn').textContent = p === 'granted' ? '✅ เปิดการแจ้งเตือนแล้ว' : '❌ ไม่ได้รับอนุญาต');
};

// ---------- แสดงผล ----------
<<<<<<< HEAD
// สร้างกราฟในแท็บ 'กราฟ' (แสดง 60 ค่าล่าสุด)
const graph = createLevelChart($('chart'), 60);
=======
const graph = createLevelChart($('chart'), 120);
>>>>>>> aa445544418533b5e97eaedde01115dd7c31ce16

// วาดรายการแจ้งเตือน (ประวัติการเปลี่ยนสถานะ) เป็นการ์ด ขอบสีตามสถานะ
function renderLog() {
  $('log').innerHTML = Flood.log.map(x =>
    `<div class="item" style="border-color:${Flood.COLOR[x.s]}"><b>${Flood.TXT[x.s]}</b><br>
     <small>${fmtTime(x.t)} • ระดับน้ำ ${x.level.toFixed(1)} cm</small></div>`).join('');
}

// ทุกครั้งที่ข้อมูลเปลี่ยน: อัปเดตวงกลมแสดงระดับ (gauge), ป้ายสถานะ, กล่องโหมดจำลอง
// ถ้าสถานะ 'แย่ลง' (RANK สูงขึ้น) จะเรียก notify() แจ้งเตือน และวาดรายการแจ้งเตือนใหม่เมื่อสถานะเปลี่ยน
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
// แถบเลื่อนและปุ่มจำลองน้ำท่วมในโหมดจำลอง (เหมือนฝั่งเว็บ)
$('sl').oninput = e => Simulator.set(e.target.value);
$('simBtn').onclick = () => Simulator.flashFlood(v => $('sl').value = v);
// ปุ่มบันทึกตั้งค่า: ตรวจความถูกต้อง แล้วบันทึกและแจ้งผล
$('saveBtn').onclick = () => {
  const c = SettingsForm.read(), err = SettingsForm.validate(c);
  if (err) return alert(err);
  Flood.saveConfig(c); alert('บันทึกแล้ว');
};

// ---------- เริ่มทำงาน ----------
// ลำดับการเริ่มทำงานของแอป: ใส่ค่าตั้งลงฟอร์ม -> ตั้งสถานะเริ่มต้น (โหมดจริงรอข้อมูลจากบอร์ด) -> เริ่มดึงข้อมูลทุก 2 วินาที
SettingsForm.fill(Flood.cfg);
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);   // โหมดจริง: ยังไม่มีข้อมูลจนกว่าบอร์ดจะตอบ
// ทุก 2 วินาที: อัปเดตกราฟ อัตราน้ำขึ้น เวลา และสถานะการเชื่อมต่อที่มุมบนขวา
Flood.start(ok => {
  graph.update();
  $('rate').textContent = Flood.rateValue().toFixed(1) + ' cm/นาที';
  $('upd').textContent = fmtTime(new Date());
  $('conn').textContent = Flood.cfg.mode === 'demo' ? '● โหมดจำลอง'
    : ok ? '● ' + Flood.cfg.ip : '⚠️ ออฟไลน์';
});