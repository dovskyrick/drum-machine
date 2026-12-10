# drum-machine

One rhythm engine, two products, one repo.

```
drum-machine/
├── docs/scaffolding/   the logic: grid, temperature, timing, voice synthesis
├── core/               the engine (TypeScript, zero deps) — single source of truth
├── web/                product 1: React step sequencer, runs in the browser
├── plugin/             product 2: VST3 instrument for Ableton (JUCE / C++)
└── HIL/                Ableton recipes that turn a generated pattern into a record
```

The scaffolding is not documentation of the code; the code is an implementation of the
scaffolding. If the two disagree, the scaffolding wins and the code is wrong.

## The idea

Jungle and drum & bass are not random breakbeats. They are a small grammar — two-step kick,
snare on 2 and 4, ghosts on the "a" of the beat, hats carrying the shuffle — plus a controlled
amount of deviation from that grammar. That deviation is what we call **temperature**.

Every product exposes the same four controls:

| Control | Range | What it does |
| --- | --- | --- |
| style | 5 presets | picks the grammar (two-step, amen, halftime, ragga, roller) |
| temperature | 0 – 1 | how far the pattern drifts from the grammar |
| swing | 0 – 1 | MPC-style push on the off-16ths |
| seed | integer | makes the drift reproducible and recallable |

Same style + seed + temperature = same pattern, in the browser and in the plugin. That is a
hard requirement, checked by a shared test vector (`docs/scaffolding/SPEC.md`).

## Products

**web/** — 32-step, 4-voice sequencer with a hand-written Web Audio engine, pattern generation,
variation, and Standard MIDI File export. Deployed to
`https://dovskyrick.github.io/drum-machine/`.

**plugin/** — a VST3 instrument that runs the same engine against the host clock and synthesizes
the four voices itself. Drop it on a track and it plays; no samples, no sample pack, no installer.

**HIL/** — human-in-the-loop: what to do in Ableton *after* the pattern exists. Drum Rack layout,
transient shaping, saturation, space, resampling, and the jungle-specific moves that make the
difference between a MIDI loop and a tune.

## Build

```sh
# web
npm install
npm run dev -w web
npm run build -w web

# core tests (Node 22+, no dependencies)
npm test -w core

# plugin (Linux/macOS/Windows; needs CMake 3.22+)
cmake -S plugin -B plugin/build -DCMAKE_BUILD_TYPE=Release
cmake --build plugin/build --target JungleMachine_VST3 -j
ctest --test-dir plugin/build --output-on-failure
```

The plugin builds against JUCE fetched by CMake, so the first configure downloads JUCE.
