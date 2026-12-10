import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import {
  STYLES,
  clamp,
  digest,
  generate,
  isValidStyle,
  midiFilename,
  patternToMidi,
  styleList,
  summarize,
  type Pattern,
  type StyleId,
} from "../../core/src/index.ts";
import { DrumEngine } from "./audio/engine.ts";
import { StepGrid } from "./components/StepGrid.tsx";

const DEFAULT = { style: "two-step" as StyleId, seed: 7, temperature: 0.35 };

function initialSettings() {
  const query = new URLSearchParams(window.location.search);
  const requestedStyle = query.get("style") ?? "";
  const style = isValidStyle(requestedStyle) ? requestedStyle : DEFAULT.style;
  const def = STYLES[style];

  const seedRaw = Number(query.get("seed"));
  const tempRaw = Number(query.get("t"));
  const swingRaw = Number(query.get("swing"));
  const bpmRaw = Number(query.get("bpm"));

  return {
    style,
    seed: Number.isFinite(seedRaw) ? clamp(Math.trunc(seedRaw), 0, 999999) : DEFAULT.seed,
    temperature: Number.isFinite(tempRaw) ? clamp(tempRaw, 0, 1) : DEFAULT.temperature,
    swing: Number.isFinite(swingRaw) ? clamp(swingRaw, 0, 1) : def.swing,
    bpm: Number.isFinite(bpmRaw) ? clamp(Math.round(bpmRaw), 120, 200) : def.bpm,
  };
}

function temperatureWord(value: number): string {
  if (value === 0) return "grid — exactly the grammar";
  if (value < 0.25) return "tight — a few ghosts, barely late";
  if (value < 0.5) return "loose — the drummer is breathing";
  if (value < 0.75) return "drunk — syncopation takes over";
  return "fractured — still anchored, barely";
}

