// โหลด/บันทึกค่าตั้ง (เว็บและแอปใช้ค่าร่วมกันผ่าน localStorage)
const Config = {
  KEY: 'floodalert',
  defaults: { mode: 'demo', ip: '', H: 60, W: 10, D: 20 },
  load() {
    try { return { ...this.defaults, ...JSON.parse(localStorage.getItem(this.KEY) || '{}') }; }
    catch { return { ...this.defaults }; }
  },
  save(cfg) { try { localStorage.setItem(this.KEY, JSON.stringify(cfg)); } catch {} }   // บางเบราว์เซอร์ (โหมดส่วนตัว) เขียนไม่ได้
};

// ฟอร์มตั้งค่า (ทั้ง 2 หน้าใช้ id เดียวกัน: iMode, iIp, iH, iW, iD)
const SettingsForm = {
  fill(c) {
    $('iMode').value = c.mode; $('iIp').value = c.ip;
    $('iH').value = c.H; $('iW').value = c.W; $('iD').value = c.D;
  },
  read() {
    return {
      mode: $('iMode').value, ip: $('iIp').value.trim(),
      H: +$('iH').value || 60, W: +$('iW').value || 10, D: +$('iD').value || 20
    };
  },
  validate(c) {
    if (!(c.W < c.D && c.D < c.H)) return 'ต้องเป็น: ระดับเฝ้าระวัง < ระดับอันตราย < ความสูงเซนเซอร์';
    if (c.mode === 'live' && !c.ip) return 'กรุณากรอก IP ของ ESP32';
    return null;
  }
};