# 00 — session setup

Fifteen minutes at the start saves the mix.

## 1. Tempo and grid

- Set the Live tempo to the tempo the pattern was generated at (the web app shows it; the MIDI
  file carries it). Do not "fix" a 174 pattern at 172 by warping the clip: regenerate.
- Grid: 1/16, triplet grid off. Jungle ghost notes live on 16ths, not triplets, unless you are
  deliberately doing a shuffle.
- Turn **Snap to Grid off** while placing audio breaks. Snap is for MIDI, not for feel.

## 2. Gain staging before anything else

```
clip gain: peaks around -12 dBFS
drum bus:  peaks around -6 dBFS
master:    peaks around -3 dBFS, no limiter yet
```

A drum bus that peaks at 0 dB before the texture chain has nowhere to go. If the pattern is
already hot, pull the Drum Rack fader, not the master.

## 3. Reference track

Load one jungle tune you trust on a separate track, warped to the session tempo, gain-matched to
your drums (not to the master). A/B it every twenty minutes. The reference is not for copying; it
is for calibration. If your hats are 6 dB louder than the reference's, they are wrong.

Suggested calibration set (pick one per session, not all):

- a 1994-96 amen-driven tune for density and room;
- a 2000s liquid tune for low-end control;
- a modern neuro tune for transient clarity — use it for the kick/snare only.

## 4. Track layout

```
1  DRUMS      Drum Rack, no processing yet
2  DRUM BUS   the texture chain (see 03)
3  BASS       sidechained from the kick
4  MUSIC      pads / samples / chops
5  FX         risers, delays, reverbs printed
6  REFERENCE  muted by default
```

Keep the drum bus as its own audio track so you can resample it later without rerouting.

## 5. Monitoring

- Mix at conversation level (~65-70 dB SPL). Jungle is transient-heavy; loud monitoring lies about
  the low end and flatters the hats.
- Check the kick and snare in mono before you check the width. If the backbeat disappears in mono,
  something is out of phase.
- One listen on a single small speaker (or a phone) per session. The hats and the ghost snares
  must survive it.

## 6. The one decision to make now

Write down the temperature and seed you used, and the style. Put it in the track name or a
comment. When you come back in a week you will want the same groove at a different temperature,
and "amen, seed 42, t 0.35" is the only way to get it.
