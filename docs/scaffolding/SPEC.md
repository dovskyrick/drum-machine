# Spec

Version 1. This is the contract between `core/` (TypeScript), `plugin/` (C++), and anything
else that claims to generate jungle patterns. Numbers here are normative.

## 1. Timing constants

| constant | value |
| --- | --- |
| steps | 32 (two bars of 16ths) |
| PPQ | 960 |
| ticks per 16th | 240 |
| max swing | 80 ticks (one third of a 16th) |
| MIDI division | 960, format 1 |
| MIDI channel | 10 (index 9) |

A step's position in ticks:

```
swing(step) = step is odd ? round(swing * 80) : 0
ticks(v, step) = step * 240 + swing(step) + micro[v][step]
```

`micro` is always `>= 0` (late, never early). It is in the pattern; swing is not, so swing can be
automated without regenerating and still exports correctly.

## 2. Pattern JSON

```jsonc
{
  "spec": 1,
  "style": "two-step",       // StyleId
  "seed": 7,                 // uint32
  "temperature": 0.35,       // 0..1, quantized to /100 for seeding
  "swing": 0.22,             // 0..1
  "bpm": 174,
  "steps": [                 // voice-major, always 4 x 32
    [ { "on": true, "velocity": 116, "micro": 0, "ratchet": 1 }, ... ],
    ...
  ]
}
```

Voice order is fixed: `kick, snare, hat, perc` (indices 0–3). Consumers must not assume any other
order, and must tolerate unknown style ids (fall back to `two-step`).

## 3. Seeding

```
h = fnv1a32(styleId + ":" + decimal(seed) + ":" + decimal(round(temperature * 100)))
rng = mulberry32(h)
```

`fnv1a32` is the standard 32-bit FNV-1a over the string's character codes. `mulberry32` is the
canonical 32-bit implementation. `seed` is truncated and masked to uint32.

For every voice in `kick, snare, hat, perc`, for every step `0..31`, draw exactly four doubles
`u1..u4` in that order **before** any branch. Conditional draws are a spec violation: they change
the stream position and break parity.

## 4. Generation rules

For each voice, each step:

```
base    = baseVelocity[voice][step]      // 0 means silence
anchor  = anchors[voice][step]
on      = base > 0
velocity = base
micro   = 0
ratchet = 1

if not anchor:
    w = positionWeight(voice, step)
    if on:
        on = u1 >= T * removeChance[voice] * w
    else:
        on = u1 <  T * addChance[voice] * w
        if on: velocity = 30 + floor(u3 * 24)

    if on:
        velocity += round((u3 * 2 - 1) * T * 22)
        velocity  = clamp(round(velocity), 20, 127)
        micro     = floor(u2 * T * humanize)
        if u4 < T*T * ratchetChance[voice]:
            ratchet = u2 < 0.5 ? 2 : 3
```

Anchors ignore all of the above: `on = true`, `velocity = base`, `micro = 0`, `ratchet = 1`.
A silent anchor is a spec violation.

`positionWeight` (identical in both implementations):

| voice | pos 0 | pos 1 | pos 2 | pos 3 |
| --- | --- | --- | --- | --- |
| kick | 0.05 | 0.05 | 0.20 | 0.50 |
| snare | 0.05 | 0.15 | 0.05 | 1.00 |
| hat | 0.55 | 0.70 | 1.00 | 0.70 |
| perc | 0.10 | 0.10 | 0.40 | 1.00 |

`pos = step % 4`.

Style tables (`base` velocities, `anchors`, `addChance`, `removeChance`, `humanize`,
`ratchetChance`) live in `core/src/styles.ts` and `plugin/Source/Pattern.cpp`. They must match
value for value.

## 5. Parity vector

Input:

```json
{ "style": "two-step", "seed": 7, "temperature": 0.35 }
```

Digest definition:

```
for v in 0..3, for s in 0..31:
    append "{v},{s},{on?1:0},{velocity},{micro},{ratchet};"
digest = lowercase hex of fnv1a32(concatenation), zero-padded to 8
```

Expected digest: **`c3379bce`**

Both `core/test/engine.test.ts` and the plugin's `RenderTest`/CTest check this value. If you
change generation, change the vector in this file and in both tests, deliberately.

## 6. MIDI export

- `MThd`, format 1, 5 tracks, division 960.
- Track 0: name `jungle machine`, tempo (`FF 51 03`), 4/4 (`FF 58 04 04 02 18 08`), end.
- Tracks 1–4: name = voice id; notes on channel 10; note numbers 36/38/42/39.
- Note length = `max(12, floor(240 / ratchet) - 60)` ticks.
- Ratchets subdivide the step evenly from `ticks(v, step)`.
- At equal ticks, note-offs sort before note-ons.

## 7. Compatibility

`spec` is bumped for any change that alters the byte values a consumer sees. Adding a style is
additive and does not bump it. Renaming a voice does bump it. The engine version and the pattern
version are the same number.
