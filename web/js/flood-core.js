// flood-core.js สมองหลักของระบบ 4 ระดับ: คำนวณสถานะ ยกระดับเมื่อน้ำขึ้นเร็ว >= 10 ซม./นาที และดึงข้อมูลจาก ESP32
const Flood = {
  cfg: Config.load(),
  level: 0, status: null, rapid: false,
  fails: 0,
  hist: [],
  boardRate: null,
  log: [],
  listeners: [],

  ORDER: ['normal', 'watch', 'warning', 'critical'],
  TXT: {
    normal:   '🟢 ปกติ',
    watch:    '🟡 เฝ้าระวัง',
    warning:  '🟠 เตือนภัย',
    critical: '🔴 วิกฤต! หลีกเลี่ยงพื้นที่เสี่ยง',
    unknown:  '⚪ ไม่มีข้อมูล',
    fault:    '🟣 เครื่อง/เซนเซอร์ขัดข้อง'
  },
  COLOR: {
    normal: '#16a34a', watch: '#eab308', warning: '#ea580c',
    critical: '#dc2626', unknown: '#64748b', fault: '#7c3aed'
  },
  RANK: { normal: 0, unknown: 0, watch: 1, warning: 2, critical: 3, fault: 3 },
  FAIL_LIMIT: 3,

  statusOf(l, r = 0) {
    const c = this.cfg;
    let idx = l >= c.C ? 3 : l >= c.D ? 2 : l >= c.W ? 1 : 0;
    if (Number.isFinite(r) && r >= 10 && idx < 3) idx += 1; // น้ำขึ้นเร็ว >= 10 cm/นาที ยกระดับขึ้น 1 ขั้น
    return this.ORDER[idx];
  },
  isSpecial() { return this.status === 'unknown' || this.status === 'fault'; },
  onUpdate(fn) { this.listeners.push(fn); },
  emit(info) { this.listeners.forEach(fn => { try { fn(info); } catch (e) { console.error(e); } }); },

  setLevel(l, statusOverride, rapidOverride) {
    const v = Number(l);
    if (!Number.isFinite(v)) return;
    this.level = Math.max(0, v);
    const curRate = this.rateValue();
    this.rapid = typeof rapidOverride === 'boolean' ? rapidOverride : (curRate >= 10);

    const prev = this.status;
    const s = this.ORDER.includes(statusOverride) ? statusOverride : this.statusOf(this.level, curRate);
    const changed = s !== prev;
    if (changed) {
      this.status = s;
      this.log.unshift({ t: new Date(), level: this.level, s, rapid: this.rapid });
      if (this.log.length > 50) this.log.pop();
    }
    this.emit({ changed, prev });
  },

  setState(s) {
    const prev = this.status, changed = s !== prev;
    this.status = s;
    this.rapid = false;
    this.emit({ changed, prev });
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
    const old = h[0], dtMin = (last.t - old.t) / 60000;
    return dtMin >= 0.05 ? (last.v - old.v) / dtMin : 0;
  },

  timeoutSignal(ms) {
    if (AbortSignal.timeout) return AbortSignal.timeout(ms);
    const c = new AbortController(); setTimeout(() => c.abort(), ms); return c.signal;
  },

  async poll() {
    if (this.cfg.mode !== 'live') return true;
    try {
      const r = await fetch(`http://${this.cfg.ip}/api`, { signal: this.timeoutSignal(1500) });
      if (!r.ok) throw new Error('HTTP ' + r.status);
      const d = await r.json();
      this.fails = 0;

      // ซิงก์ค่าเกณฑ์จริงจาก NVS ของบอร์ดให้เส้นบนกราฟและถังน้ำตรงกับบอร์ดเสมอ
      if (Number.isFinite(d.h) && Number.isFinite(d.w) && Number.isFinite(d.d) && Number.isFinite(d.c)) {
        Object.assign(this.cfg, { H: d.h, W: d.w, D: d.d, C: d.c });
      }

      if (d.status === 'fault' || d.status === 'error' || d.level == null) {
        this.setState('fault');
        return true;
      }
      this.boardRate = Number(d.rate);
      const v = Number(d.level);
      if (!Number.isFinite(v)) throw new Error('ข้อมูลไม่ถูกต้อง');
      this.setLevel(v, d.status, Boolean(d.rapid));
      return true;
    } catch {
      if (++this.fails >= this.FAIL_LIMIT && this.status !== 'unknown') this.setState('unknown');
      return false;
    }
  },

  saveConfig(c) {
    const modeChanged = c.mode !== this.cfg.mode;
    Object.assign(this.cfg, c);
    Config.save(this.cfg);
    Simulator.stop();
    this.fails = 0;
    this.boardRate = null;
    if (c.mode === 'live') {
      fetch(`http://${c.ip}/set?h=${c.H}&w=${c.W}&d=${c.D}&c=${c.C}`).catch(() => {});
    }
    if (modeChanged) {
      this.hist = []; this.log = [];
      if (c.mode === 'live') this.setState('unknown');
      else this.setLevel(this.level);
    } else if (this.isSpecial()) {
      this.emit({ changed: false, prev: this.status });
    } else {
      this.setLevel(this.level);
    }
  },

  start(onTick) {
    const tick = async () => {
      const ok = await this.poll();
      this.record();
      if (this.cfg.mode === 'demo' && !this.isSpecial()) this.setLevel(this.level);
      onTick && onTick(ok);
    };
    tick(); setInterval(tick, 2000);
  }
};
