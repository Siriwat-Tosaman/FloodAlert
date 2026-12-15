// config.js จัดการค่าตั้ง 4 ระดับ (H=90, W=10, D=20, C=30) และตรวจสอบไม่ให้ทับโซนบอด 20 ซม.
const Config = {
  KEY: 'floodalert_v4',
  defaults: { mode: 'demo', ip: '', H: 90, W: 10, D: 20, C: 30 },
  load() {
    try { return { ...this.defaults, ...JSON.parse(localStorage.getItem(this.KEY) || '{}') }; }
    catch { return { ...this.defaults }; }
  },
  save(cfg) { try { localStorage.setItem(this.KEY, JSON.stringify(cfg)); } catch {} }
};

const SettingsForm = {
  fill(c) {
    $('iMode').value = c.mode; $('iIp').value = c.ip;
    $('iH').value = c.H; $('iW').value = c.W; $('iD').value = c.D; $('iC').value = c.C;
  },
  read() {
    return {
      mode: $('iMode').value,
      ip: $('iIp').value.trim(),
      H: +$('iH').value || 90,
      W: +$('iW').value || 10,
      D: +$('iD').value || 20,
      C: +$('iC').value || 30
    };
  },
  validate(c) {
    if (!(c.W > 0 && c.W < c.D && c.D < c.C && c.C < c.H)) {
      return 'ต้องเรียงลำดับ: 0 < เฝ้าระวัง (W) < เตือนภัย (D) < วิกฤต (C) < ความสูงติดตั้ง (H)';
    }
    if (c.C > c.H - 20) {
      return 'ระดับวิกฤต (C) ต้องต่ำกว่าความสูงเซนเซอร์อย่างน้อย 20 cm เพื่อไม่ให้เข้าสู่โซนบอดของหัววัด';
    }
    if (c.mode === 'live' && !c.ip) return 'กรุณากรอก IP ของ ESP32 หรือ floodalert.local';
    return null;
  }
};
