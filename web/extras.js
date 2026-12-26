// Voz sintética de muestra, WAV de 24 bits y ZIP sin compresión.
function vozDemo(sr) {
  const TAU = 2 * Math.PI, F = { a: [730, 1150, 2600, 3300], o: [480, 850, 2500, 3200], e: [480, 1750, 2500, 3300] }, B = [90, 110, 160, 220], A = [1, .55, .28, .16];
  const S = [[0, .5, 57, 'o'], [.5, .5, 60, 'o'], [1, 1.3, 64, 'a'], [2.3, .7, 62, 'a'], [3, 1.6, 60, 'e'], [5, .5, 60, 'o'], [5.5, .5, 62, 'o'], [6, 1.2, 65, 'a'], [7.2, .7, 64, 'a'], [7.9, 1.7, 57, 'o']];
  let sem = 39509; const r = () => (sem = (sem * 16807) % 2147483647) / 2147483647, n = Math.round(10 * sr), y = new Float32Array(n), z = B.map(() => [0, 0]), cur = [...F.o]; let ph = 0, f0 = 220, env = 0, j = 0, jit = 0, gl = 0;
  for (let i = 0; i < n; i++) {
    const t = i / sr; while (j < S.length - 1 && t >= S[j + 1][0]) j++; const s = S[j], u = t - s[0], on = u < s[1], w = r() * 2 - 1;
    env += ((on ? .85 + .15 * Math.sin(Math.min(1, u / s[1]) * Math.PI) : 0) - env) * (on ? 14 : 11) / sr; jit += (w - jit) * 40 / sr;
    f0 += (440 * 2 ** ((s[2] - 69) / 12) - f0) * 26 / sr; ph += f0 * (1 + jit * .12 + .009 * Math.sin(TAU * 5.3 * t) * Math.min(1, u / .5)) / sr; if (ph >= 1) ph -= 1;
    const p = ph < .42 ? .5 - .5 * Math.cos(Math.PI * ph / .42) : ph < .6 ? Math.cos(Math.PI / 2 * (ph - .42) / .18) : 0, d = p - gl; gl = p;
    const src = d * 13200 / f0 * .02 * sr / 44100 + w * .004 * (.3 + p); let o = 0;
    for (let k = 0; k < 4; k++) { cur[k] += (F[s[3]][k] - cur[k]) * 22 / sr; const R = Math.exp(-Math.PI * B[k] / sr), q = src + 2 * R * Math.cos(TAU * cur[k] / sr) * z[k][0] - R * R * z[k][1]; z[k][1] = z[k][0]; z[k][0] = q; o += q * A[k] * (k % 2 ? -1 : 1) * cur[k] / 700; }
    y[i] = o * env;
  }
  let m = 0; for (const v of y) m = Math.max(m, Math.abs(v)); for (let i = 0; i < n; i++) y[i] *= .5 / m; return y;
}
function wav24(L, R, sr) {
  const n = L.length, b = new DataView(new ArrayBuffer(44 + n * 6)), S = (o, s) => [...s].forEach((q, i) => b.setUint8(o + i, q.charCodeAt(0)));
  S(0, 'RIFF'); b.setUint32(4, 36 + n * 6, true); S(8, 'WAVEfmt '); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 2, true); b.setUint32(24, sr, true); b.setUint32(28, sr * 6, true); b.setUint16(32, 6, true); b.setUint16(34, 24, true); S(36, 'data'); b.setUint32(40, n * 6, true);
  let o = 44; for (let i = 0; i < n; i++) for (const c of [L, R]) { const v = Math.round(Math.max(-1, Math.min(1, c[i])) * 8388607); b.setUint8(o++, v & 255); b.setUint8(o++, v >> 8 & 255); b.setUint8(o++, v >> 16 & 255); } return new Uint8Array(b.buffer);
}
function zip1(name, d) {
  const tb = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xEDB88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; }); let c = ~0; for (const x of d) c = tb[(c ^ x) & 255] ^ (c >>> 8); c = ~c >>> 0;
  const le = (n, v) => Array.from({ length: n }, (_, i) => Math.floor(v / 2 ** (8 * i)) & 255), nm = [...name].map(q => q.charCodeAt(0)), h = [...le(2, 20), ...le(4, 0), ...le(2, 0), ...le(2, 33), ...le(4, c), ...le(4, d.length), ...le(4, d.length), ...le(2, nm.length), ...le(2, 0)];
  const dir = Uint8Array.from([80, 75, 1, 2, ...le(2, 20), ...h, ...le(2, 0), ...le(2, 0), ...le(2, 0), ...le(4, 0), ...le(4, 0), ...nm]);
  return new Blob([Uint8Array.from([80, 75, 3, 4, ...h, ...nm]), d, dir, Uint8Array.from([80, 75, 5, 6, 0, 0, 0, 0, ...le(2, 1), ...le(2, 1), ...le(4, dir.length), ...le(4, 30 + nm.length + d.length), 0, 0])]);
}
