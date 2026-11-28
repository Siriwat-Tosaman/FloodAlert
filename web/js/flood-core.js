// หัวใจของระบบ: เก็บระดับน้ำ คำนวณสถานะ บันทึกประวัติ และดึงข้อมูลจาก ESP32
const Flood = {
  cfg: Config.load(),
  level: 0, status: null,
  hist: [],   // ข้อมูลสำหรับกราฟ {t, v}
  log: [],    // ประวัติการเปลี่ยนสถานะ {t, level, s}
  listeners: [],

  TXT:   { ok: '🟢 ปกติ', warn: '🟡 เฝ้าระวัง', danger: '🔴 อันตราย! อพยพ' },
  COLOR: { ok: '#16a34a', warn: '#eab308', danger: '#dc2626' },
  RANK:  { ok: 0, warn: 1, danger: 2 },

  statusOf(l) { const c = this.cfg; return l >= c.D ? 'danger' : l >= c.W ? 'warn' : 'ok'; },
  onUpdate(fn) { this.listeners.push(fn); },

  setLevel(l) {
    this.level = Math.max(0, +l);
    const prev = this.status, s = this.statusOf(this.level), changed = s !== prev;
    if (changed) {
      this.status = s;
      this.log.unshift({ t: new Date(), level: this.level, s });
      if (this.log.length > 50) this.log.pop();
    }
    this.listeners.forEach(fn => fn({ changed, prev }));
  },

  record() {
    this.hist.push({ t: new Date(), v: this.level });
    if (this.hist.length > 90) this.hist.shift();
  },

  // อัตราน้ำขึ้น (cm/นาที) จากข้อมูลประมาณ 30 วินาทีล่าสุด
  rate() {
    const h = this.hist; if (h.length < 2) return 0;
    const old = h[Math.max(0, h.length - 16)], last = h[h.length - 1];
    const min = (last.t - old.t) / 60000;
    return min ? (last.v - old.v) / min : 0;
  },

  async poll() {
    if (this.cfg.mode !== 'live') return true;
    try {
      const r = await fetch(`http://${this.cfg.ip}/api`, { signal: AbortSignal.timeout(1500) });
      const d = await r.json();
      this.setLevel(d.level);
      return true;
    } catch { return false; }
  },

  saveConfig(c) {
    Object.assign(this.cfg, c);
    Config.save(this.cfg);
    if (c.mode === 'live')
      fetch(`http://${c.ip}/set?h=${c.H}&w=${c.W}&d=${c.D}`).catch(() => {});
    this.status = null;          // คำนวณสถานะใหม่ตามเกณฑ์ใหม่
    this.setLevel(this.level);
  },

  start(onTick) {
    const tick = async () => { const ok = await this.poll(); this.record(); onTick && onTick(ok); };
    tick(); setInterval(tick, 2000);
  }
};