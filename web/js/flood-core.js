// flood-core.js — ตรรกะหลักระบบแจ้งเตือน 4 ระดับ น้ำขึ้นเร็ว Fail-safe และการดึง API แบบไม่ซ้อนคิว (v4.1)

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
  ICON: typeof STATUS_ICON !== 'undefined' ? STATUS_ICON : {},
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
    const prevLevel = this.level;
    this.level = Math.max(0, v);

    // ในโหมดจำลอง หากผู้ใช้ลากสไลเดอร์ลดระดับน้ำลงเอง ไม่ให้นำความชันขาขึ้นเก่ามาคิดซ้ำ
    let curRate = this.rateValue();
    if (this.cfg.mode === 'demo' && this.level < prevLevel - 0.5) {
      curRate = 0;
    }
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
    // ในโหมดจำลอง หากกดปุ่มจำลองเซนเซอร์ขัดข้องซ้ำอีกครั้ง ให้สลับกลับสู่สถานะระดับน้ำปกติ
    if (s === 'fault' && this.status === 'fault' && this.cfg.mode === 'demo') {
      this.setLevel(this.level);
      return;
    }

    const prev = this.status;
    const uiChanged = s !== prev;
    this.status = s;
    this.rapid = false;

    let logChanged = false;
    if (s === 'fault' && this.lastLoggedStatus !== 'fault') {
      this.lastLoggedStatus = 'fault';
      this.log.unshift({ t: new Date(), level: null, s: 'fault', rapid: false });
      if (this.log.length > 50) this.log.pop();
      logChanged = true;
    }

    this.emit({ changed: uiChanged || logChanged, prev });
  },

  record() {
    if (!this.status || this.isSpecial()) return;
    this.hist.push({ t: new Date(), v: this.level, r: this.rateValue(), s: this.status });
    if (this.hist.length > 720) this.hist.shift();
  },

  rateValue() {
    return this.cfg.mode === 'live' && Number.isFinite(this.boardRate) ? this.boardRate : this.rate();
  },

  rate() {
    const h = this.hist;
    if (h.length < 2) return 0;
    const last = h[h.length - 1];
    const prev = h[h.length - 2];

    // ถ้าระดับน้ำกำลังลดลงเทียบกับจุดก่อนหน้า ให้คืนค่าอัตราการลดลงตามจริง ไม่ย้อนไปเทียบค่าต่ำสุดก่อนจุดพีค
    if (last.v < prev.v - 0.2) {
      const dtDrop = (last.t - prev.t) / 60000;
      return dtDrop >= 0.02 ? (last.v - prev.v) / dtDrop : 0;
    }

    let startIdx = h.length - 2;
    for (let i = h.length - 2; i >= 0; i--) {
      if (h[i].v > h[i + 1].v + 1.0) break; // หยุดที่จุดกลับตัวหลังจากการลดระดับน้ำ
      const ageMs = last.t - h[i].t;
      if (ageMs > 60000) break;
      startIdx = i;
    }

    const ref = h[startIdx];
    const dtMin = (last.t - ref.t) / 60000;
    return dtMin >= 0.05 ? (last.v - ref.v) / dtMin : 0;
  },

  exportCSV() {
    const rows = [['เวลา', 'ระดับน้ำ (cm)', 'อัตราน้ำขึ้น (cm/นาที)', 'สถานะ']];
    this.hist.forEach(p => {
      rows.push([
        fmtTime(p.t),
        p.v.toFixed(1),
        p.r.toFixed(1),
        this.TXT[p.s] || 'ปกติ'
      ]);
    });
    downloadCSV('floodalert_history.csv', rows);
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
    this.level = Math.min(this.level, Math.max(0, cleanCfg.H - 3));

    if (modeChanged) {
      this.hist = [];
      this.log = [];
      this.lastLoggedStatus = null;
      if (cleanCfg.mode === 'live') this.setState('unknown');
      else this.setLevel(this.level);
    } else if (this.isSpecial() && cleanCfg.mode !== 'live') {
      this.setLevel(this.level);
    } else if (cleanCfg.mode === 'demo') {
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
      if (this.cfg.mode === 'demo' && !this.isSpecial()) {
        this.setLevel(this.level);
      }
      this.record();
      if (this.onTickCallback) this.onTickCallback(ok);
    } finally {
      this.polling = false;
      clearTimeout(this.pollTimer);
      this.pollTimer = setTimeout(() => this.runCycle(), 2000);
    }
  },

  start(onTick) {
    this.onTickCallback = onTick;
    if (this.cfg.mode === 'live' && !this.status) {
      this.setState('unknown');
    }
    clearTimeout(this.pollTimer);
    this.runCycle();
  }
};
