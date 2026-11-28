// โหมดจำลอง ใช้นำเสนอได้แม้ไม่มีอุปกรณ์จริง
const Simulator = {
  timer: null,
  set(v) { this.stop(); Flood.setLevel(+v); },
  flashFlood(onStep) {
    this.stop(); Flood.setLevel(0);
    this.timer = setInterval(() => {
      const v = Math.min(Flood.level + Math.random() * 1.5, 35);
      Flood.setLevel(v); onStep && onStep(v);
      if (v >= 35) this.stop();
    }, 700);
  },
  stop() { clearInterval(this.timer); }
};