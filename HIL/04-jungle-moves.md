# 04 — jungle moves

The generator makes a two-bar sentence in a genre. This file makes it a jungle record.

Each move is a decision, not a preset. Pick two or three per tune. All of them assume the exported
MIDI or the plugin is the source of the rhythm, not a sample pack.

## 1. Chop the break, keep the grid

1. Bounce 2 bars of the drum bus to audio.
2. Drop the audio into an audio track, warp mode **Beats** (or Complex Pro for pitched material).
3. Turn **Snap off**. Slice at the transients, not at the grid.
4. Delete the last slice of bar 2 and repeat the first slice of bar 1 earlier.
5. Consolidate and compare with the MIDI version. If the chopped version is not more interesting,
   delete it.

The mistake is chopping on the grid. Jungle chops are late, early, and sometimes the wrong hit.
That is the point.

## 2. Time-stretch as an instrument

- Warp a break to 40-60% of its length with **Complex Pro**, formants up 2-4 semitones. The
  artifact *is* the sound.
- Alternatively stretch to 150-200% and pitch down 3-5 semitones for the "half-speed" section.
- Print it. A live time-stretch changes every time the tempo moves, and you cannot mix what you
  cannot hear twice.

## 3. The halftime flip

Keep the same pattern, change the perception:

- Copy the 2-bar drum clip to a new scene.
- Mute the hats for the first bar.
- Put a long reverb on the snare and automate the return up 4 dB.
- Add a kick on beat 1 only (you can do this in the web app by choosing **halftime** at the same
  seed and temperature, then importing the second clip).

The listener hears half tempo without the tempo changing. This is the cheapest drop in the genre.

## 4. Ghost snares and the "third bar"

- Add one ghost snare on the "a" of beat 3 in bar 2, at velocity 30-45, only every fourth loop.
- Better: generate a second pattern at a higher temperature, export it, and use only its ghost
  notes as a layer at -12 dB.
- The "third bar" trick: let bar 3 of a 4-bar phrase be almost empty (kick and hat only), then
  return with the full pattern. Jungle needs air more than it needs density.

## 5. Pitch and formant as arrangement

- Pitch the whole drum bus down 1-2 semitones for the intro, automate back to 0 at the drop. Use
  an Utility + pitch shifter, not a warp marker, so the timing does not move.
- Pitch the snare up 3-5 semitones for a fill bar. It reads as a different drummer, not a different
  sample.
- Automate formant on a vocal chop, not on the drums. Drums + formant = phase mud.

## 6. Ragga / dub moves

- Delay throws on the last snare of every 8 bars, 3/16, feedback 35%, high-pass 600 Hz.
- A single vinyl noise loop under the whole track, low-passed at 4 kHz, -30 dB. It glues the
  sections.
- Sample a single word, reverse it, place it before the drop. One word, not a phrase.
- Rewind: print the last bar, reverse it, and put a 1-beat silence before the drop. The silence
  does more than the rewind.

## 7. Double-time and roll

- At the end of an 8-bar phrase, duplicate the last bar and set the clip's tempo to double (or
  halve the note values in the piano roll). One bar only.
- Add a snare roll with the plugin: raise temperature above 0.9 for one bar, or edit the pattern
  to ratchet 2/3 on the last four 16ths. Print it.
- Do not roll the kick. Jungle rolls snares and hats.

## 8. The drop is an edit, not a build

- Cut everything for 1 beat (not 1 bar) before the drop. One beat of silence is disorienting; one
  bar is a breakdown.
- Put the loudest snare of the track on the first beat after the silence, with the long reverb
  return already open.
- Remove one element from the first bar of the drop (usually the perc lane). Add it back in bar 3.

## 9. Check

- Does the chopped/stretched version still swing? Play it next to the MIDI version at the same
  level. If the audio version is straighter, you quantised the slices.
- Does the halftime flip still have the same low end? If not, the kick moved relative to the bass.
- Is the "third bar" actually empty enough? Most people leave too much in it.
