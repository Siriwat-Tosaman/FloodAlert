// flood-core.js — ตรรกะหลักระบบแจ้งเตือน 4 ระดับ น้ำขึ้นเร็ว Fail-safe และการดึง API แบบไม่ซ้อนคิว (v4.1)

const STATUS_ICON = {
  normal: '<svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" aria-hidden="true"><path d="M20 6 9 17l-5-5"/></svg>',
  watch: '<svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" aria-hidden="true"><circle cx="12" cy="12" r="10"/><path d="M12 8v4m0 4h.01"/></svg>',
  warning: '<svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" aria-hidden="true"><path d="m21.73 18-8-14a2 2 0 0 0-3.48 0l-8 14A2 2 0 0 0 4 21h16a2 2 0 0 0 1.73-3Z"/><path d="M12 9v4m0 4h.01"/></svg>',
  critical: '<svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" aria-hidden="true"><path d="M7.86 2h8.28L22 7.86v8.28L16.14 22H7.86L2 16.14V7.86z"/><path d="M12 8v4m0 4h.01"/></svg>',
  fault: '<svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" aria-hidden="true"><path d="M14.7 6.3a1 1 0 0 0 0 1.4l1.6 1.6a1 1 0 0 0 1.4 0l3.77-3.77a6 6 0 0 1-7.94 7.94l-6.91 6.91a2.12 2.12 0 0 1-3-3l6.91-6.91a6 6 0 0 1 7.94-7.94l-3.76 3.76z"/></svg>',
  unknown: '<svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" aria-hidden="true"><circle cx="12" cy="12" r="10"/><path d="M9.09 9a3 3 0 0 1 5.83 1c0 2-3 3-3 3m.08 4h.01"/></svg>'
};

