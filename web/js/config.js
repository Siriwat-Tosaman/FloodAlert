// config.js — จัดการค่าตั้ง 4 ระดับสำหรับโมเดลหลัก 18x18x11 cm (H=30, W=3, D=6, C=9 cm)
const Config = {
  KEY: 'floodalert_v4_model',
  defaults: { mode: 'demo', ip: '', H: 30, W: 3, D: 6, C: 9 },

  cleanIp(raw) {
    return String(raw || '').trim().replace(/^https?:\/\//i, '').replace(/\/+$/, '');
  },

  load() {
    try {
      const saved = JSON.parse(localStorage.getItem(this.KEY) || '{}');
      return { ...this.defaults, ...saved };
    } catch {
      return { ...this.defaults };
    }
  },

  save(cfg) {
    try {
      localStorage.setItem(this.KEY, JSON.stringify(cfg));
    } catch {}
  }
};

const SettingsForm = {
  fill(c) {
    byId('iMode').value = c.mode;
    byId('iIp').value = c.ip;
    byId('iH').value = c.H;
    byId('iW').value = c.W;
    byId('iD').value = c.D;
    byId('iC').value = c.C;
  },

  read() {
    return {
      mode: byId('iMode').value,
      ip: Config.cleanIp(byId('iIp').value),
      H: parseFloat(byId('iH').value),
      W: parseFloat(byId('iW').value),
      D: parseFloat(byId('iD').value),
      C: parseFloat(byId('iC').value)
    };
  },

  validate(c) {
    const MIN_BLIND_CM = 3; // โซนบอด HC-SR04 = 3 cm (เปลี่ยนเป็น 20 เมื่อใช้ JSN-SR04T)
    if (![c.H, c.W, c.D, c.C].every(v => Number.isFinite(v))) {
      return 'กรุณากรอกค่าตัวเลขของความสูง H และเกณฑ์ W, D, C ให้ครบถ้วน';
    }
    if (!(c.W > 0 && c.W < c.D && c.D < c.C && c.C < c.H)) {
      return 'ต้องเรียงลำดับ: 0 < เฝ้าระวัง (W) < เตือนภัย (D) < วิกฤต (C) < ความสูงติดตั้ง (H)';
    }
    if (c.C > c.H - MIN_BLIND_CM) {
      return `ระดับวิกฤต (C) ต้องต่ำกว่าความสูงเซนเซอร์อย่างน้อย ${MIN_BLIND_CM} cm เพื่อไม่ให้เข้าสู่โซนบอดของหัววัด`;
    }
    if (c.mode === 'live' && !c.ip) {
      return 'กรุณากรอกหมายเลข IP ของ ESP32 หรือ floodalert.local';
    }
    return null;
  }
};
