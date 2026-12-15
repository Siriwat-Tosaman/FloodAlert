// simulator.js — ตัวจำลองระดับน้ำและน้ำท่วมฉับพลัน ปรับเพดานตามค่าเกณฑ์วิกฤตอัตโนมัติ
const Simulator = {
  timer: null,
  running: false,
  onStateChange: null,

  maxLevel() {
    return Math.max(40, Math.min(Flood.cfg.H - 20, Flood.cfg.C + 20));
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
    if (this.onStateChange) this.onStateChange(true);

    const target = Math.min(Flood.cfg.H - 20, Flood.cfg.C + 8);
    Flood.setLevel(0);
    if (onStep) onStep(0);

    this.timer = setInterval(() => {
      const v = Math.min(Flood.level + 0.8 + Math.random() * 1.2, target);
      Flood.setLevel(v);
      if (onStep) onStep(v);
      if (v >= target) this.stop();
    }, 700);
  },

  stop() {
    clearInterval(this.timer);
    this.timer = null;
    this.running = false;
    if (this.onStateChange) this.onStateChange(false);
  }
};
