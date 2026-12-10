/**
 * Standard MIDI File export, type 1, PPQ 960.
 *
 * Swing and micro-timing are written into the tick positions, so the groove
 * survives the trip into Ableton even without the plugin.
 */

import type { Pattern, VoiceId } from "./types.ts";
import { PPQ, TICKS_PER_STEP, VOICE_NOTES, VOICE_ORDER } from "./types.ts";
import { stepTicks } from "./timing.ts";

const TICKS_PER_32ND = TICKS_PER_STEP / 2;

interface Event {
  tick: number;
  /** 0 = note off, 1 = note on. Offs sort first at equal ticks. */
  order: 0 | 1;
  status: number;
  data1: number;
  data2: number;
}

function vlq(value: number): number[] {
  let v = Math.max(0, Math.round(value));
  const bytes = [v & 0x7f];
  v >>= 7;
  while (v > 0) {
    bytes.unshift((v & 0x7f) | 0x80);
    v >>= 7;
  }
  return bytes;
}

function ascii(text: string): number[] {
  const out: number[] = [];
  for (let i = 0; i < text.length; i++) out.push(text.charCodeAt(i) & 0x7f);
  return out;
}

function metaText(text: string): number[] {
  return [0xff, 0x03, ...vlq(text.length), ...ascii(text)];
}

function chunk(id: string, body: number[]): number[] {
  const length = body.length;
  return [
    ...ascii(id),
    (length >>> 24) & 0xff,
    (length >>> 16) & 0xff,
    (length >>> 8) & 0xff,
    length & 0xff,
    ...body,
  ];
}

function tempoTrack(pattern: Pattern): number[] {
  const usPerQuarter = Math.round(60000000 / Math.max(1, pattern.bpm));
  const body: number[] = [
    ...vlq(0),
    ...metaText("jungle machine"),
    ...vlq(0),
    0xff, 0x51, 0x03,
    (usPerQuarter >> 16) & 0xff,
    (usPerQuarter >> 8) & 0xff,
    usPerQuarter & 0xff,
    ...vlq(0),
    0xff, 0x58, 0x04, 0x04, 0x02, 0x18, 0x08,
    ...vlq(0),
    0xff, 0x2f, 0x00,
  ];
  return chunk("MTrk", body);
}

function voiceTrack(pattern: Pattern, voiceIndex: number): number[] {
  const voice: VoiceId = VOICE_ORDER[voiceIndex];
  const events: Event[] = [];
  const row = pattern.steps[voiceIndex] ?? [];

  for (let step = 0; step < row.length; step++) {
    const cell = row[step];
    if (!cell?.on) continue;

    const tick = stepTicks(pattern, voiceIndex, step);
    const ratchet = Math.max(1, Math.min(3, cell.ratchet));
    const span = Math.floor(TICKS_PER_STEP / ratchet);
    const length = Math.max(12, span - TICKS_PER_32ND / 2);

    for (let k = 0; k < ratchet; k++) {
      const start = tick + k * span;
      events.push({
        tick: start,
        order: 1,
        status: 0x99,
        data1: VOICE_NOTES[voice],
        data2: Math.max(1, Math.min(127, cell.velocity)),
      });
      events.push({
        tick: start + length,
        order: 0,
        status: 0x89,
        data1: VOICE_NOTES[voice],
        data2: 0,
      });
    }
  }

  events.sort((a, b) => a.tick - b.tick || a.order - b.order);

  const body: number[] = [...vlq(0), ...metaText(voice)];
  let lastTick = 0;
  for (const event of events) {
    body.push(...vlq(event.tick - lastTick), event.status, event.data1, event.data2);
    lastTick = event.tick;
  }
  body.push(...vlq(0), 0xff, 0x2f, 0x00);
  return chunk("MTrk", body);
}

export function patternToMidi(pattern: Pattern): Uint8Array {
  const header = chunk("MThd", [
    0x00, 0x01, // format 1
    0x00, 0x05, // five tracks
    (PPQ >> 8) & 0xff, PPQ & 0xff,
  ]);

  const bytes = [
    ...header,
    ...tempoTrack(pattern),
    ...voiceTrack(pattern, 0),
    ...voiceTrack(pattern, 1),
    ...voiceTrack(pattern, 2),
    ...voiceTrack(pattern, 3),
  ];

  return Uint8Array.from(bytes);
}

/** Stable, filesystem-safe name for a groove. */
export function midiFilename(pattern: Pattern): string {
  const temperature = Math.round(pattern.temperature * 100)
    .toString()
    .padStart(2, "0");
  return `${pattern.style}-t${temperature}-s${pattern.seed}.mid`;
}
