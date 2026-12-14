// config.js  ค่าตั้งของระบบ (Config) และฟอร์มหน้าตั้งค่า (SettingsForm)
// เว็บ (index.html) และแอป (app.html) ใช้ค่าชุดเดียวกัน เพราะเก็บใน localStorage ของเบราว์เซอร์
// โหลด/บันทึกค่าตั้ง (เว็บและแอปใช้ค่าร่วมกันผ่าน localStorage)
const Config = {
  KEY: 'floodalert',
  // ค่าเริ่มต้นของแต่ละข้อ
  // mode = 'demo' (จำลอง ไม่ต้องมีอุปกรณ์) หรือ 'live' (ต่อ ESP32 จริง)
  // ip   = ที่อยู่ IP ของบอร์ด ESP32 (ใช้เมื่อ mode = 'live')
  // H    = ความสูงที่ติดเซนเซอร์จากพื้น (ซม.)  ระดับน้ำ = H - ระยะที่เซนเซอร์วัดได้
  // W    = ระดับเฝ้าระวัง (ซม.) น้ำถึงระดับนี้ขึ้นสีเหลือง
  // D    = ระดับอันตราย (ซม.) น้ำถึงระดับนี้ขึ้นสีแดง
  defaults: { mode: 'demo', ip: '', H: 60, W: 10, D: 20 },
  // อ่านค่าที่เคยบันทึกไว้ ถ้ายังไม่เคยบันทึกหรืออ่านไม่ได้ ใช้ค่าเริ่มต้น (ข้อที่บันทึกไว้จะทับค่าเริ่มต้น)
  load() {
    try { return { ...this.defaults, ...JSON.parse(localStorage.getItem(this.KEY) || '{}') }; }
    catch { return { ...this.defaults }; }
  },
  save(cfg) { try { localStorage.setItem(this.KEY, JSON.stringify(cfg)); } catch {} }   // บางเบราว์เซอร์ (โหมดส่วนตัว) เขียนไม่ได้
};

// ฟอร์มตั้งค่า (ทั้ง 2 หน้าใช้ id เดียวกัน: iMode, iIp, iH, iW, iD)
// SettingsForm เชื่อมช่องกรอกในหน้าตั้งค่ากับ Config
// ทั้งเว็บและแอปใช้ id ช่องกรอกชุดเดียวกัน: iMode, iIp, iH, iW, iD
const SettingsForm = {
  // ใส่ค่าตั้งลงในช่องกรอก (เรียกตอนเปิดหน้า)
  fill(c) {
    $('iMode').value = c.mode; $('iIp').value = c.ip;
    $('iH').value = c.H; $('iW').value = c.W; $('iD').value = c.D;
  },
  // อ่านค่าจากช่องกรอก ช่องที่ว่างหรือเป็น 0 จะใช้ค่า 60 / 10 / 20 แทน
  read() {
    return {
      mode: $('iMode').value, ip: $('iIp').value.trim(),
      H: +$('iH').value || 60, W: +$('iW').value || 10, D: +$('iD').value || 20
    };
  },
  // ตรวจค่าก่อนบันทึก ต้องเรียง เฝ้าระวัง < อันตราย < ความสูงเซนเซอร์ และโหมด live ต้องกรอก IP
  // คืนข้อความผิดพลาด ถ้าผ่านคืน null
  validate(c) {
    if (!(c.W < c.D && c.D < c.H)) return 'ต้องเป็น: ระดับเฝ้าระวัง < ระดับอันตราย < ความสูงเซนเซอร์';
    if (c.mode === 'live' && !c.ip) return 'กรุณากรอก IP ของ ESP32';
    return null;
  }
};