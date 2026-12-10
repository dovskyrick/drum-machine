# Jungle Machine — VST3

An instrument, not an effect. It runs the same pattern engine as the web app against the host
clock and synthesizes the four drums itself. No samples, no installer, no sample pack.

## What it does

- 32-step, two-bar sequencer, 16th grid, locked to the host tempo (174 default if the host does
  not report one).
- Five styles: two-step, amen, halftime, ragga, roller.
- Temperature, swing, drive, gain, seed. Changing style, seed, temperature or swing regenerates
  the pattern; the anchors never move.
- A 4×32 grid in the editor. Click or drag to edit. Edits survive until you change the generator
  controls.
- MIDI input: notes 36 / 38 / 42 / 39 play kick / snare / hat / perc through the same voices, so it
  doubles as a drum synth for an external sequencer.
- State saves the parameters *and* the edited grid, so reopening a project restores the exact
  pattern.

The parity digest in the editor footer is the same hash the web app shows. If the two match, the
pattern is identical.

## Build

Requirements: CMake 3.22+, a C++17 compiler, and the usual JUCE Linux dependencies (X11, freetype,
fontconfig). JUCE is fetched by CMake at configure time.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target JungleMachine_VST3 -j
```

The plugin lands in:

```
build/JungleMachine_artefacts/Release/VST3/Jungle Machine.vst3
```

Copy it into the system VST3 folder, or point Ableton's plug-in folder at the build directory:

| OS | folder |
| --- | --- |
| macOS | `~/Library/Audio/Plug-Ins/VST3/` |
| Windows | `C:\Program Files\Common Files\VST3\` |
| Linux | `~/.vst3/` (Ableton Live does not run natively on Linux) |

Ableton Live 10.1+ loads VST3. On macOS the bundle must be code-signed for Live to load it on
Apple Silicon; for local use, ad-hoc signing is enough:

```sh
codesign --force --deep -s - "Jungle Machine.vst3"
```

## Tests

```sh
ctest --test-dir build --output-on-failure
```

- `parity` — generates two-step seed 7 at temperature 0.35 and asserts the digest `c3379bce`,
  which is the same value the TypeScript tests assert. This is the cross-language guard.
- `anchors` — a maximum-temperature ragga pattern still produces a valid digest.
- `render` — renders 8 seconds through the real synth to a WAV and fails on silence.

`RenderTest` can be used by hand:

```sh
./build/RenderTest --digest amen 42 0.6
./build/RenderTest --render /tmp/amen.wav amen 42 0.6
```

## Structure

```
Source/Pattern.*        the engine port, no JUCE
Source/Synth.*          voices + host-synced sequencer, no JUCE
Source/PluginProcessor  parameters, state, audio thread glue
Source/PluginEditor     grid, knobs, look and feel
Tools/render.cpp        headless digest/render tool
```

The porting rules are in `AGENTS.md` at the repo root: fixed PRNG draw order, identical arithmetic,
digest equality. If the parity test passes, the web app and the plugin are the same instrument.
