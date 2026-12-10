/**
 * Hand-written Web Audio engine. No Tone.js, no samples.
 *
 * The four voices follow docs/scaffolding/VOICES.md, which is also what the
 * VST3 implements, so the browser and the plugin sound like the same machine.
 */

import type { Pattern, VoiceId } from "../../../core/src/types.ts";
import { VOICE_ORDER } from "../../../core/src/types.ts";
import { stepSeconds, stepTicks } from "../../../core/src/timing.ts";

const LOOKAHEAD_MS = 25;
const SCHEDULE_AHEAD = 0.12;
const STEP_TICKS = 240;

const MIX: Record<VoiceId, number> = {
  kick: 1,
  snare: 0.85,
  hat: 0.5,
  perc: 0.6,
};

interface ScheduledStep {
  step: number;
  time: number;
}

function tanhCurve(drive: number): Float32Array<ArrayBuffer> {
  const k = 1 + drive * 3.5;
  const samples = 2048;
  const curve = new Float32Array(samples);
  const norm = Math.tanh(k);
  for (let i = 0; i < samples; i++) {
    const x = (i / (samples - 1)) * 2 - 1;
    curve[i] = Math.tanh(k * x) / norm;
  }
  return curve;
}

export class DrumEngine {
  private ctx: AudioContext | null = null;
  private bus: GainNode | null = null;
  private drive: WaveShaperNode | null = null;
  private compressor: DynamicsCompressorNode | null = null;
  private out: GainNode | null = null;
  private noise: AudioBuffer | null = null;
  private timer: number | null = null;
  private step = 0;
  private nextTime = 0;
  private scheduled: ScheduledStep[] = [];
  private pattern: Pattern | null = null;
  private driveAmount = 0.35;

  get playing(): boolean {
    return this.timer !== null;
  }

  /** Must be called from a user gesture the first time. */
  private ensure(): AudioContext {
    if (this.ctx) return this.ctx;

    const ctx = new AudioContext({ latencyHint: "interactive" });

    this.bus = ctx.createGain();
    this.bus.gain.value = 0.9;

    this.drive = ctx.createWaveShaper();
    this.drive.curve = tanhCurve(this.driveAmount);
    this.drive.oversample = "2x";

    this.compressor = ctx.createDynamicsCompressor();
    this.compressor.threshold.value = -12;
    this.compressor.knee.value = 8;
    this.compressor.ratio.value = 3;
    this.compressor.attack.value = 0.003;
    this.compressor.release.value = 0.12;

    this.out = ctx.createGain();
    this.out.gain.value = 0.85;

    this.bus.connect(this.drive);
    this.drive.connect(this.compressor);
    this.compressor.connect(this.out);
    this.out.connect(ctx.destination);

    const length = Math.floor(ctx.sampleRate);
    this.noise = ctx.createBuffer(1, length, ctx.sampleRate);
    const data = this.noise.getChannelData(0);
    for (let i = 0; i < length; i++) data[i] = Math.random() * 2 - 1;

    this.ctx = ctx;
    return ctx;
  }

  setDrive(amount: number): void {
    this.driveAmount = Math.min(1, Math.max(0, amount));
    if (this.drive) this.drive.curve = tanhCurve(this.driveAmount);
  }

  async play(pattern: Pattern): Promise<void> {
    const ctx = this.ensure();
    if (ctx.state === "suspended") await ctx.resume();
    this.stop();
    this.pattern = pattern;
    this.step = 0;
    this.nextTime = ctx.currentTime + 0.06;
    this.scheduled = [];
    this.timer = window.setInterval(() => this.tick(), LOOKAHEAD_MS);
    this.tick();
  }

  stop(): void {
    if (this.timer !== null) {
      window.clearInterval(this.timer);
      this.timer = null;
    }
    this.scheduled = [];
  }

  /** Swap the pattern while the transport keeps running. */
  update(pattern: Pattern): void {
    this.pattern = pattern;
  }

