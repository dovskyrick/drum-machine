# 02 — transient and weight

Goal: the pattern is right, but it does not hit. This is almost never a compression problem first.
It is a transient and phase problem, then a saturation problem, then a compression problem.

Work in this order. Stop when it hits.

## 1. Transient Shaper (per voice, before the bus)

Put a **Transient Shaper** on the kick, snare and hat channels, not on the bus.

```
kick:   Attack +3..+5, Release -2
snare:  Attack +2,    Release 0
hat:    Attack +1,    Release -1  (or skip it)
```

Attack adds the click that makes the hit readable on small speakers. Release shortens the tail so
the next hit has room. If you add attack to everything, nothing is transient any more.

## 2. EQ before saturation

- **Kick**: high-pass at 25-30 Hz, small cut at 250-400 Hz if it is boxy, small boost at 60-80 Hz
  only if the reference has more sub.
- **Snare**: high-pass at 120-150 Hz when layered over a break; cut 400-600 Hz to remove "cardboard";
  shelf +1..2 dB above 6 kHz for air.
- **Hat**: high-pass at 400-600 Hz, then again at 6-8 kHz if it is muddy. Hats are mostly 8-12 kHz.
- **Perc**: high-pass at 300 Hz, low-pass at 12 kHz. It should sit in a narrow window.

Use **EQ Eight** with a steep high-pass (24 dB/oct) so the low end is actually gone, not just
leaning.

## 3. Drum Buss (on the drum bus)

Start neutral, then move one control at a time.

```
Drive:       3-6 dB, Crunch 20-40%
Boom:        +2..+4 (kick only; if the kick already has sub, 0)
Damp:        0 to -2 (removes harsh 2-4 kHz)
Transients:  +2..+4
Comp:        2-4 dB gain reduction, slow attack
```

Drum Buss is a colour box, not a mastering chain. If the loop gets smaller when you bypass it, it is
doing too much.

## 4. Saturation, two stages

**Stage A — per voice (subtle).** Saturator on snare and kick, Soft Sine, Drive 2-4 dB, output
trimmed so bypass is level-matched. This is glue, not distortion.

**Stage B — bus (character).** Saturator or Drum Buss on the drum bus, Drive 4-8 dB, with the
**DC filter on**. Jungle lives on the edge of distortion; the edge is found by A/B-ing at matched
loudness, not by adding more.

## 5. Parallel room / parallel compression

Two different things. Do not confuse them.

**Parallel room** (space):

```
send -> Convolution Reverb (short room, 0.6-1.0 s, predelay 15-25 ms,
        high-pass 300 Hz, low-pass 8 kHz) -> return at -18..-24 dB
```

**Parallel compression** (weight):

```
send -> Compressor (ratio 4:1, attack 10 ms, release 80 ms, 8-12 dB GR)
     -> EQ high-pass 200 Hz
     -> return at -12..-18 dB
```

The compressed return should be felt, not heard. Solo it once to confirm it is not phasey, then
bury it.

## 6. Mono the low end

On the drum bus:

```
Utility: Mono below 120 Hz
```

Kick and sub need to be centred. If the kick disappears when you mono, the layer is out of phase.
Fix the layer; do not widen the master.

## 7. Clipping, not limiting

Put a **Clipper** or a hard-clip stage (GClip, Saturator with soft clip, or the clipper in Drum Buss)
on the drum bus, shaving 1-3 dB off the peaks. This buys loudness without pumping. A limiter on the
drum bus will flatten the transients you just added.

## 8. Check

- Bypass the whole chain. Is the raw pattern still recognisable and in time? If not, the chain is
  compensating for a rhythm problem.
- Check the snare ghost at velocity 40: it should still be audible after saturation. If saturation
  erased it, you are clipping too early.
- Check in mono.
- Level-match before/after and pick the one that makes you move.
