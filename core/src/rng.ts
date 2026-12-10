/**
 * Deterministic randomness. Two functions, no state, no platform variance.
 *
 * The draw count per (voice, step) is fixed, so stream position never depends
 * on whether a step flipped. That is what keeps the TS and C++ ports in sync.
 */

/** 32-bit FNV-1a over the UTF-16 code units of a string. */
export function fnv1a(text: string): number {
  let hash = 0x811c9dc5;
  for (let i = 0; i < text.length; i++) {
    hash ^= text.charCodeAt(i) & 0xff;
    hash = Math.imul(hash, 0x01000193) >>> 0;
  }
  return hash >>> 0;
}

/** mulberry32: small, fast, good enough for musical decisions. */
export function mulberry32(seed: number): () => number {
  let a = seed >>> 0;
  return function next(): number {
    a = (a + 0x6d2b79f5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

/**
 * Problem-space hash. Temperature is quantized to 1/100 so that 0.30000000001
 * from a slider and 0.30 from a saved file generate the same groove.
 */
export function grooveSeed(style: string, seed: number, temperature: number): number {
  const t = Math.round(temperature * 100);
  return fnv1a(`${style}:${Math.trunc(seed) >>> 0}:${t}`);
}

/** Digest of the step data only. Used as the cross-language parity check. */
export function digest(pattern: { steps: Array<Array<{ on: boolean; velocity: number; micro: number; ratchet: number }>> }): string {
  let text = "";
  for (let v = 0; v < pattern.steps.length; v++) {
    const row = pattern.steps[v];
    for (let s = 0; s < row.length; s++) {
      const step = row[s];
      text += `${v},${s},${step.on ? 1 : 0},${step.velocity},${step.micro},${step.ratchet};`;
    }
  }
  return fnv1a(text).toString(16).padStart(8, "0");
}