  /** The most recent step whose scheduled time has passed, or -1. */
  currentStep(): number {
    const ctx = this.ctx;
    if (!ctx) return -1;
    const now = ctx.currentTime;
    let current = -1;
    for (const item of this.scheduled) {
      if (item.time <= now) current = item.step;
    }
    if (this.scheduled.length > 16) {
      this.scheduled = this.scheduled.filter((item) => item.time > now - 0.5);
    }
    return current;
  }

  private tick(): void {
    const ctx = this.ctx;
    const pattern = this.pattern;
    if (!ctx || !pattern) return;

    const stepDuration = stepSeconds(pattern.bpm);
    while (this.nextTime < ctx.currentTime + SCHEDULE_AHEAD) {
      this.scheduleStep(pattern, this.step, this.nextTime);
      this.scheduled.push({ step: this.step, time: this.nextTime });
      this.nextTime += stepDuration;
      this.step = (this.step + 1) % 32;
    }
  }

  private scheduleStep(pattern: Pattern, step: number, time: number): void {
    const ctx = this.ctx;
    const bus = this.bus;
    if (!ctx || !bus) return;

    const stepDuration = stepSeconds(pattern.bpm);
    const secondsPerTick = 60 / Math.max(1, pattern.bpm) / 960;

    for (let v = 0; v < VOICE_ORDER.length; v++) {
      const cell = pattern.steps[v]?.[step];
      if (!cell?.on) continue;

      const voice = VOICE_ORDER[v];
      const swingAndMicro = stepTicks(pattern, v, step) - step * STEP_TICKS;
      const offset = swingAndMicro * secondsPerTick;
      const ratchet = Math.max(1, Math.min(3, cell.ratchet));
      const hitDuration = stepDuration / ratchet;

      for (let k = 0; k < ratchet; k++) {
        const when = Math.max(ctx.currentTime, time + offset + k * hitDuration);
        this.trigger(voice, when, cell.velocity, hitDuration);
      }
    }
  }

  private trigger(voice: VoiceId, when: number, velocity: number, hitDuration: number): void {
    const ctx = this.ctx;
    const bus = this.bus;
    if (!ctx || !bus) return;

    const level = Math.pow(velocity / 127, 1.4) * MIX[voice];
    switch (voice) {
      case "kick":
        this.kick(when, level);
        break;
      case "snare":
        this.snare(when, level, hitDuration);
        break;
      case "hat":
        this.hat(when, level, hitDuration);
        break;
      case "perc":
        this.perc(when, level, hitDuration);
        break;
    }
  }

  private kick(when: number, level: number): void {
    const ctx = this.ctx!;
    const bus = this.bus!;

    const osc = ctx.createOscillator();
    osc.type = "sine";
    const gain = ctx.createGain();
    osc.frequency.setValueAtTime(155, when);
    osc.frequency.exponentialRampToValueAtTime(47, when + 0.09);
    gain.gain.setValueAtTime(0.0001, when);
    gain.gain.exponentialRampToValueAtTime(Math.max(0.0001, level), when + 0.004);
    gain.gain.exponentialRampToValueAtTime(0.0001, when + 0.42);
    osc.connect(gain);
    gain.connect(bus);
    osc.start(when);
    osc.stop(when + 0.45);

    const click = ctx.createBufferSource();
    click.buffer = this.noise;
    const hp = ctx.createBiquadFilter();
    hp.type = "highpass";
    hp.frequency.value = 1800;
    const clickGain = ctx.createGain();
    clickGain.gain.setValueAtTime(Math.max(0.0001, level * 0.22), when);
    clickGain.gain.exponentialRampToValueAtTime(0.0001, when + 0.02);
    click.connect(hp);
    hp.connect(clickGain);
    clickGain.connect(bus);
    click.start(when, Math.random() * 0.8);
    click.stop(when + 0.03);
  }

