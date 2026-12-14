// web-main.js  ตัวควบคุมหน้าเว็บ (index.html) ทำหน้าที่: สลับหน้า, อัปเดตหน้าจอเมื่อข้อมูลเปลี่ยน, ผูกปุ่มต่างๆ, เริ่มวงจรดึงข้อมูล
// ต้องโหลดหลัง utils, config, flood-core, simulator และ graph
// ---------- เปลี่ยนหน้า ----------
// สลับหน้าตาม #hash ใน URL เช่น #dash แสดงหน้าแดชบอร์ด (หน้า = <section class="page"> ที่ id ตรงกัน)
// ถ้า hash ไม่ตรงกับหน้าใดเลยจะกลับไปหน้าแรก และไฮไลต์เมนูของหน้าปัจจุบัน
function route() {
  const ids = [...$('.page')].map(e => e.id), h = location.hash.slice(1);
  const p = ids.includes(h) ? h : 'home';   // hash ที่ไม่รู้จักให้กลับหน้าแรก
  $('.page').forEach(e => e.classList.toggle('on', e.id === p));
  $('nav a').forEach(a => a.classList.toggle('on', a.dataset.p === p));
}
window.addEventListener('hashchange', route);

// ---------- แสดงผล ----------
// สร้างกราฟบนหน้าประวัติ (canvas id='chart') ตัวแปร graph ไว้สั่งอัปเดตใน Flood.start ด้านล่าง
const graph = createLevelChart($('chart'));

// วาดตารางบันทึกการเปลี่ยนสถานะ (เวลา / ระดับน้ำ / สถานะ) จาก Flood.log
function renderLog() {
  $('log').innerHTML = Flood.log.map(r =>
    `<tr><td>${fmtTime(r.t)}</td><td>${r.level.toFixed(1)} cm</td><td>${Flood.TXT[r.s]}</td></tr>`).join('');
}

// ทุกครั้งที่ข้อมูลเปลี่ยน ให้อัปเดตหน้าจอ:
// ตัวเลขระดับน้ำและป้ายสถานะ (ทุกที่ที่มี class sLvl / sBadge), ระดับน้ำในถังจำลอง, เส้นเกณฑ์ในถัง, ไฟ LED จำลอง 3 ดวง
// กล่องโหมดจำลองจะแสดงเฉพาะเมื่อ mode = demo และตารางบันทึกจะวาดใหม่เมื่อสถานะเปลี่ยน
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
// แถบเลื่อนในโหมดจำลอง: ตั้งระดับน้ำเองตามตำแหน่งแถบ
$('slider').oninput = e => Simulator.set(e.target.value);
// ปุ่ม 'จำลองน้ำท่วมฉับพลัน': ให้ตัวจำลองเพิ่มระดับน้ำเองและขยับแถบเลื่อนตาม
$('simBtn').onclick = () => Simulator.flashFlood(v => $('slider').value = v);

// ปุ่มบันทึกในหน้าตั้งค่า: อ่านค่าจากฟอร์ม ตรวจความถูกต้อง ถ้าผ่านจึงบันทึก (ไม่ผ่านแสดงข้อความเตือน)
$('saveBtn').onclick = () => {
  const c = SettingsForm.read(), err = SettingsForm.validate(c);
  if (err) return alert(err);
  Flood.saveConfig(c);
  $('saved').textContent = '✅ บันทึกแล้ว';
  setTimeout(() => $('saved').textContent = '', 2000);
};

// ปุ่มดาวน์โหลดข้อมูลกราฟเป็นไฟล์ CSV (เก็บแค่ 90 ค่าล่าสุดตามที่ Flood เก็บ)
$('csvBtn').onclick = () => downloadCSV('water-level.csv',
  [['date', 'time', 'level_cm'],
   ...Flood.hist.map(h => [h.t.toLocaleDateString('th-TH'), fmtTime(h.t), h.v.toFixed(1)])]);

// ---------- เริ่มทำงาน ----------
// ลำดับการเริ่มทำงานของหน้าเว็บ:
// 1) ใส่ค่าตั้งที่บันทึกไว้ลงฟอร์ม  2) แสดงหน้าตาม URL  3) ตั้งสถานะเริ่มต้น  4) เริ่มดึงข้อมูลทุก 2 วินาที
SettingsForm.fill(Flood.cfg);
route();
Flood.cfg.mode === 'live' ? Flood.setState('unknown') : Flood.setLevel(0);   // โหมดจริง: ยังไม่มีข้อมูลจนกว่าบอร์ดจะตอบ
// ทุก 2 วินาทีหลังดึงข้อมูล: อัปเดตกราฟ อัตราน้ำขึ้น เวลาอัปเดตล่าสุด และข้อความสถานะการเชื่อมต่อ (ok = ดึงข้อมูลสำเร็จหรือไม่)
Flood.start(ok => {
  graph.update();
  $('rate').textContent = Flood.rateValue().toFixed(1);
  $('upd').textContent = fmtTime(new Date());
  const c = Flood.cfg;
  $('modeTxt').textContent = c.mode === 'demo' ? 'จำลอง'
    : ok ? 'เชื่อมต่อ ' + c.ip : '⚠️ เชื่อมต่อ ' + c.ip + ' ไม่ได้';
});