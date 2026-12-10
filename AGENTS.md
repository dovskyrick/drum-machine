# Repo rules

## Map

- `core/` is the only place rhythm logic lives. `web/` and `plugin/` must not reimplement it.
- `docs/scaffolding/` is the specification. Changing generation or timing means changing the
  spec, the shared test vector, and both implementations in the same commit.
- `plugin/Source/Pattern.*` is a line-for-line port of `core/src/generate.ts`. Keep the RNG
  draw order identical — the parity digest test will fail otherwise.

## Commands

```sh
npm test -w core                     # core unit tests + parity digest
npm run build -w web                 # production web build
cmake --build plugin/build -j        # plugin + render test
ctest --test-dir plugin/build        # parity + render tests
```

## Conventions

- Zero runtime dependencies in `core/` and in the web audio engine. No Tone.js, no lodash.
- All randomness goes through `mulberry32` seeded by `fnv1a`. Never use `Math.random()` in
  generation code.
- 32 steps of 16th notes = 2 bars of 4/4. PPQ is 960, so a 16th is 240 ticks.
- Temperature is quantized to 1/100 before hashing so TS and C++ agree.
- UI copy is plain, lowercase, no exclamation marks.
- Do not commit build output, `node_modules`, or `dist`.
