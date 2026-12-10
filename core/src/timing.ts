/**
 * Timing math. A step's tick position is derived, never stored, so swing can
 * change without regenerating the pattern (and survives MIDI export).
 */

import type { Pattern } from "./types.ts";
import { TICKS_PER_STEP } from "./types.ts";

/** One third of a 16th at PPQ 960. The classic MPC maximum is a third. */
export const MAX_SWING_TICKS = 80;

export function swingOffset(swing: number): number {
  const s = Math.min(1, Math.max(0, swing));
  return Math.round(s * MAX_SWING_TICKS);
}

export function stepTicks(pattern: Pattern, voice: number, step: number): number {
  const offset = step % 2 === 1 ? swingOffset(pattern.swing) : 0;
  const micro = pattern.steps[voice]?.[step]?.micro ?? 0;
  return step * TICKS_PER_STEP + offset + micro;
}

/** Seconds per 16th at a given tempo, for the Web Audio scheduler. */
export function stepSeconds(bpm: number): number {
  return 60 / Math.max(1, bpm) / 4;
}