  private snare(when: number, level: number, hitDuration: number): void {
    const ctx = this.ctx!;
    const bus = this.bus!;
    const decay = Math.min(0.2, Math.max(0.08, hitDuration * 0.9));

    const body = ctx.createOscillator();
    body.type = "triangle";
    body.frequency.setValueAtTime(190, when);
    body.frequency.exponentialRampToValueAtTime(165, when + 0.05);
    const bodyGain = ctx.createGain();
    bodyGain.gain.setValueAtTime(0.0001, when);
    bodyGain.gain.exponentialRampToValueAtTime(Math.max(0.0001, level * 0.42), when + 0.002);
    bodyGain.gain.exponentialRampToValueAtTime(0.0001, when + 0.07);
    body.connect(bodyGain);
    bodyGain.connect(bus);
    body.start(when);
    body.stop(when + 0.09);

    const noise = ctx.createBufferSource();
    noise.buffer = this.noise;
    const band = ctx.createBiquadFilter();
    band.type = "bandpass";
    band.frequency.value = 1900;
    band.Q.value = 0.9;
    const noiseGain = ctx.createGain();
    noiseGain.gain.setValueAtTime(Math.max(0.0001, level * 0.7), when);
    noiseGain.gain.exponentialRampToValueAtTime(0.0001, when + decay);
    noise.connect(band);
    band.connect(noiseGain);
    noiseGain.connect(bus);
    noise.start(when, Math.random() * 0.7);
    noise.stop(when + decay + 0.02);

    const rattle = ctx.createBufferSource();
    rattle.buffer = this.noise;
    const high = ctx.createBiquadFilter();
    high.type = "bandpass";
    high.frequency.value = 5200;
    high.Q.value = 1.2;
    const rattleGain = ctx.createGain();
    rattleGain.gain.setValueAtTime(Math.max(0.0001, level * 0.24), when);
    rattleGain.gain.exponentialRampToValueAtTime(0.0001, when + 0.07);
    rattle.connect(high);
    high.connect(rattleGain);
    rattleGain.connect(bus);
    rattle.start(when, Math.random() * 0.7);
    rattle.stop(when + 0.09);
  }

  private hat(when: number, level: number, hitDuration: number): void {
    const ctx = this.ctx!;
    const bus = this.bus!;
    const decay = Math.min(0.09, Math.max(0.02, hitDuration * 0.5));

    const noise = ctx.createBufferSource();
    noise.buffer = this.noise;
    const hp = ctx.createBiquadFilter();
    hp.type = "highpass";
    hp.frequency.value = 7500;
    hp.Q.value = 0.7;
    const gain = ctx.createGain();
    gain.gain.setValueAtTime(Math.max(0.0001, level * 0.45), when);
    gain.gain.exponentialRampToValueAtTime(0.0001, when + decay);
    noise.connect(hp);
    hp.connect(gain);
    gain.connect(bus);
    noise.start(when, Math.random() * 0.8);
    noise.stop(when + decay + 0.01);
  }

  private perc(when: number, level: number, hitDuration: number): void {
    const ctx = this.ctx!;
    const bus = this.bus!;
    const decay = Math.min(0.12, Math.max(0.05, hitDuration * 0.7));

    const body = ctx.createOscillator();
    body.type = "sine";
    body.frequency.setValueAtTime(430, when);
    body.frequency.exponentialRampToValueAtTime(300, when + 0.04);
    const bodyGain = ctx.createGain();
    bodyGain.gain.setValueAtTime(0.0001, when);
    bodyGain.gain.exponentialRampToValueAtTime(Math.max(0.0001, level * 0.3), when + 0.003);
    bodyGain.gain.exponentialRampToValueAtTime(0.0001, when + 0.06);
    body.connect(bodyGain);
    bodyGain.connect(bus);
    body.start(when);
    body.stop(when + 0.08);

    const noise = ctx.createBufferSource();
    noise.buffer = this.noise;
    const band = ctx.createBiquadFilter();
    band.type = "bandpass";
    band.frequency.value = 1100;
    band.Q.value = 3.5;
    const gain = ctx.createGain();
    gain.gain.setValueAtTime(Math.max(0.0001, level * 0.6), when);
    gain.gain.exponentialRampToValueAtTime(0.0001, when + decay);
    noise.connect(band);
    band.connect(gain);
    gain.connect(bus);
    noise.start(when, Math.random() * 0.7);
    noise.stop(when + decay + 0.01);
  }
}
