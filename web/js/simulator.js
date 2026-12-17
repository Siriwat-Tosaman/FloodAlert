// simulator.js — ตัวจำลองระดับน้ำปรับสเกลอัตโนมัติตามชุดแบบจำลอง 18x18x11 cm (เพดาน 11 cm เมื่อ C=9)
const Simulator = {
  timer: null,
  running: false,
  onStateChange: null,
  BLIND_CM: 3,

  notifyState() {
    if (typeof this.onStateChange === 'function') {
      this.onStateChange(this.running);
    }
  },

  maxLevel() {
    const scaledCap = Flood.cfg.C <= 10 ? 11 : Math.round(Flood.cfg.C * 1.25);
    return Math.max(5, Math.min(Flood.cfg.H - this.BLIND_CM, scaledCap));
  },

  set(v) {
    this.stop();
    Flood.setLevel(+v);
  },

  flashFlood(onStep) {
    if (this.running) {
      this.stop();
      return;
    }
    this.stop();
    this.running = true;
    this.notifyState();

    const target = Math.min(this.maxLevel(), +(Flood.cfg.C + Math.max(1.2, Flood.cfg.C * 0.18)).toFixed(1));
    const stepBase = Math.max(0.25, target / 24);
    Flood.setLevel(0);
    if (onStep) onStep(0);

    this.timer = setInterval(() => {
      const step = stepBase * (0.8 + Math.random() * 0.5);
      const v = +Math.min(Flood.level + step, target).toFixed(1);
      Flood.setLevel(v);
      if (onStep) onStep(v);
      if (v >= target) this.stop();
    }, 700);
  },

  stop() {
    clearInterval(this.timer);
    this.timer = null;
    if (this.running) {
      this.running = false;
      this.notifyState();
    }
  }
};
