# 06 — before you bounce

One page. Do not skip the first three.

## Correctness

- [ ] Tempo matches the generated pattern. No warping to fix a wrong tempo.
- [ ] Swing in Ableton is **off** (the groove is already in the MIDI ticks). A second swing is a
      different feel, not a correction.
- [ ] Kick on 36, snare on 38, hat on 42, perc on 39. No stray notes below C1.
- [ ] The 3& kick (two-step) or 2& kick (amen) is where you intended it to be.
- [ ] Ghost snares are velocity 30-55, not 90.
- [ ] Ratchets/rolls land on the grid subdivision, not smeared across it.

## Level

- [ ] Drum bus peaks -6 dBFS, master -3 dBFS, no limiter on the master yet.
- [ ] Kick and snare checked in mono.
- [ ] Hats audible at conversation level but not dominant.
- [ ] Kick and bass do not fight: one of them owns 40-70 Hz at any moment.
- [ ] A/B against the reference at matched loudness, not matched fader.

## Space

- [ ] Short room is audible on the snare tail when soloed, invisible when not.
- [ ] Long reverb is mono-compatible (check with a utility mono below 300 Hz).
- [ ] Delay throws are on a return, filtered, and automated, not printed on every hit.
- [ ] The texture chain bypassed still leaves a working groove.

## Arrangement

- [ ] Every 32 bars something is removed for at least 4 bars.
- [ ] One fill per 8 bars maximum; the last fill of a section is the biggest.
- [ ] The drop is an edit (silence, reverse, filter) not just "everything enters".
- [ ] The second drop is different from the first. If it is identical, cut 8 bars.

## Print

- [ ] Drums printed through the texture chain, raw version kept muted.
- [ ] Reverb/delay returns printed if automated.
- [ ] Stems named `kick`, `snare`, `hats`, `perc`, `drums-full`, `bass`, `music`, `fx`.
- [ ] 24-bit WAV, session sample rate, no dither on stems (dither once at mastering).
- [ ] One final listen on a single small speaker. If the ghost notes and hats survive, it is done.

## Metadata

- [ ] The seed / temperature / style of every pattern used is written down in the project notes.
- [ ] The plugin version (or the web app commit) is written down.
- [ ] The pattern digest (shown in the web app and the plugin footer) is recorded for the main
      groove. It is the only way to prove two versions are the same pattern.
