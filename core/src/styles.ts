/**
 * The grammar. Base patterns are plain on purpose: temperature supplies the
 * life, anchors supply the contract with the dancer.
 *
 * Base values are velocities (0 = no hit) so the pattern carries accent from
 * the start. Anchors are never mutated.
 */

import type { StyleDef, StyleId, VoiceId } from "./types.ts";
import { STEP_COUNT } from "./types.ts";

function hits(map: Record<number, number>): number[] {
  const row = new Array<number>(STEP_COUNT).fill(0);
  for (const key of Object.keys(map)) {
    const index = Number(key);
    row[index] = map[index];
  }
  return row;
}

function anchors(steps: number[]): boolean[] {
  const row = new Array<boolean>(STEP_COUNT).fill(false);
  for (const step of steps) row[step] = true;
  return row;
}

function eighthNotes(onBeat: number, offBeat: number): number[] {
  const map: Record<number, number> = {};
  for (let s = 0; s < STEP_COUNT; s += 2) {
    map[s] = s % 4 === 0 ? onBeat : offBeat;
  }
  return hits(map);
}

function sixteenths(accent: number, weak: number): number[] {
  const map: Record<number, number> = {};
  for (let s = 0; s < STEP_COUNT; s++) {
    map[s] = s % 4 === 0 ? accent : s % 2 === 0 ? accent - 8 : weak;
  }
  return hits(map);
}

const backbeat = [4, 12, 20, 28];

export const STYLES: Readonly<Record<StyleId, StyleDef>> = {
  "two-step": {
    id: "two-step",
    name: "two-step",
    blurb: "space between the hits; the 3& kick does the talking",
    bpm: 174,
    swing: 0.16,
    base: {
      kick: hits({ 0: 116, 10: 86, 16: 116, 26: 86 }),
      snare: hits({ 4: 120, 12: 120, 20: 120, 28: 120 }),
      hat: eighthNotes(78, 62),
      perc: hits({}),
    },
    anchors: {
      kick: anchors([0, 16]),
      snare: anchors(backbeat),
      hat: anchors([]),
      perc: anchors([]),
    },
    addChance: { kick: 0.12, snare: 0.2, hat: 0.34, perc: 0.3 },
    removeChance: { kick: 0.1, snare: 0.06, hat: 0.22, perc: 0.2 },
    humanize: 16,
    ratchetChance: { kick: 0.02, snare: 0.06, hat: 0.2, perc: 0.05 },
  },

  amen: {
    id: "amen",
    name: "amen",
    blurb: "chopped and restless; ghosts on the a, kick pushing the 2&",
    bpm: 172,
    swing: 0.22,
    base: {
      kick: hits({ 0: 118, 6: 96, 10: 104, 16: 118, 22: 96, 26: 104 }),
      snare: hits({ 4: 120, 11: 44, 12: 120, 20: 120, 27: 44, 28: 120 }),
      hat: eighthNotes(74, 58),
      perc: hits({ 15: 46, 31: 46 }),
    },
    anchors: {
      kick: anchors([0, 16]),
      snare: anchors(backbeat),
      hat: anchors([]),
      perc: anchors([]),
    },
    addChance: { kick: 0.18, snare: 0.32, hat: 0.4, perc: 0.34 },
    removeChance: { kick: 0.12, snare: 0.1, hat: 0.24, perc: 0.24 },
    humanize: 28,
    ratchetChance: { kick: 0.02, snare: 0.12, hat: 0.24, perc: 0.06 },
  },

  halftime: {
    id: "halftime",
    name: "halftime",
    blurb: "half the perceived tempo, twice the weight",
    bpm: 174,
    swing: 0.08,
    base: {
      kick: hits({ 0: 122, 16: 122 }),
      snare: hits({ 8: 122, 24: 122 }),
      hat: eighthNotes(66, 52),
      perc: hits({ 23: 44 }),
    },
    anchors: {
      kick: anchors([0, 16]),
      snare: anchors([8, 24]),
      hat: anchors([]),
      perc: anchors([]),
    },
    addChance: { kick: 0.09, snare: 0.14, hat: 0.44, perc: 0.4 },
    removeChance: { kick: 0.06, snare: 0.04, hat: 0.26, perc: 0.24 },
    humanize: 10,
    ratchetChance: { kick: 0.01, snare: 0.05, hat: 0.18, perc: 0.04 },
  },

  ragga: {
    id: "ragga",
    name: "ragga",
    blurb: "dancehall phrasing, dense ghosts, rolling hats",
    bpm: 176,
    swing: 0.28,
    base: {
      kick: hits({ 0: 118, 7: 92, 10: 100, 16: 118, 23: 92, 26: 100 }),
      snare: hits({ 4: 118, 6: 40, 12: 118, 14: 44, 20: 118, 22: 40, 28: 118, 30: 44 }),
      hat: sixteenths(70, 46),
      perc: hits({ 15: 48, 31: 48 }),
    },
    anchors: {
      kick: anchors([0, 16]),
      snare: anchors(backbeat),
      hat: anchors([]),
      perc: anchors([]),
    },
    addChance: { kick: 0.16, snare: 0.3, hat: 0.46, perc: 0.4 },
    removeChance: { kick: 0.1, snare: 0.08, hat: 0.28, perc: 0.24 },
    humanize: 24,
    ratchetChance: { kick: 0.02, snare: 0.1, hat: 0.22, perc: 0.06 },
  },

  roller: {
    id: "roller",
    name: "roller",
    blurb: "liquid; straight kick, the hats carry the motion",
    bpm: 174,
    swing: 0.12,
    base: {
      kick: hits({ 0: 116, 8: 84, 16: 116, 24: 84 }),
      snare: hits({ 4: 120, 12: 120, 20: 120, 28: 120 }),
      hat: sixteenths(64, 42),
      perc: hits({ 15: 42, 31: 42 }),
    },
    anchors: {
      kick: anchors([0, 16]),
      snare: anchors(backbeat),
      hat: anchors([]),
      perc: anchors([]),
    },
    addChance: { kick: 0.12, snare: 0.18, hat: 0.42, perc: 0.3 },
    removeChance: { kick: 0.12, snare: 0.06, hat: 0.2, perc: 0.2 },
    humanize: 12,
    ratchetChance: { kick: 0.01, snare: 0.05, hat: 0.26, perc: 0.04 },
  },
};

/**
 * Where a mutation is musically allowed, as a multiplier on the style chance.
 * This function is duplicated in plugin/Source/Pattern.cpp and must not drift.
 */
export function positionWeight(voice: VoiceId, step: number): number {
  const pos = step % 4;
  switch (voice) {
    case "snare":
      return pos === 3 ? 1 : pos === 1 ? 0.15 : 0.05;
    case "hat":
      return pos === 2 ? 1 : pos === 0 ? 0.55 : 0.7;
    case "perc":
      return pos === 3 ? 1 : pos === 2 ? 0.4 : 0.1;
    case "kick":
      return pos === 3 ? 0.5 : pos === 2 ? 0.2 : 0.05;
  }
}
