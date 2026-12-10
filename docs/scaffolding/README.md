# Scaffolding

The scaffolding is the musical argument. It answers three questions before any code exists:

1. What is the smallest grid that can express a jungle break?
2. What does "temperature" change, and what must it never change?
3. Where does the groove come from when all the notes are on a 16th grid?

Everything downstream — the browser sequencer, the VST3, the Ableton recipes, the MIDI export —
is a rendering of the answers below.

---

## 1. The grid

**32 steps, 16th notes, 4/4, two bars.** One bar is too short for call-and-response; four bars
turn a loop into an arrangement. Jungle's signature is a two-bar sentence: statement in bar one,
answer in bar two.

```
bar 1                                bar 2
1 . . . 2 . . . 3 . . . 4 . . .  |  1 . . . 2 . . . 3 . . . 4 . . .
0 1 2 3 4 5 6 7 8 9 …             |  16 …
```

Four voices, because four is what a drummer has and what a breakbeat implies:

| voice | role | GM note |
| --- | --- | --- |
| kick | weight, the downbeat contract | 36 |
| snare | the backbeat, the conversation | 38 |
| hat | time, shuffle, anxiety | 42 |
| perc | taste: rim, shaker, ride, ghost | 39 |

A step is not a boolean. It carries `velocity` (1–127), `micro` (signed ticks of human drift)
and `ratchet` (1–3 subdivisions). A grid of booleans cannot swing, ghost, or flam.

---

## 2. The grammar

Every style is defined as *base hits* plus *anchors* plus *mutable positions*.

**Anchors never move.** They are the contract with the dancer: the kick on the one, the snare on
two and four. If temperature could delete the backbeat, the result is not a variation, it is a
different genre.

| style | bpm | kick | snare | character |
| --- | --- | --- | --- | --- |
| two-step | 174 | 1, 3& | 2, 4 | the default; space between hits |
| amen | 172 | 1, 2&, 3, 4& | 2, 4 + ghosts | chopped, restless, hip-hop DNA |
| halftime | 174 | 1 | 3 | half the perceived tempo, twice the weight |
| ragga | 176 | 1, 2&, 3& | 2, 4 + dense ghosts | dancehall phrasing, rolling |
| roller | 174 | 1, 3 | 2, 4 | liquid; hats do the work |

The base patterns are deliberately plain. For example two-step is:

```
kick  x . . . . . . . . . x . . . . .   (x2 over 32 steps, with the 3& push)
snare . . . . x . . . . . . . x . . .
hat   x . x . x . x . x . x . x . x .
perc  . . . . . . . . . . . . . . . .
```

The 3& kick is what makes it *two-step* rather than four-on-the-floor. That single displaced
16th is the whole genre in one character.

---

## 3. Temperature

Temperature `T ∈ [0, 1]` is the only creative control. It does one thing: it moves probability
mass from "the pattern as written" toward "the pattern plus its plausible neighbours".

At `T = 0` the output is exactly the base pattern, velocities flat, no ghosts, no drift.
At `T = 1` the pattern is maximally syncopated but still anchored, still in style.

Temperature has four independent effects, applied in this order:

### 3.1 Insertion and deletion

Non-anchor steps flip with probability `T × chance[voice] × positionWeight(voice, step)`.

`positionWeight` is where the musical knowledge lives. A ghost snare on the "a" (last 16th of a
beat) is idiomatic; a ghost snare on the downbeat is a mistake. So the weight function is steep:

```
snare  "a" = 1.00   "e" = 0.15   elsewhere = 0.05
hat    off-8th = 1.00   on-8th = 0.55   other 16ths = 0.70
perc   "a" = 1.00   off-8th = 0.40   elsewhere = 0.10
kick   "a" = 0.50   off-8th = 0.20   elsewhere = 0.05
```

Deletion uses the same position weight, but a smaller coefficient: removing an existing hit is
more destructive than adding a ghost. At equal temperature, insertions outnumber deletions.

### 3.2 Velocity

`velocity = base ± (T × 22)` with the noise drawn from the same stream as the flip. Ghosts sit
at 28–52, accents at 100–127. The result is a velocity contour, not a velocity randomiser: the
first hit of each bar keeps its accent because its base velocity is high.

### 3.3 Micro-timing

Late, never early. `micro = floor(u × T × humanize)` ticks, where `humanize` is 16 ticks
(≈16.7 ms at 174 bpm) for two-step and 28 for amen/ragga. Human drummers lay back; they do not
push. Micro-timing is what stops a quantized loop from sounding like a spreadsheet.

### 3.4 Ratchets

At `T > 0.6`, hats and snares can subdivide into 2 or 3 hits (`T² × ratchetChance`). This is the
"roll" in jungle: a fill made of the same hit repeated, not a new sample.

---

## 4. Swing

Swing is separate from temperature and is applied at playback, not baked into the pattern.

```
offset(step) = (step is odd 16th) ? round(swing × 80) : 0
time(step)   = step × 240 + offset + micro      // ticks, PPQ 960
```

`80` ticks is exactly one third of a 16th, the classic MPC maximum. Swing must survive MIDI
export, so it is written into the event ticks rather than left to a groove template.

---

## 5. Determinism

A groove you cannot recall is not an instrument. So:

- one seeded PRNG (`mulberry32`, 32-bit) per pattern;
- seed derived from `fnv1a(style + ":" + seed + ":" + round(T × 100))`;
- a fixed number of PRNG draws per voice per step, whether or not the step flips;
- all arithmetic in integers or IEEE doubles with no platform-specific ordering.

The second rule is the important one. If the draw count depended on state, adding a single
insertion rule would re-shuffle every later step, and TS and C++ would drift apart silently.
Fixed draws make the stream position a function of `(voice, step)` only.

---

## 6. Why this survives being ported

The engine has no audio in it. It produces a `Pattern` value; playback is somebody else's job.

```
Pattern ──► WebAudio engine      (web)
        ──► JUCE synth voices    (plugin)
        ──► Standard MIDI File   (Ableton, HIL)
```

That seam is why the web app and the VST3 can share one definition of "amen at 0.4", and why a
pattern can be exported as MIDI and taken into Ableton without the plugin installed.

---

## 7. What is deliberately missing

No sample loading, no per-step pitch, no polyrhythm, no song mode, no AI. Each of those is a
real feature, but none is needed to prove the grammar. Minimalism here is not a lack of ambition;
it is a refusal to let the instrument become a DAW.

See `SPEC.md` for the data contract and `VOICES.md` for the synthesis of the four drums.
