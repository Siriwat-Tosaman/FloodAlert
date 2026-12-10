// หัวใจของระบบ: เก็บระดับน้ำ คำนวณสถานะ บันทึกประวัติ และดึงข้อมูลจาก ESP32
// สถานะปกติ: ok / warn / danger
// สถานะพิเศษ (ไม่มีค่าระดับน้ำ): unknown = ไม่มีข้อมูล (ยังไม่เชื่อมต่อ/ออฟไลน์), fault = เซนเซอร์ผิดปกติ
const Flood = {
  cfg: Config.load(),
  level: 0, status: null,
  fails: 0,    // จำนวนครั้งที่ดึงข้อมูลล้มเหลวติดต่อกัน
  hist: [],    // ข้อมูลสำหรับกราฟ {t, v}
  boardRate: null,   // อัตราการขึ้นที่บอร์ดคำนวณ (โหมดเชื่อมต่อจริง)
  log: [],     // ประวัติการเปลี่ยนสถานะ {t, level, s}
  listeners: [],

  TXT:   { ok: '🟢 ปกติ', warn: '🟡 เฝ้าระวัง', danger: '🔴 อันตราย! อพยพ', unknown: '⚪ ไม่มีข้อมูล', fault: '🟣 เซนเซอร์ผิดปกติ' },
  COLOR: { ok: '#16a34a', warn: '#eab308', danger: '#dc2626', unknown: '#64748b', fault: '#7c3aed' },
  RANK:  { ok: 0, unknown: 0, warn: 1, fault: 2, danger: 2 },   // fault ต้องแจ้งเตือนได้เท่ากับ danger
  FAIL_LIMIT: 3,   // ดึงข้อมูลไม่ได้ติดต่อกันกี่ครั้งจึงถือว่าไม่มีข้อมูล

  statusOf(l) { const c = this.cfg; return l >= c.D ? 'danger' : l >= c.W ? 'warn' : 'ok'; },
  isSpecial() { return this.status === 'unknown' || this.status === 'fault'; },
  onUpdate(fn) { this.listeners.push(fn); },
  // ให้ผู้ฟังแต่ละตัวพังได้โดยไม่ลากตัวอื่นและการดึงข้อมูลพังตามไปด้วย
  emit(info) { this.listeners.forEach(fn => { try { fn(info); } catch (e) { console.error(e); } }); },

  setLevel(l, statusOverride) {
    const v = Number(l);
    if (!Number.isFinite(v)) return;            // ข้ามค่าที่ไม่ใช่ตัวเลข ไม่ให้กลายเป็น NaN
    this.level = Math.max(0, v);
    const prev = this.status;
    // โหมดเชื่อมต่อจริงใช้สถานะที่บอร์ดคำนวณมา (บอร์ดรู้เรื่องน้ำขึ้นเร็ว ซึ่งเว็บไม่รู้)
    const s = ['ok', 'warn', 'danger'].includes(statusOverride) ? statusOverride : this.statusOf(this.level);
    const changed = s !== prev;
    if (changed) {
      this.status = s;
      this.log.unshift({ t: new Date(), level: this.level, s });
      if (this.log.length > 50) this.log.pop();
    }
    this.emit({ changed, prev });
  },

  // สถานะพิเศษ ไม่บันทึกลง log และไม่ใช้ค่าระดับน้ำ
  setState(s) {
    const prev = this.status, changed = s !== prev;
    this.status = s;
    this.emit({ changed, prev });
  },

  record() {
    if (this.isSpecial()) return;               // ไม่บันทึกค่าเก่าซ้ำลงกราฟตอนไม่มีข้อมูล
    this.hist.push({ t: new Date(), v: this.level });
    if (this.hist.length > 720) this.hist.shift();   // 720 จุด × 2 วินาที ≈ 24 นาที
  },

  // อัตราน้ำขึ้นที่ใช้แสดงผล: โหมดจริงใช้ค่าจากบอร์ด ซึ่งแม่นกว่าการเดาจาก polling
  rateValue() {
    return this.cfg.mode === 'live' && Number.isFinite(this.boardRate) ? this.boardRate : this.rate();
  },

  // อัตราน้ำขึ้น (cm/นาที) จากข้อมูลประมาณ 30 วินาทีล่าสุด
  rate() {
    const h = this.hist; if (h.length < 2) return 0;
    const old = h[Math.max(0, h.length - 16)], last = h[h.length - 1];
    const min = (last.t - old.t) / 60000;
    return min ? (last.v - old.v) / min : 0;
  },

  timeoutSignal(ms) {
    if (AbortSignal.timeout) return AbortSignal.timeout(ms);
    const c = new AbortController(); setTimeout(() => c.abort(), ms); return c.signal;   // เบราว์เซอร์รุ่นเก่า
  },

  async poll() {
    if (this.cfg.mode !== 'live') return true;
    try {
      const r = await fetch(`http://${this.cfg.ip}/api`, { signal: this.timeoutSignal(1500) });
      if (!r.ok) throw new Error('HTTP ' + r.status);
      const d = await r.json();
      this.fails = 0;
      if (d.status === 'error' || d.level == null) { this.setState('fault'); return true; }  // บอร์ดตอบได้ แต่เซนเซอร์เสีย
      this.boardRate = Number(d.rate);
      const v = Number(d.level);
      if (!Number.isFinite(v)) throw new Error('ข้อมูลไม่ถูกต้อง');
      this.setLevel(v, d.status);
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
    Simulator.stop();                           // หยุดการจำลองที่ค้างอยู่ ไม่ให้ทับข้อมูลจริง
    this.fails = 0;
    this.boardRate = null;                      // กันค่าเก่าจากโหมดก่อนหน้าค้าง
    if (c.mode === 'live')
      fetch(`http://${c.ip}/set?h=${c.H}&w=${c.W}&d=${c.D}`).catch(() => {});
    if (modeChanged) {
      // ล้างประวัติเดิม เพื่อไม่ให้กราฟปนข้อมูลจำลองกับข้อมูลจริง
      this.hist = []; this.log = [];
      if (c.mode === 'live') this.setState('unknown');   // รอข้อมูลจริงจากบอร์ด
      else this.setLevel(this.level);
    } else if (this.isSpecial()) this.emit({ changed: false, prev: this.status });
    else this.setLevel(this.level);             // คำนวณใหม่ตามเกณฑ์ใหม่ (บันทึก log เฉพาะเมื่อสถานะเปลี่ยนจริง)
  },

  start(onTick) {
    const tick = async () => { const ok = await this.poll(); this.record(); onTick && onTick(ok); };
    tick(); setInterval(tick, 2000);
  }
};
