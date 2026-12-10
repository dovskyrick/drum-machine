/**
 * The data contract. Everything in the repo speaks this and nothing else.
 * Keep this file free of runtime dependencies: `core` must be importable by
 * node, vite, and (as a port) a C++ compiler.
 */

export const SPEC_VERSION = 1 as const;
export const STEP_COUNT = 32;
export const PPQ = 960;
export const TICKS_PER_STEP = 240;

export type VoiceId = "kick" | "snare" | "hat" | "perc";

export const VOICE_ORDER: readonly VoiceId[] = ["kick", "snare", "hat", "perc"];

/** General MIDI drum notes. Used by the exporter and the plugin's synth. */
export const VOICE_NOTES: Readonly<Record<VoiceId, number>> = {
  kick: 36,
  snare: 38,
  hat: 42,
  perc: 39,
};

export interface Step {
  /** Is the voice triggered on this 16th? */
  on: boolean;
  /** MIDI velocity, 1..127. 0 only when `on` is false. */
  velocity: number;
  /** Late drift in ticks (PPQ 960), always >= 0. Swing is added at playback. */
  micro: number;
  /** Subdivisions of the step: 1 (plain), 2 or 3 (roll). */
  ratchet: number;
}

/** Voice-major: `steps[voiceIndex][stepIndex]`, 4 x 32. */
export interface Pattern {
  spec: typeof SPEC_VERSION;
  style: StyleId;
  seed: number;
  /** 0..1, quantized to 1/100 before hashing. */
  temperature: number;
  /** 0..1, 1 is a full third-of-a-16th push. */
  swing: number;
  bpm: number;
  steps: Step[][];
}

export type StyleId = "two-step" | "amen" | "halftime" | "ragga" | "roller";

/**
 * A style is a base pattern plus the rules for leaving it. All per-voice maps
 * are keyed by VoiceId; `base` holds velocities (0 = silent) for all 32 steps.
 */
export interface StyleDef {
  id: StyleId;
  name: string;
  blurb: string;
  bpm: number;
  swing: number;
  base: Readonly<Record<VoiceId, number[]>>;
  anchors: Readonly<Record<VoiceId, boolean[]>>;
  /** Maximum insertion probability per step at T = 1 before position weighting. */
  addChance: Readonly<Record<VoiceId, number>>;
  /** Maximum deletion probability per existing step at T = 1. */
  removeChance: Readonly<Record<VoiceId, number>>;
  /** Maximum late drift in ticks at T = 1. */
  humanize: number;
  /** Probability of a 2x/3x ratchet at T = 1, before T² scaling. */
  ratchetChance: Readonly<Record<VoiceId, number>>;
}

export const STYLE_IDS: readonly StyleId[] = [
  "two-step",
  "amen",
  "halftime",
  "ragga",
  "roller",
];

export function styleIndex(style: StyleId): number {
  const i = STYLE_IDS.indexOf(style);
  return i < 0 ? 0 : i;
}

export function voiceIndex(voice: VoiceId): number {
  const i = VOICE_ORDER.indexOf(voice);
  return i < 0 ? 0 : i;
}

export function clamp(value: number, min: number, max: number): number {
  return value < min ? min : value > max ? max : value;
}

export function emptyStep(): Step {
  return { on: false, velocity: 0, micro: 0, ratchet: 1 };
}
