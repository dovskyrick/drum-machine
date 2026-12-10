# 03 — space and texture

Goal: the drums are correct and heavy. Now they need to sound like a place and a medium — a room, a
tape, a sampler, a dub. This is the file that turns a MIDI loop into jungle.

Order matters: room → medium → movement → accidents. Do not start with the accidents.

## 1. Room (one short, one long)

Every drum bus needs two reverbs, not one:

```
SHORT ROOM   Convolution Reverb, 0.5-0.9 s, predelay 10-20 ms,
             high-pass 250 Hz, low-pass 7 kHz, return -20 dB
LONG SPACE   Convolution or Hybrid Reverb, 1.8-3.5 s, predelay 30-60 ms,
             high-pass 400 Hz, low-pass 5 kHz, return -28 dB
```

Send snare and perc to both; send hats only to the short room; send the kick to neither (or to the
short room at -30 dB, for glue). If you can hear the reverb as a separate event, it is too loud.
If you cannot hear it when you mute the whole return, it is pointless.

## 2. Medium (the sampler/tape layer)

Jungle sounds like records, not like a DAW. Add one medium layer, not three:

- **Vinyl Distortion**: crackle on, pinch 20-40%, on the drum bus at 10-20% wet. Low crackle, not
  horror-movie crackle.
- **Erosion**: noise mode, frequency 6-9 kHz, amount 10-18%, width 0. This adds the "air" that a
  12-bit sampler had. Put it on hats or the whole bus, never on the kick.
- **Tape / Tape Simulator**: wow 0.1-0.3, flutter 0.1, drive 1-2 dB. Keep wow low or the kick will
  sound drunk.

Choose one per tune. Two mediums sound like a plugin chain, not like a record.

## 3. Movement (the part people forget)

A static loop is a loop. Add motion, but only to the things that can move:

- **Hat pan**: Auto Pan, rate synced 1/8, amount 20-35%, phase 0. Hats can move; kick cannot.
- **Perc delay throws**: Delay on the perc channel, 3/16 dotted, feedback 25%, filter 4 kHz,
  wet 15%. Automate the send up for one hit every 4 or 8 bars.
- **Snare room swell**: automate the short-room return down 3 dB during the verse and up 2 dB in the
  drop. Do it with a clip envelope, not by hand.
- **Filter breathing**: Auto Filter on the perc bus, low-pass 8 kHz, LFO 1/2 bar, amount 20%.
  Barely audible, and it stops the lane from being wallpaper.

## 4. Accidents (the jungle layer)

These are deliberate mistakes. Use one or two per track.

- **Grain Delay** on a snare or perc send: pitch +7 or +12, spray 20-60 ms, frequency 20-60 Hz,
  wet 10-25%. Automate the wet up for a bar, then back down.
- **Beat Repeat** on the drum bus: 1/16, gate 1/8, chance 20%, insert mode. Put it on a return,
  not in line, and automate it for a single bar.
- **Erosion + reverb on a printed snare**, then reverse it and place it before the drop.
- **Spectral blur**: Hybrid Reverb with a long decay, then a 100% wet return gated by a clip
  envelope. This is the "wash" you hear behind a jungle breakdown.

Rule: an accident that happens every bar is not an accident, it is an arrangement. Commit to it or
remove it.

## 5. The wash (a specific recipe)

For the moment before a drop:

1. Resample 2 bars of the drum bus with the long reverb 100% wet.
2. Reverse the audio.
3. High-pass at 500 Hz, low-pass at 6 kHz.
4. Place it so the reversed transient ends exactly on the drop.
5. Automate the level from -inf to -12 dB over the 2 bars, then cut at the drop.

This is 20 seconds of work and it is worth more than another compressor.

## 6. Width and mono

- Kick, snare body, sub: mono.
- Hats, perc, reverb returns: wide.
- Check the whole drum bus in mono at least once per session. Jungle is played on systems that sum
  to mono more often than you think.

## 7. Listen for

- Can you hear the room on the snare tail without soloing the return?
- Does the loop still feel like one performance, or like four channels of samples?
- Does the texture survive at low volume? If the grit only exists at loud levels, it is distortion,
  not texture.
- When you mute the texture chain, does the groove still work? It must. Texture is not structure.
