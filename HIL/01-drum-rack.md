# 01 — drum rack

Goal: the exported pattern becomes a kit you can play, not a MIDI loop you can only hear.

## 1. Import

- Export from the web app (`↓ midi`). Drop the `.mid` onto an empty MIDI track in Ableton.
- The file is type 1 with five tracks: tempo plus one track per voice, all on channel 10.
  Ableton will ask which tracks to import — import all four, mute the extra ones.
- Verify: kick on 36 (C1), snare 38 (D1), hat 42 (F#1), perc 39 (D#1). If everything lands on one
  pad, the MIDI track was set to a different channel; set the track input to channel 10 or "All".

## 2. Rack layout

Build a Drum Rack with four zones, one per voice. Do not spread one voice across eight pads; that
is an arrangement decision, and arrangement comes later (see 04).

| pad | note | sample direction |
| --- | --- | --- |
| C1 | 36 kick | a clean 909/808 kick, or the kick from a break you love |
| D1 | 38 snare | a break snare with room, not a dry 909 |
| F#1 | 42 hat | closed hat, very short, slightly dirty |
| D#1 | 39 perc | rim / shaker / ride / vinyl noise |

Load each into **Simpler**, not Sampler, unless you need multi-velocity layers.

## 3. Simpler settings for one-shots

```
Sustain mode:   off
Trigger mode:   trigger
Warp:           off (one-shots are already the right length)
Fade in:        0.5-1 ms (kills the click, keeps the transient)
Fade out:       2-5 ms
Velocity -> Vol: 25-40%
Velocity -> Filter Freq: 10-20% (snare and hat only)
```

Velocity mapping is the cheapest humanity you can add. The generator already writes velocity
contours; if Simpler ignores velocity, you lose the ghosts. Check a ghost note at velocity 40 and
an accent at 120 — they must be clearly different in level.

## 4. Choke and phase

- Hats: put closed and open hat in the same choke group if you layer them. A choked hat is what
  makes a 16th-note roll read as one gesture.
- Kick: check phase against the break you are layering. Flip the polarity on one layer and pick the
  version with more low-mid. If it is ambiguous, it is usually the wrong kick.
- Snare: high-pass the layer at 150-200 Hz if you are also using a break; let the break own the
  body, let the layer own the crack.

## 5. Layering the four voices

| voice | layer 1 | layer 2 (optional) |
| --- | --- | --- |
| kick | clean sub kick | a short, filtered break kick for texture |
| snare | dry break snare | a clap or rim, 6-10 dB down, slightly late |
| hat | closed hat | a second hat 15-25 ms late, 12 dB down, panned |
| perc | rim / shaker | vinyl noise or room tone, low level |

Rules:

- Layer by frequency, not by importance. Two kicks both claiming 60 Hz is one kick with phase
  problems.
- Every layer gets its own gain staging; do not stack three samples at 0 dB.
- If the layered snare sounds worse than the single sample, delete the layer. This is allowed.

## 6. Make it playable

- Set the MIDI clip's launch mode to **Toggle** while you audition; back to Trigger when arranging.
- Add a **Velocity MIDI effect** only if you need to re-randomise a printed pattern. Prefer
  regenerating with a new seed in the web app or the plugin's `randomise` button: it is musical,
  a velocity randomiser is not.
- Duplicate the clip, change only the seed, and keep both. Two seeds at the same temperature are a
  better A/B than two different sounds.

## 7. Listen for

- The 3& kick (or the 2& in amen) must be audible as a push, not as a mistake. If it sounds late,
  the sample has too much attack transient; try a rounder kick.
- Ghost snares should be felt more than heard. If you can hum them, they are too loud.
- The hats should be the quietest thing that still makes you nod.
