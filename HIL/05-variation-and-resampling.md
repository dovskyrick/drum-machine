# 05 — variation and resampling

A two-bar loop is a sketch. This is how it becomes 5 minutes without adding a single new sound.

## 1. Generate a family, not a loop

Before arranging, make four clips that are the same groove at four temperatures:

```
A   seed 42   t 0.10   intro / verse
B   seed 42   t 0.35   main
C   seed 42   t 0.70   fill / tension
D   seed 43   t 0.35   answer phrase
```

Same seed means the anchors are identical; the difference is only how far the pattern drifts. That
is why these four clips sound like one drummer instead of four random loops. Export each as MIDI,
or save each as a plugin preset.

## 2. Automate temperature in the plugin

If you use the VST3, temperature is a host parameter:

1. Click **Configure** on the device and enable `Temperature` (and `Seed`).
2. In the arrangement, automate temperature in **steps on bar lines**, not smooth curves.
3. The plugin regenerates the pattern when the value changes, so a curve produces a staircase of
   patterns. That is fine, but write it deliberately:

```
bars 1-8     0.10
bars 9-16    0.25
bars 17-24   0.45
bar 25       0.85   (fill)
bar 26       0.35
```

Do not automate temperature on every bar. It will sound like a bug, because the whole pattern
re-rolls, not just one note.

## 3. Resample the drum bus (the main workflow)

1. Create an audio track, input = the drum bus, monitor off.
2. Record 8 bars of the current section.
3. Name the clip with seed, temperature and style: `amen-42-t35-8bars`.
4. Crop to the bar, warp off, and move it to the arrangement.
5. Mute the MIDI/plugin track and keep it. You will need it again for the next section.

Why: a printed loop with all the texture is a stable building block. A live chain is a moving
target, and every automation change you make later will alter the loop you already arranged.

## 4. Chop the printed loop for variation

With one 8-bar print you can make an entire arrangement with no new generation:

- **Remove the kick** for 1 bar (edit the audio, do not automate the plugin).
- **Duplicate the last bar** and reverse it.
- **Take the last 2 beats** and repeat them 4 times to build a fill.
- **Take one snare hit**, put it on a new track, and use it as a one-shot.
- **Time-stretch the print** to 90% for the breakdown and back to 100% at the drop.

Each of these is a decision you can hear. None of them requires a new sample.

## 5. Follow actions (session view)

If you arrange in session view:

- Scene A: clips A and D, follow action after 16 bars → next.
- Scene B: clip B, follow action after 32 bars → Scene D.
- Scene C: clip C, follow action after 4 bars → Scene B.
- Set follow action time to **bars**, not beats, or the phrases will not line up.

Legato mode off for drums; you want the retrigger, not the continuation.

## 6. The 32-bar rule

At least once every 32 bars, remove something for 4 bars. Not add: remove.

```
kick only
hats only
snare + reverb only
silence (1 beat)
```

Jungle is a subtraction genre. The density is impressive only because it stops.

## 7. Print the plugins before mixing

- Freeze/flatten the drum bus texture chain once the arrangement is done.
- Keep one muted "raw" track of the unprocessed drum bus. If the mix goes wrong, you can A/B.
- Print the reverb returns as audio if they are automated. A return that changes level with the
  arrangement is an arrangement element, not a mix element.

## 8. Listen for

- Does bar 17 sound different from bar 1 without checking the timeline? If not, the variation is
  too subtle.
- Does the fill make the next downbeat feel inevitable? If it is just "more notes", it is not a fill.
- After resampling, is the loop still in phase with the bass? Printed audio can shift by a few
  samples; nudge, do not re-record.
