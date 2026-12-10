/**
 * The generator. One function, one PRNG stream, four draws per step per voice.
 *
 * Draw order is part of the public contract: plugin/Source/Pattern.cpp mirrors
 * this file and the parity digest test compares the two.
 */

import type { Pattern, Step, StyleId, VoiceId } from "./types.ts";
import { STEP_COUNT, STYLE_IDS, VOICE_ORDER, clamp, styleIndex } from "./types.ts";
import { STYLES, positionWeight } from "./styles.ts";
import { grooveSeed, mulberry32 } from "./rng.ts";

export interface GenerateOptions {
  style: StyleId;
  seed: number;
  temperature: number;
  /** Defaults to the style's value. */
  swing?: number;
  /** Defaults to the style's tempo. */
  bpm?: number;
}

const GHOST_MIN = 30;
const GHOST_RANGE = 24;
const VELOCITY_JITTER = 22;

export function generate(options: GenerateOptions): Pattern {
  const style = STYLES[options.style] ?? STYLES["two-step"];
  const temperature = clamp(Number.isFinite(options.temperature) ? options.temperature : 0, 0, 1);
  const seed = Number.isFinite(options.seed) ? Math.trunc(options.seed) >>> 0 : 1;
  const swing = clamp(options.swing ?? style.swing, 0, 1);
  const bpm = clamp(options.bpm ?? style.bpm, 40, 300);

  const rng = mulberry32(grooveSeed(style.id, seed, temperature));
  const steps: Step[][] = [];

  for (let v = 0; v < VOICE_ORDER.length; v++) {
    const voice = VOICE_ORDER[v];
    const row: Step[] = new Array<Step>(STEP_COUNT);

    for (let s = 0; s < STEP_COUNT; s++) {
      // Fixed draw count, always in this order. Never make these conditional.
      const u1 = rng();
      const u2 = rng();
      const u3 = rng();
      const u4 = rng();

      const baseVelocity = style.base[voice][s];
      const anchor = style.anchors[voice][s];
      let on = baseVelocity > 0;
      let velocity = baseVelocity;
      let micro = 0;
      let ratchet = 1;

      if (!anchor) {
        const weight = positionWeight(voice, s);

        if (on) {
          const keep = u1 >= temperature * style.removeChance[voice] * weight;
          if (!keep) {
            on = false;
            velocity = 0;
          }
        } else if (u1 < temperature * style.addChance[voice] * weight) {
          on = true;
          velocity = GHOST_MIN + Math.floor(u3 * GHOST_RANGE);
        }

        if (on) {
          const jitter = Math.round((u3 * 2 - 1) * temperature * VELOCITY_JITTER);
          velocity = clamp(Math.round(velocity + jitter), 20, 127);
          // Late, never early. Human drummers lay back.
          micro = Math.floor(u2 * temperature * style.humanize);
          if (u4 < temperature * temperature * style.ratchetChance[voice]) {
            ratchet = u2 < 0.5 ? 2 : 3;
          }
        }
      }

      row[s] = { on, velocity: on ? velocity : 0, micro, ratchet };
    }

    steps.push(row);
  }

  return {
    spec: 1,
    style: style.id,
    seed,
    temperature,
    swing,
    bpm,
    steps,
  };
}

/** A new variation of the same groove, keeping style, temperature and swing. */
export function vary(pattern: Pattern, seed: number): Pattern {
  return generate({
    style: pattern.style,
    seed,
    temperature: pattern.temperature,
    swing: pattern.swing,
    bpm: pattern.bpm,
  });
}

/** Human-readable summary used by tests and the CLI. */
export function summarize(pattern: Pattern): string {
  const lines: string[] = [];
  const onset: Record<number, string> = { 1: "x", 2: "*", 3: "#" };
  for (let v = 0; v < VOICE_ORDER.length; v++) {
    let line = VOICE_ORDER[v].padEnd(6);
    for (let s = 0; s < STEP_COUNT; s++) {
      const step = pattern.steps[v][s];
      line += step.on ? (onset[step.ratchet] ?? "x") : ".";
      if (s % 4 === 3) line += " ";
    }
    lines.push(line);
  }
  return lines.join("\n");
}

export function isValidStyle(value: string): value is StyleId {
  return (STYLE_IDS as readonly string[]).includes(value);
}

/** Exposed for the UI: the style list is part of the engine, not the app. */
export function styleList(): Array<{ id: StyleId; name: string; blurb: string; bpm: number }> {
  return STYLE_IDS.map((id) => ({
    id,
    name: STYLES[id].name,
    blurb: STYLES[id].blurb,
    bpm: STYLES[id].bpm,
  }));
}

export function voiceLabel(voice: VoiceId): string {
  return voice;
}

export { styleIndex };
