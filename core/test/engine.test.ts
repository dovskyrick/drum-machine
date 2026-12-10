import test from "node:test";
import assert from "node:assert/strict";

import {
  STYLE_IDS,
  STEP_COUNT,
  VOICE_ORDER,
  STYLES,
  digest,
  generate,
  midiFilename,
  patternToMidi,
  stepTicks,
  swingOffset,
  vary,
  type Pattern,
} from "../src/index.ts";

const REFERENCE = { style: "two-step" as const, seed: 7, temperature: 0.35 };

test("same inputs produce the same pattern", () => {
  const a = generate(REFERENCE);
  const b = generate(REFERENCE);
  assert.deepEqual(a, b);
});

test("temperature is quantized to 1/100 before seeding", () => {
  const a = generate({ ...REFERENCE, temperature: 0.3 });
  const b = generate({ ...REFERENCE, temperature: 0.3000001 });
  assert.equal(digest(a), digest(b));
});

test("temperature 0 is exactly the base pattern", () => {
  for (const style of STYLE_IDS) {
    const pattern = generate({ style, seed: 3, temperature: 0 });
    const def = STYLES[style];
    for (let v = 0; v < VOICE_ORDER.length; v++) {
      const voice = VOICE_ORDER[v];
      for (let s = 0; s < STEP_COUNT; s++) {
        const cell = pattern.steps[v][s];
        const base = def.base[voice][s];
        assert.equal(cell.on, base > 0, `${style}/${voice}/${s} on`);
        if (base > 0) {
          // Anchors and non-anchors both keep the base velocity at T=0.
          const expected = def.anchors[voice][s] ? base : base;
          assert.equal(cell.velocity, expected, `${style}/${voice}/${s} velocity`);
        }
        assert.equal(cell.micro, 0, `${style}/${voice}/${s} micro`);
        assert.equal(cell.ratchet, 1, `${style}/${voice}/${s} ratchet`);
      }
    }
  }
});

test("anchors survive maximum temperature", () => {
  for (const style of STYLE_IDS) {
    const pattern = generate({ style, seed: 99, temperature: 1 });
    const def = STYLES[style];
    for (let v = 0; v < VOICE_ORDER.length; v++) {
      const voice = VOICE_ORDER[v];
      for (let s = 0; s < STEP_COUNT; s++) {
        if (!def.anchors[voice][s]) continue;
        const cell = pattern.steps[v][s];
        assert.equal(cell.on, true, `${style}/${voice}/${s} lost its anchor`);
        assert.equal(cell.velocity, def.base[voice][s], `${style}/${voice}/${s} velocity`);
        assert.equal(cell.micro, 0, `${style}/${voice}/${s} micro`);
      }
    }
  }
});

test("values stay in range and hats always exist", () => {
  for (const style of STYLE_IDS) {
    for (let seed = 0; seed < 40; seed++) {
      const pattern = generate({ style, seed, temperature: seed / 39 });
      for (let v = 0; v < VOICE_ORDER.length; v++) {
        let hits = 0;
        for (let s = 0; s < STEP_COUNT; s++) {
          const cell = pattern.steps[v][s];
          if (cell.on) {
            hits++;
            assert.ok(cell.velocity >= 1 && cell.velocity <= 127, "velocity range");
            assert.ok(cell.velocity >= 20, "generated hits are audible");
            assert.ok(cell.micro >= 0 && cell.micro <= 28, "micro range");
            assert.ok(cell.ratchet >= 1 && cell.ratchet <= 3, "ratchet range");
          } else {
            assert.equal(cell.velocity, 0, "silent steps have no velocity");
          }
        }
        if (VOICE_ORDER[v] === "hat") assert.ok(hits > 0, `${style} lost its hats`);
      }
    }
  }
});

test("different seeds move the groove", () => {
  const a = generate({ style: "amen", seed: 1, temperature: 0.6 });
  const b = generate({ style: "amen", seed: 2, temperature: 0.6 });
  assert.notEqual(digest(a), digest(b));
});

test("vary keeps style, temperature and swing", () => {
  const base = generate({ style: "ragga", seed: 5, temperature: 0.5, swing: 0.4 });
  const next = vary(base, 6);
  assert.equal(next.style, base.style);
  assert.equal(next.temperature, base.temperature);
  assert.equal(next.swing, base.swing);
  assert.equal(next.seed, 6);
});

test("swing shifts odd 16ths by up to a third of a step", () => {
  const pattern = generate(REFERENCE);
  pattern.swing = 0.5;
  assert.equal(swingOffset(0.5), 40);
  assert.equal(swingOffset(1), 80);
  const even = stepTicks(pattern, 0, 0);
  const odd = stepTicks(pattern, 0, 1);
  assert.equal(even, pattern.steps[0][0].micro);
  assert.equal(odd, 240 + 40 + pattern.steps[0][1].micro);
});

test("parity digest is stable", () => {
  assert.equal(digest(generate(REFERENCE)), "c3379bce");
});

test("MIDI export is a valid type-1 file with five tracks", () => {
  const pattern = generate(REFERENCE);
  const bytes = patternToMidi(pattern);

  assert.equal(String.fromCharCode(...bytes.slice(0, 4)), "MThd");
  assert.equal(bytes[8], 0x00);
  assert.equal(bytes[9], 0x01, "format 1");
  assert.equal(bytes[10], 0x00);
  assert.equal(bytes[11], 0x05, "five tracks");
  assert.equal((bytes[12] << 8) | bytes[13], 960);

  let offset = 14;
  const names: string[] = [];
  let noteOns = 0;
  for (let track = 0; track < 5; track++) {
    assert.equal(String.fromCharCode(...bytes.slice(offset, offset + 4)), "MTrk");
    const length =
      (bytes[offset + 4] << 24) | (bytes[offset + 5] << 16) | (bytes[offset + 6] << 8) | bytes[offset + 7];
    const body = bytes.slice(offset + 8, offset + 8 + length);
    offset += 8 + length;

    for (let i = 0; i < body.length; i++) {
      if (body[i] === 0xff && body[i + 1] === 0x03) {
        const len = body[i + 2];
        names.push(String.fromCharCode(...body.slice(i + 3, i + 3 + len)));
      }
      if (body[i] === 0x99) noteOns++;
    }
  }

  assert.deepEqual(names, ["jungle machine", ...VOICE_ORDER]);
  assert.ok(noteOns > 16, "expected a useful number of notes");
  assert.match(midiFilename(pattern), /^two-step-t35-s7\.mid$/);
});

test("swing and micro survive MIDI export", () => {
  const base = generate({ style: "amen", seed: 11, temperature: 0 });
  const swung = generate({ style: "amen", seed: 11, temperature: 0, swing: 1 });
  const a = patternToMidi(base);
  const b = patternToMidi(swung);
  assert.notDeepEqual(a, b, "swing must change the exported ticks");
  assert.equal(a.length, b.length, "same number of events");
});

test("pattern evaluates cleanly as data", () => {
  const pattern: Pattern = generate(REFERENCE);
  assert.equal(JSON.parse(JSON.stringify(pattern)).steps.length, 4);
});
