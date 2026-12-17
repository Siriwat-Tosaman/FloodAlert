// flood-core.js — แกนหลักคำนวณสถานะ 4 ระดับ + Hysteresis 0.3 cm + ดึง HTTP API แบบไม่ซ้อนคิว
const Flood = {
  cfg: Config.load(),
  level: 0,
  status: null,
  rapid: false,
  liveRate: 0,
  latchedBase: 'normal',
  HYST: 0.3,

  hist: [],
  log: [],
  listeners: [],
  pollTimer: null,
  missCount: 0,

  TXT: {
    normal:   'ปกติ',
    watch:    'เฝ้าระวัง',
    warning:  'เตือนภัย',
    critical: 'วิกฤต',
    fault:    'เซนเซอร์ขัดข้อง',
    unknown:  'ไม่มีข้อมูล'
  },

  BUZZER_TXT: {
    normal:   'เงียบ',
    watch:    'ดัง 0.2 วินาที ทุก 2.0 วินาที',
    warning:  'ดัง 0.2 วินาที ทุก 0.5 วินาที',
    critical: 'ดังยาวต่อเนื่อง',
    fault:    'บี๊บสั้น 0.1 วินาที ทุก 3.0 วินาที',
    unknown:  'รอการเชื่อมต่อบอร์ด'
  },

  RANK: { normal: 0, watch: 1, warning: 2, critical: 3, fault: 4, unknown: -1 },

  isSpecial() {
    return this.status === 'fault' || this.status === 'unknown';
  },

  onUpdate(fn) {
    this.listeners.push(fn);
  },

  notify(changed) {
    this.listeners.forEach(fn => fn({ changed }));
  },

  pushHist(v) {
    const now = new Date();
    this.hist.push({ t: now, v: +v.toFixed(1), s: this.status || 'normal', r: this.rateValue() });
    if (this.hist.length > 720) this.hist.shift();
  },

  rateValue() {
    if (this.cfg.mode === 'live') {
      return Number.isFinite(this.liveRate) ? this.liveRate : 0;
    }
    if (this.hist.length < 2) return 0;
    const now = this.hist[this.hist.length - 1];
    for (let i = 0; i < this.hist.length - 1; i++) {
      const dtSec = (now.t - this.hist[i].t) / 1000;
      if (dtSec >= 4 && dtSec <= 60) {
        const dh = now.v - this.hist[i].v;
        return dh > 0 ? +((dh / dtSec) * 60).toFixed(1) : 0;
      }
    }
    return 0;
  },

  evalDemoStatus(lvl, rate) {
    const c = this.cfg;
    const wDown = Math.max(0, c.W - this.HYST);
    const dDown = Math.max(0, c.D - this.HYST);
    const cDown = Math.max(0, c.C - this.HYST);
    const curRank = this.RANK[this.latchedBase] ?? 0;

    if (lvl >= c.C || (curRank === 3 && lvl >= cDown)) {
      this.latchedBase = 'critical';
    } else if (lvl >= c.D || (curRank >= 2 && lvl >= dDown)) {
      this.latchedBase = 'warning';
    } else if (lvl >= c.W || (curRank >= 1 && lvl >= wDown)) {
      this.latchedBase = 'watch';
    } else {
      this.latchedBase = 'normal';
    }

    const rapid = rate >= 10;
    const order = ['normal', 'watch', 'warning', 'critical'];
    let idx = order.indexOf(this.latchedBase);
    if (rapid && idx < 3) idx += 1;
    return { status: order[idx], rapid };
  },

  recordLog(prevStatus, prevRapid) {
    if (prevStatus === null && (this.status === 'normal' || this.status === 'unknown')) {
      return false;
    }
    if (this.status === prevStatus && this.rapid === prevRapid) {
      return false;
    }
    const lvlVal = this.isSpecial() ? null : this.level;
    this.log.unshift({ t: new Date(), level: lvlVal, s: this.status, rapid: this.rapid });
    if (this.log.length > 100) this.log.pop();
    return true;
  },

  setLevel(v) {
    const prevS = this.status;
    const prevR = this.rapid;
    const prevLvl = this.level;

    this.level = Math.max(0, +(+v).toFixed(1));
    if (this.level < prevLvl) {
      this.hist = [];
    }
    this.pushHist(this.level);

    const rate = this.rateValue();
    const res = this.evalDemoStatus(this.level, rate);
    this.status = res.status;
    this.rapid = res.rapid;
    if (this.hist.length) {
      this.hist[this.hist.length - 1].s = this.status;
      this.hist[this.hist.length - 1].r = rate;
    }

    const changed = this.recordLog(prevS, prevR);
    this.notify(changed);
  },

  setState(st) {
    const prevS = this.status;
    const prevR = this.rapid;
    this.status = st;
    this.rapid = false;
    const changed = this.recordLog(prevS, prevR);
    this.notify(changed);
  },

  saveConfig(nextCfg) {
    const prevMode = this.cfg.mode;
    this.cfg = { ...this.cfg, ...nextCfg };
    Config.save(this.cfg);
    this.latchedBase = 'normal';

    if (this.cfg.mode === 'live' && this.cfg.ip) {
      const q = `h=${this.cfg.H}&w=${this.cfg.W}&d=${this.cfg.D}&c=${this.cfg.C}`;
      fetch(`http://${this.cfg.ip}/set?${q}`, { mode: 'cors', cache: 'no-store' }).catch(() => {});
      if (prevMode !== 'live') {
        this.hist = [];
        this.missCount = 0;
        this.setState('unknown');
      }
    } else {
      const capped = Math.min(this.level, Math.max(0, this.cfg.H - 3));
      this.setLevel(capped);
    }
  },

  async fetchOnce() {
    const ctrl = new AbortController();
    const tid = setTimeout(() => ctrl.abort(), 3500);
    try {
      const res = await fetch(`http://${this.cfg.ip}/api`, {
        signal: ctrl.signal,
        cache: 'no-store'
      });
      if (!res.ok) throw new Error('HTTP ' + res.status);
      const d = await res.json();

      this.missCount = 0;
      if ([d.h, d.w, d.d, d.c].every(Number.isFinite)) {
        this.cfg.H = d.h;
        this.cfg.W = d.w;
        this.cfg.D = d.d;
        this.cfg.C = d.c;
        Config.save(this.cfg);
      }

      const prevS = this.status;
      const prevR = this.rapid;

      if (d.status === 'fault' || d.level == null) {
        this.status = 'fault';
        this.rapid = false;
        this.liveRate = 0;
      } else {
        this.level = +(+d.level).toFixed(1);
        this.status = d.status || 'normal';
        this.rapid = !!d.rapid;
        this.liveRate = Number.isFinite(d.rate) ? +(+d.rate).toFixed(1) : 0;
        this.pushHist(this.level);
      }

      const changed = this.recordLog(prevS, prevR);
      this.notify(changed);
      return true;
    } catch {
      this.missCount += 1;
      if (this.missCount >= 2 && this.status !== 'unknown') {
        this.setState('unknown');
      }
      return false;
    } finally {
      clearTimeout(tid);
    }
  },

  start(onTick) {
    clearTimeout(this.pollTimer);
    const runCycle = async () => {
      let ok = true;
      if (this.cfg.mode === 'live' && this.cfg.ip) {
        ok = await this.fetchOnce();
      } else if (!this.isSpecial()) {
        this.pushHist(this.level);
      }
      if (onTick) onTick(ok);
      this.pollTimer = setTimeout(runCycle, 2000);
    };
    runCycle();
  },

  exportCSV() {
    const header = 'เวลา,ระดับน้ำ (cm),ระยะหัววัด (cm),อัตราน้ำขึ้น (cm/min),สถานะ\n';
    const rows = this.hist.map(p => {
      const dist = Math.max(0, this.cfg.H - p.v).toFixed(1);
      const stTxt = this.TXT[p.s || this.status || 'normal'] || 'ปกติ';
      return `${fmtTime(p.t)},${p.v.toFixed(1)},${dist},${(p.r || 0).toFixed(1)},${stTxt}`;
    }).join('\n');

    const blob = new Blob(['\uFEFF' + header + rows], { type: 'text/csv;charset=utf-8;' });
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'floodalert_history.csv';
    a.click();
    URL.revokeObjectURL(a.href);
  }
};