const Flood = {
  cfg: Config.load(),
  level: 0,
  status: null,
  lastLoggedStatus: null,
  rapid: false,
  fails: 0,
  hist: [],
  boardRate: null,
  log: [],
  listeners: [],
  pollTimer: null,
  onTickCallback: null,
  polling: false,

  ORDER: ['normal', 'watch', 'warning', 'critical'],
  ICON: STATUS_ICON,
  TXT: {
    normal: 'ปกติ',
    watch: 'เฝ้าระวัง',
    warning: 'เตือนภัย',
    critical: 'วิกฤต! หลีกเลี่ยงพื้นที่เสี่ยง',
    unknown: 'ไม่มีข้อมูล',
    fault: 'เครื่อง/เซนเซอร์ขัดข้อง'
  },
  BUZZER_TXT: {
    normal: 'เงียบ (เขียวติดค้าง)',
    watch: 'ดัง 0.2 วิ ทุก 2.0 วินาที (เหลืองติดค้าง)',
    warning: 'ดัง 0.2 วิ ทุก 0.5 วินาที (แดงติดค้าง)',
    critical: 'ดังยาวต่อเนื่อง (แดงกะพริบ 2 รอบ/วิ)',
    fault: 'บี๊บสั้น 0.1 วิ ทุก 3.0 วิ (เหลืองสลับแดง)',
    unknown: 'รอข้อมูลจากอุปกรณ์ ESP32'
  },
  COLOR: {
    normal: '#15803d',
    watch: '#ca8a04',
    warning: '#c2410c',
    critical: '#b91c1c',
    unknown: '#475569',
    fault: '#6d28d9'
  },
  RANK: { normal: 0, unknown: 0, watch: 1, warning: 2, critical: 3, fault: 3 },
  FAIL_LIMIT: 4,

  cleanHost(ip) {
    return String(ip || '').trim().replace(/^https?:\/\//i, '').replace(/\/+$/, '');
  },

  statusOf(l, r = 0) {
    const c = this.cfg;
    let idx = l >= c.C ? 3 : l >= c.D ? 2 : l >= c.W ? 1 : 0;
    if (Number.isFinite(r) && r >= 10 && idx < 3) idx += 1;
    return this.ORDER[idx];
  },

  isSpecial() {
    return this.status === 'unknown' || this.status === 'fault';
  },

  onUpdate(fn) {
    this.listeners.push(fn);
  },

  emit(info) {
    this.listeners.forEach(fn => {
      try { fn(info); } catch (e) { console.error(e); }
    });
  },

  setLevel(l, statusOverride, rapidOverride) {
    const v = Number(l);
    if (!Number.isFinite(v)) return;
    this.level = Math.max(0, v);
    const curRate = this.rateValue();
    this.rapid = typeof rapidOverride === 'boolean' ? rapidOverride : (curRate >= 10);

    const prev = this.status;
    const prevReal = prev === 'unknown' ? this.lastLoggedStatus : prev;
    const s = this.ORDER.includes(statusOverride) ? statusOverride : this.statusOf(this.level, curRate);
    const uiChanged = s !== prev;
    this.status = s;

    let logChanged = false;
    if (s !== this.lastLoggedStatus) {
      this.lastLoggedStatus = s;
      this.log.unshift({ t: new Date(), level: this.level, s, rapid: this.rapid });
      if (this.log.length > 50) this.log.pop();
      logChanged = true;
    }

    this.emit({ changed: uiChanged || logChanged, prev: prevReal });
  },

  setState(s) {
    const prev = this.status;
    const uiChanged = s !== prev;
    this.status = s;
    this.rapid = false;

    let logChanged = false;
    // บันทึกลงตารางเฉพาะสถานะเครื่องขัดข้อง (fault) ไม่นำ unknown ชั่วคราวมาคั่นตาราง
    if (s === 'fault' && this.lastLoggedStatus !== 'fault') {
      this.lastLoggedStatus = 'fault';
      this.log.unshift({ t: new Date(), level: null, s: 'fault', rapid: false });
      if (this.log.length > 50) this.log.pop();
      logChanged = true;
    }

    this.emit({ changed: uiChanged || logChanged, prev });
  },

  record() {
    if (this.isSpecial()) return;
    this.hist.push({ t: new Date(), v: this.level, r: this.rateValue(), s: this.status });
    if (this.hist.length > 720) this.hist.shift();
  },

  rateValue() {
    return this.cfg.mode === 'live' && Number.isFinite(this.boardRate) ? this.boardRate : this.rate();
  },

  // คำนวณอัตราการขึ้นของน้ำในโหมดจำลองจากข้อมูลย้อนหลัง 12-60 วินาที
  rate() {
    const h = this.hist;
    if (h.length < 2) return 0;
    const last = h[h.length - 1];
    for (let i = 0; i < h.length - 1; i++) {
      const ageMs = last.t - h[i].t;
      if (ageMs <= 60000 && ageMs >= 12000) {
        return (last.v - h[i].v) / (ageMs / 60000);
      }
    }
    const old = h[0];
    const dtMin = (last.t - old.t) / 60000;
    return dtMin >= 0.05 ? (last.v - old.v) / dtMin : 0;
  },

  timeoutSignal(ms) {
    if (AbortSignal.timeout) return AbortSignal.timeout(ms);
    const c = new AbortController();
    setTimeout(() => c.abort(), ms);
    return c.signal;
  },

  async poll() {
    if (this.cfg.mode !== 'live') return true;
    const host = this.cleanHost(this.cfg.ip);
    if (!host) {
      if (this.status !== 'unknown') this.setState('unknown');
      return false;
    }

    try {
      const r = await fetch(`http://${host}/api`, {
        signal: this.timeoutSignal(3500),
        cache: 'no-store'
      });
      if (!r.ok) throw new Error('HTTP ' + r.status);
      const d = await r.json();
      this.fails = 0;

      // ซิงก์ค่าเกณฑ์จาก NVS ของบอร์ดให้ตรงกับหน้าเว็บเสมอ
      if (Number.isFinite(d.h) && Number.isFinite(d.w) && Number.isFinite(d.d) && Number.isFinite(d.c)) {
        Object.assign(this.cfg, { H: d.h, W: d.w, D: d.d, C: d.c });
      }

      if (d.status === 'fault' || d.status === 'error' || d.level == null) {
        this.setState('fault');
        return true;
      }

      this.boardRate = Number(d.rate);
      const v = Number(d.level);
      if (!Number.isFinite(v)) throw new Error('ข้อมูลระดับน้ำไม่ถูกต้อง');
      this.setLevel(v, d.status, Boolean(d.rapid));
      return true;
    } catch {
      if (++this.fails >= this.FAIL_LIMIT && this.status !== 'unknown') {
        this.setState('unknown');
      }
      return false;
    }
  },

  saveConfig(c) {
    const cleanCfg = { ...c, ip: this.cleanHost(c.ip) };
    const modeChanged = cleanCfg.mode !== this.cfg.mode;
    Object.assign(this.cfg, cleanCfg);
    Config.save(this.cfg);

    if (typeof Simulator !== 'undefined' && Simulator.stop) Simulator.stop();
    this.fails = 0;
    this.boardRate = null;

    if (modeChanged) {
      this.hist = [];
      this.log = [];
      this.lastLoggedStatus = null;
      if (cleanCfg.mode === 'live') this.setState('unknown');
      else this.setLevel(this.level);
    } else if (this.isSpecial() && cleanCfg.mode !== 'live') {
      this.setLevel(this.level);
    } else {
      this.emit({ changed: false, prev: this.status });
    }

    if (cleanCfg.mode === 'live' && cleanCfg.ip) {
      fetch(`http://${cleanCfg.ip}/set?h=${cleanCfg.H}&w=${cleanCfg.W}&d=${cleanCfg.D}&c=${cleanCfg.C}`, {
        signal: this.timeoutSignal(3500),
        cache: 'no-store'
      })
        .catch(() => {})
        .finally(() => {
          // ดึงข้อมูลสดทันทีหลังตั้งค่าเสร็จ ไม่ต้องรอรอบถัดไป
          if (!this.polling && this.onTickCallback) {
            clearTimeout(this.pollTimer);
            this.runCycle();
          }
        });
    }
  },

  async runCycle() {
    if (this.polling) return;
    this.polling = true;
    try {
      const ok = await this.poll();
      this.record();
      if (this.cfg.mode === 'demo' && !this.isSpecial()) {
        this.setLevel(this.level);
      }
      if (this.onTickCallback) this.onTickCallback(ok);
    } finally {
      this.polling = false;
      clearTimeout(this.pollTimer);
      this.pollTimer = setTimeout(() => this.runCycle(), 2000);
    }
  },

  start(onTick) {
    this.onTickCallback = onTick;
    clearTimeout(this.pollTimer);
    this.runCycle();
  }
};