export function App() {
  const [settings] = useState(initialSettings);
  const [style, setStyle] = useState<StyleId>(settings.style);
  const [seed, setSeed] = useState(settings.seed);
  const [temperature, setTemperature] = useState(settings.temperature);
  const [swing, setSwing] = useState(settings.swing);
  const [bpm, setBpm] = useState(settings.bpm);
  const [drive, setDrive] = useState(0.35);

  const [pattern, setPattern] = useState<Pattern>(() =>
    generate({
      style: settings.style,
      seed: settings.seed,
      temperature: settings.temperature,
      swing: settings.swing,
      bpm: settings.bpm,
    }),
  );
  const [manual, setManual] = useState(false);
  const [playing, setPlaying] = useState(false);
  const [currentStep, setCurrentStep] = useState(-1);

  const engineRef = useRef<DrumEngine | null>(null);
  const patternRef = useRef(pattern);
  patternRef.current = pattern;

  const styles = useMemo(() => styleList(), []);
  const def = STYLES[style];

  // Regenerate on the controls that define the groove. Swing and tempo are
  // playback parameters and are applied without touching the pattern.
  useEffect(() => {
    setPattern(
      generate({
        style,
        seed,
        temperature,
        swing: patternRef.current.swing,
        bpm: patternRef.current.bpm,
      }),
    );
    setManual(false);
  }, [style, seed, temperature]);

  useEffect(() => {
    setPattern((prev) => (prev.swing === swing && prev.bpm === bpm ? prev : { ...prev, swing, bpm }));
  }, [swing, bpm]);

  useEffect(() => {
    engineRef.current?.update(pattern);
    engineRef.current?.setDrive(drive);
  }, [pattern, drive]);

  useEffect(() => {
    const query = new URLSearchParams({
      style,
      seed: String(seed),
      t: temperature.toFixed(2),
      swing: swing.toFixed(2),
      bpm: String(bpm),
    });
    window.history.replaceState(null, "", `?${query.toString()}`);
  }, [style, seed, temperature, swing, bpm]);

  useEffect(() => {
    if (!playing) return;
    let frame = 0;
    const loop = () => {
      const step = engineRef.current?.currentStep() ?? -1;
      setCurrentStep((previous) => (previous === step ? previous : step));
      frame = requestAnimationFrame(loop);
    };
    frame = requestAnimationFrame(loop);
    return () => cancelAnimationFrame(frame);
  }, [playing]);

  useEffect(() => {
    return () => {
      engineRef.current?.stop();
    };
  }, []);

  const engine = () => {
    if (!engineRef.current) engineRef.current = new DrumEngine();
    return engineRef.current;
  };

  const togglePlay = useCallback(async () => {
    const audio = engine();
    if (audio.playing) {
      audio.stop();
      setPlaying(false);
      setCurrentStep(-1);
      return;
    }
    audio.setDrive(drive);
    await audio.play(patternRef.current);
    setPlaying(true);
  }, [drive]);

  useEffect(() => {
    const onKey = (event: KeyboardEvent) => {
      if (event.code !== "Space") return;
      const target = event.target as HTMLElement | null;
      if (target?.closest("input, button, select, textarea, a")) return;
      event.preventDefault();
      void togglePlay();
    };
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, [togglePlay]);

  const chooseStyle = (id: StyleId) => {
    const next = STYLES[id];
    setStyle(id);
    setSwing(next.swing);
    setBpm(next.bpm);
  };

  const setStep = (voice: number, step: number, on: boolean) => {
    setPattern((prev) => ({
      ...prev,
      steps: prev.steps.map((row, v) =>
        v !== voice
          ? row
          : row.map((cell, s) =>
              s !== step
                ? cell
                : {
                    on,
                    velocity: on ? cell.velocity || 100 : 0,
                    micro: on ? cell.micro : 0,
                    ratchet: on ? cell.ratchet : 1,
                  },
            ),
      ),
    }));
    setManual(true);
  };

  const revert = () => {
    setPattern(
      generate({
        style,
        seed,
        temperature,
        swing,
        bpm,
      }),
    );
    setManual(false);
  };

  const shuffleSeed = () => {
    setSeed(Math.floor(Math.random() * 9999));
  };

  const download = () => {
    const data = patternToMidi(pattern);
    const blob = new Blob([data.buffer as ArrayBuffer], { type: "audio/midi" });
    const url = URL.createObjectURL(blob);
    const anchor = document.createElement("a");
    anchor.href = url;
    anchor.download = midiFilename(pattern);
    document.body.appendChild(anchor);
    anchor.click();
    anchor.remove();
    URL.revokeObjectURL(url);
  };

  return (
    <div className="app">
      <header className="masthead">
        <div className="brand">
          <span className="glyph" aria-hidden="true">
            ▚
          </span>
          <div>
            <h1>jungle machine</h1>
            <p>drum-machine — one engine, two products</p>
          </div>
        </div>
        <nav>
          <a href="https://github.com/dovskyrick/drum-machine" target="_blank" rel="noreferrer">
            source
          </a>
          <a
            href="https://github.com/dovskyrick/drum-machine/blob/main/docs/scaffolding/README.md"
            target="_blank"
            rel="noreferrer"
          >
            scaffolding
          </a>
          <span className="soon">vst3 · in repo</span>
        </nav>
      </header>

      <main>
        <section className="transport" aria-label="transport">
          <button
            type="button"
            className={`play ${playing ? "is-playing" : ""}`}
            onClick={() => void togglePlay()}
            aria-label={playing ? "stop" : "play"}
          >
            <span aria-hidden="true">{playing ? "■" : "▶"}</span>
            {playing ? "stop" : "play"}
          </button>

          <label className="field tempo">
            <span>tempo</span>
            <input
              type="number"
              min={120}
              max={200}
              step={1}
              value={bpm}
              onChange={(event) => setBpm(clamp(Number(event.target.value) || 174, 120, 200))}
            />
            <b>bpm</b>
          </label>

          <label className="field">
            <span>seed</span>
            <input
              type="number"
              min={0}
              max={999999}
              step={1}
              value={seed}
              onChange={(event) => setSeed(clamp(Math.trunc(Number(event.target.value) || 0), 0, 999999))}
            />
            <button type="button" className="shuffle" onClick={shuffleSeed} aria-label="new seed">
              ⟲
            </button>
          </label>

          <div className="spacer" />

          <button type="button" className="ghost" onClick={download}>
            ↓ midi
          </button>
        </section>

        <section className="stylebar" aria-label="style">
          {styles.map((item) => (
            <button
              key={item.id}
              type="button"
              className={item.id === style ? "active" : ""}
              onClick={() => chooseStyle(item.id)}
              title={item.blurb}
            >
              {item.name}
            </button>
          ))}
        </section>
        <p className="blurb">{def.blurb}</p>

        <section className="panel" aria-label="pattern">
          <div className="panel-head">
            <span>
              pattern <em>{manual ? "edited" : "generated"}</em>
            </span>
            {manual ? (
              <button type="button" className="link" onClick={revert}>
                revert to generated
              </button>
            ) : (
              <span className="digest" title="hash of the step data; identical in the VST3">
                {digest(pattern)}
              </span>
            )}
          </div>

          <div className="grid-scroll">
            <StepGrid pattern={pattern} currentStep={currentStep} editing={manual} onSet={setStep} />
          </div>

          <p className="hint">
            click or drag a step to edit · space to play · pattern and edits are lost when the seed,
            style or temperature changes
          </p>
        </section>

        <section className="controls" aria-label="controls">
          <div className="control wide">
            <div className="control-head">
              <label htmlFor="temperature">temperature</label>
              <output>{temperature.toFixed(2)}</output>
            </div>
            <input
              id="temperature"
              type="range"
              min={0}
              max={1}
              step={0.01}
              value={temperature}
              onChange={(event) => setTemperature(Number(event.target.value))}
            />
            <p className="note">{temperatureWord(temperature)}</p>
          </div>

          <div className="control">
            <div className="control-head">
              <label htmlFor="swing">swing</label>
              <output>{Math.round(swing * 100)}%</output>
            </div>
            <input
              id="swing"
              type="range"
              min={0}
              max={1}
              step={0.01}
              value={swing}
              onChange={(event) => setSwing(Number(event.target.value))}
            />
            <p className="note">push on the odd 16ths, up to a third</p>
          </div>

          <div className="control">
            <div className="control-head">
              <label htmlFor="drive">drive</label>
              <output>{Math.round(drive * 100)}%</output>
            </div>
            <input
              id="drive"
              type="range"
              min={0}
              max={1}
              step={0.01}
              value={drive}
              onChange={(event) => setDrive(Number(event.target.value))}
            />
            <p className="note">tanh saturation on the bus</p>
          </div>
        </section>

        <section className="readout" aria-label="pattern readout">
          <pre>{summarize(pattern)}</pre>
          <div className="readout-side">
            <p>
              <b>{pattern.steps.flat().filter((s) => s.on).length}</b> hits
            </p>
            <p>
              <b>{pattern.steps.flat().filter((s) => s.ratchet > 1).length}</b> ratchets
            </p>
            <p>
              <b>{pattern.steps.flat().filter((s) => s.micro > 0).length}</b> late
            </p>
            <p className="readout-note">
              x plain · * 2× · # 3× · spaces are beats
            </p>
          </div>
        </section>
      </main>

      <footer>
        <p>
          same style + seed + temperature = same pattern here and in the VST3. export the midi and
          take it into ableton; the HIL folder is the rest of the recipe.
        </p>
        <p className="fine">
          no samples · no analytics · no accounts · <a href="https://github.com/dovskyrick/drum-machine">github</a>
        </p>
      </footer>
    </div>
  );
}
