# Voice synthesis

The web app and the VST3 must sound like the same instrument. They do not share code, so they
share numbers. This file is that contract.

Design constraints: no samples, no external DSP libraries, no voice that needs more than one
oscillator and one noise source, and nothing that cannot be rendered in 20 lines of C++ or
Web Audio.

All envelopes are exponential-decay approximations (`exp(-t / tau)`) multiplied by a short
attack ramp of 2–5 ms to avoid clicks. All levels are linear gains before the master stage.

## kick — "the 1"

| stage | value |
| --- | --- |
| body | sine, pitch 150 Hz → 47 Hz, exponential glide, tau 32 ms |
| click | high-passed noise, 4 ms, gain 0.25 × velocity |
| amplitude | attack 2 ms, decay tau 300 ms |
| velocity curve | gain = (v/127)^1.6 |

The pitch glide must finish before the amplitude does, otherwise the tail becomes a boom. Target:
audible pitch at 0 ms, inaudible pitch movement by 120 ms.

## snare — "the conversation"

| stage | value |
| --- | --- |
| body | triangle 185 Hz, tau 60 ms, gain 0.5 |
| noise | white noise → band-pass 1.9 kHz, Q 0.9, tau 130 ms |
| rattle | second noise band at 5.2 kHz, tau 70 ms, gain 0.25 |
| amplitude | attack 1 ms, decay tau 160 ms |

At low velocity the noise band should dominate and the body should nearly vanish — that is the
ghost note. Do not scale both layers by the same curve; scale the body by `v²` and the noise by `v`.

## hat — "time"

| stage | value |
| --- | --- |
| source | white noise → high-pass 7.5 kHz, Q 0.7 |
| amplitude | attack 0.5 ms, decay tau 28 ms (closed) |
| velocity | gain = (v/127)^1.2, brightness follows velocity |

A ratchet of 2 divides the step in half and re-triggers; a ratchet of 3 divides it in thirds. The
hat must be short enough that a ratchet reads as a roll and not as a smear.

## perc — "taste"

| stage | value |
| --- | --- |
| body | sine 420 Hz → 300 Hz, tau 40 ms, gain 0.3 |
| noise | band-pass 1.1 kHz, Q 3.5, tau 55 ms |
| amplitude | attack 1 ms, decay tau 90 ms |

Deliberately dry and narrow. In Ableton this is the voice that gets replaced by a rim, shaker or
ride sample; in the instrument it exists so the pattern has a fourth lane.

## master stage

```
sum → drive (tanh, 0…1 → pre-gain 1…3.5) → gain (dB) → soft clip at 0.98
```

Drive is post-voice, pre-gain, and must not be applied per voice: the point is that the drums
compress into each other, which is what makes a break sound like a break.

## Voice mapping (MIDI)

| note | voice |
| --- | --- |
| 36 (C1) | kick |
| 38 (D1) | snare |
| 42 (F#1) | hat |
| 39 (D#1) | perc |

Notes outside this map are ignored by the plugin's internal synth but still pass through to the
host if MIDI thru is enabled. In the web app the map is used only for the exported MIDI file.
