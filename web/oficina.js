// Corre el motor en el hilo de audio. La voz da vueltas y el coro responde a los controles en el momento.
class Oficina extends AudioWorkletProcessor {
  constructor(o) {
    super(); const nada = () => 0, m = new WebAssembly.Instance(new WebAssembly.Module(o.processorOptions.wasm), { wasi_snapshot_preview1: { fd_close: nada, fd_seek: nada, fd_write: nada } }).exports;
    m._initialize(); this.m = m; this.lat = m.preparar(sampleRate); this.pos = 0; this.on = false; this.vol = 0; this.cada = 0; this.voz = new Float32Array(1); this.largo = 1;
    this.port.onmessage = ({ data: d }) => {
      if (d.p) d.p.forEach((v, i) => m.control(i, v));
      if (d.voz) { this.voz = d.voz; this.largo = d.voz.length + Math.round(sampleRate * .6); this.pos = 0; m.preparar(sampleRate); }
      if ('solo' in d) m.solo(d.solo ? 1 : 0);
      if ('on' in d) { if (d.on && !this.on && this.vol < .001) { this.pos = 0; m.preparar(sampleRate); } this.on = d.on; }
    };
  }
  process(_, [s]) {
    const { m } = this, n = s[0].length; if (!this.on && this.vol < 1e-4) { s.forEach(c => c.fill(0)); return true; }
    const e = new Float32Array(m.memory.buffer, m.entrada(), n); for (let i = 0; i < n; i++) { e[i] = this.voz[this.pos] || 0; if (++this.pos >= this.largo) this.pos = 0; }
    m.procesar(n); const L = new Float32Array(m.memory.buffer, m.salida(0), n), R = new Float32Array(m.memory.buffer, m.salida(1), n);
    for (let i = 0; i < n; i++) { this.vol += ((this.on ? 1 : 0) - this.vol) * .001; s[0][i] = L[i] * this.vol; if (s[1]) s[1][i] = R[i] * this.vol; }
    if (++this.cada % 12 === 0) this.port.postMessage({ niv: new Float32Array(m.memory.buffer, m.niveles(), 60).slice(), pos: ((this.pos - this.lat + this.largo) % this.largo) / this.largo, ton: m.tonalidad() });
    return true;
  }
}
registerProcessor('gentio', Oficina);
