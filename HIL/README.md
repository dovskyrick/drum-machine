# HIL — human in the loop

The generator gives you a pattern. It cannot give you a record. These files are the part that
needs ears, a reference track, and a decision.

**HIL** = human in the loop. Every recipe here assumes the pattern already exists — as a MIDI file
from the web app, or as audio/MIDI from the VST3 — and describes what to do with it inside
Ableton Live. Each file is independent. Read the one you need.

| file | when you need it |
| --- | --- |
| [00-setup.md](00-setup.md) | start of every session: rack, gain staging, references |
| [01-drum-rack.md](01-drum-rack.md) | turning the exported MIDI into a playable kit |
| [02-transient-and-weight.md](02-transient-and-weight.md) | the drums are there but they do not hit |
| [03-space-and-texture.md](03-space-and-texture.md) | the drums hit but they sound like a loop |
| [04-jungle-moves.md](04-jungle-moves.md) | the tune needs to sound like *jungle*, not 4/4 with fast hats |
| [05-variation-and-resampling.md](05-variation-and-resampling.md) | bar 32 exists and nothing has changed |
| [06-checklist.md](06-checklist.md) | before you bounce |

## The loop

```
web app / VST3
   │  pattern (seed, temperature)
   ▼
MIDI file  ──►  Drum Rack  ──►  texture chain  ──►  resample  ──►  chop / arrange
   ▲                                                              │
   └──────────────── same seed, new temperature ◄─────────────────┘
```

Two rules that keep this honest:

1. **Never fix a rhythm problem with a sound, and never fix a sound problem with a rhythm.**
   If the groove is wrong at temperature 0.2, a saturator will not save it.
2. **Bounce decisions.** Once a texture chain sounds right, resample it. A chain you keep tweaking
   is a chain you never finish.

## The four voices, and what Ableton should do to each

| voice | job in the mix | usual Ableton moves |
| --- | --- | --- |
| kick | weight and downbeat | transient shape, mono, light clip, sidechain source |
| snare | the backbeat conversation | parallel room, transient, 200 Hz body check |
| hat | time and anxiety | high-pass, slight pan, short room, very low level |
| perc | taste | filter, delay throws, wide pan, almost inaudible |

If you can remove the perc lane and the groove still works, the perc lane is doing its job.
If you can remove the hats and it still works, the hats are too quiet.
