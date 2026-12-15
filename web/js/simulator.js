// simulator.js ตัวจำลองระดับน้ำและน้ำท่วมฉับพลัน (รองรับโซนบอด 3 cm ของ HC-SR04)
const Simulator = {
  timer: null,
  BLIND_CM: 3, // ใช้ 3 cm สำหรับ HC-SR04 (เปลี่ยนเป็น 20 เมื่อใช้ JSN-SR04T)

  maxLevel() {
    return Math.max(10, Math.min(Flood.cfg.H - this.BLIND_CM, Flood.cfg.C + 20));
  },

  set(v) {
    this.stop();
    Flood.setLevel(+v);
  },

  flashFlood(onStep) {
    this.stop();
    const target = Math.min(Flood.cfg.H - this.BLIND_CM, Flood.cfg.C + 8);
    Flood.setLevel(0);
    this.timer = setInterval(() => {
      const v = Math.min(Flood.level + 0.8 + Math.random() * 1.2, target);
      Flood.setLevel(v);
      onStep && onStep(v);
      if (v >= target) this.stop();
    }, 700);
  },

  stop() {
    clearInterval(this.timer);
  }
};
