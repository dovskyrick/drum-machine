import { useEffect, useRef, type CSSProperties, type PointerEvent } from "react";
import type { Pattern } from "../../../core/src/types.ts";
import { VOICE_ORDER } from "../../../core/src/types.ts";

interface Props {
  pattern: Pattern;
  currentStep: number;
  editing: boolean;
  onSet: (voice: number, step: number, on: boolean) => void;
}

export function StepGrid({ pattern, currentStep, editing, onSet }: Props) {
  const paint = useRef<boolean | null>(null);

  useEffect(() => {
    const release = () => {
      paint.current = null;
    };
    window.addEventListener("pointerup", release);
    window.addEventListener("pointercancel", release);
    return () => {
      window.removeEventListener("pointerup", release);
      window.removeEventListener("pointercancel", release);
    };
  }, []);

  const down = (event: PointerEvent<HTMLButtonElement>, voice: number, step: number) => {
    event.preventDefault();
    const next = !pattern.steps[voice][step].on;
    paint.current = next;
    onSet(voice, step, next);
  };

  const enter = (event: PointerEvent<HTMLButtonElement>, voice: number, step: number) => {
    if (paint.current === null || event.buttons === 0) return;
    onSet(voice, step, paint.current);
  };

  return (
    <div className={`grid ${editing ? "is-editing" : ""}`} role="group" aria-label="pattern grid">
      {VOICE_ORDER.map((voice, v) => (
        <div className="grid-row" key={voice}>
          <div className={`voice voice-${voice}`}>
            <span className="voice-name">{voice}</span>
            <span className="voice-note">{pattern.steps[v].filter((s) => s.on).length}</span>
          </div>
          <div className="steps">
            {pattern.steps[v].map((cell, s) => (
              <button
                key={s}
                type="button"
                aria-label={`${voice} step ${s + 1}`}
                aria-pressed={cell.on}
                className={[
                  "cell",
                  cell.on ? "on" : "",
                  s % 4 === 0 ? "beat" : "",
                  s === 16 ? "bar" : "",
                  s === currentStep ? "playing" : "",
                ]
                  .filter(Boolean)
                  .join(" ")}
                style={{ "--v": cell.velocity / 127 } as CSSProperties}
                onPointerDown={(event) => down(event, v, s)}
                onPointerEnter={(event) => enter(event, v, s)}
                onClick={(event) => {
                  if (event.detail === 0) onSet(v, s, !cell.on);
                }}
              >
                <span className="fill" />
                {cell.ratchet > 1 && <span className="ratchet">{cell.ratchet}</span>}
                {cell.on && cell.micro > 0 && <span className="micro" title={`${cell.micro} ticks late`} />}
              </button>
            ))}
          </div>
        </div>
      ))}
      <div className="grid-row ruler" aria-hidden="true">
        <div className="voice" />
        <div className="steps">
          {Array.from({ length: 32 }, (_, s) => (
            <span key={s} className={`tick ${s % 4 === 0 ? "beat" : ""} ${s === 16 ? "bar" : ""}`}>
              {s % 4 === 0 ? String((s % 16) / 4 + 1) : "·"}
            </span>
          ))}
        </div>
      </div>
    </div>
  );
}
