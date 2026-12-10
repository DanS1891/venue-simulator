"""Rough-estimate venue impulse responses for a schranz 'venue simulator'.
Synthetic: frequency-dependent exponential decay, early reflections from
room dimensions, axial room modes, distance-based direct level + air loss.
"""
import os
import sys
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt, sosfiltfilt

SR = 48000
C = 343.0
rng = np.random.default_rng(7)
BANDS = [63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000]

VENUES = {
    # RT60 per band (s), roughly "half-to-full crowd"; dims L,W,H (m).
    # drr = direct-to-reverb ratio (dB). A big PA is very directional, so even at
    # the back you hear more direct sound than plain room physics suggests.
    "warehouse": dict(
        rt=[3.0, 2.8, 2.6, 2.4, 2.3, 2.0, 1.5, 1.0, 0.6],
        dims=(140, 50, 14), drr=dict(front=4, middle=-1.5, back=-4), dist=dict(front=6, middle=30, back=70),
        modes=True, outdoor=False),
    "hall": dict(
        rt=[2.6, 2.4, 2.2, 2.0, 1.9, 1.6, 1.2, 0.8, 0.5],
        dims=(45, 25, 18), drr=dict(front=4, middle=-1, back=-3.5), dist=dict(front=4, middle=15, back=32),
        modes=True, outdoor=False),
    "basement": dict(
        rt=[1.0, 0.85, 0.7, 0.6, 0.55, 0.5, 0.4, 0.3, 0.2],
        dims=(22, 12, 3.5), drr=dict(front=6, middle=1, back=-2), dist=dict(front=2, middle=7, back=15),
        modes=True, outdoor=False),
    "festival": dict(
        rt=[0.5, 0.45, 0.4, 0.35, 0.3, 0.25, 0.2, 0.15, 0.1],
        dims=None, drr=dict(front=18, middle=12, back=7), dist=dict(front=8, middle=40, back=100),
        modes=False, outdoor=True),
    # gritty: low concrete bunker, parallel walls = metallic flutter echo
    "bunker": dict(
        rt=[1.9, 1.7, 1.5, 1.4, 1.4, 1.2, 0.9, 0.6, 0.35],
        dims=(32, 11, 4.2), drr=dict(front=3, middle=-1, back=-4), dist=dict(front=3, middle=12, back=24),
        modes=True, outdoor=False, flutter=0.065),
}
LOW_BAND_GAIN = [0.75, 0.85, 1, 1, 1, 1, 1, 1, 1]   # tame the boom that made the back muddy


def band_sos(fc):
    lo, hi = fc / np.sqrt(2), min(fc * np.sqrt(2), SR / 2 * 0.95)
    if fc == BANDS[0]:
        return butter(2, hi, "lowpass", fs=SR, output="sos")
    if fc == BANDS[-1]:
        return butter(2, lo, "highpass", fs=SR, output="sos")
    return butter(2, [lo, hi], "bandpass", fs=SR, output="sos")


def air_lp(x, d):
    # rough air absorption: cutoff drops with distance
    fc = float(np.clip(20000 * np.exp(-d / 90), 4500, 20000))
    if fc >= 19000:
        return x
    return sosfilt(butter(1, fc, "lowpass", fs=SR, output="sos"), x, axis=0)


def make_ir(v, pos):
    d = v["dist"][pos]
    length = max(v["rt"]) * 1.15 + d / C + 0.1
    n = int(length * SR)
    t = np.arange(n) / SR
    ir = np.zeros((n, 2))

    # direct sound (time-aligned to 0 so the plugin adds no extra latency feel)
    direct_gain = min(1.0, 2.0 / d)
    t0 = int(0.002 * SR)
    ir[t0, :] = direct_gain

    # early reflections
    if v["outdoor"]:
        # ground bounce + a few slaps off structures/delay towers
        refl = [(0.004 + d * 0.0001, 0.5), (0.09, 0.12), (0.17, 0.08), (0.26, 0.05)]
        for k, (dt, g) in enumerate(refl):
            for ch in range(2):
                i = int((dt + rng.uniform(0, 0.004) * ch) * SR) + t0
                if i < n:
                    ir[i, ch] += g * direct_gain * (1 if k == 0 else 1.5)
    else:
        L, W, H = v["dims"]
        # Early reflections: many, quiet and smeared (a short burst each, not a click),
        # all within ~50 ms, so they thicken the sound instead of flamming the kick.
        for _ in range(28):
            extra = rng.uniform(3.0, 17.0)                    # extra path length (m)
            path = d + extra
            dt = extra / C
            g = direct_gain * 0.22 * (d / path) ** 1.5
            burst = int(rng.uniform(0.002, 0.005) * SR)
            env = np.hanning(burst * 2)[burst:] * rng.standard_normal(burst)
            env /= np.sqrt(np.sum(env ** 2)) + 1e-12
            for ch in range(2):
                i = int((dt + rng.uniform(0, 0.002)) * SR) + t0
                if i + burst < n:
                    ir[i:i + burst, ch] += g * env * rng.choice([-1, 1])
        if v.get("flutter"):
            # flutter echo between the parallel walls
            for k in range(1, 14):
                i = int(k * v["flutter"] * SR) + t0
                if i < n:
                    ir[i, :] += direct_gain * 0.3 * 0.7 ** k * np.array([1, -1 if k % 2 else 1])
    ir = air_lp(ir, d)

    # late reverb: decorrelated noise, per-band exponential decay
    onset = t0 + int((0.01 if v["outdoor"] else min(0.015, min(v["dims"]) / C)) * SR)
    fade_in = np.clip((np.arange(n) - onset) / (0.025 * SR), 0, 1) ** 2
    late = np.zeros((n, 2))
    for fc, rt, bg in zip(BANDS, v["rt"], LOW_BAND_GAIN):
        env = np.exp(-6.91 * t / rt) * fade_in * bg
        noise = rng.standard_normal((n, 2))
        late += sosfilt(band_sos(fc), noise, axis=0) * env[:, None]

    # room modes: axial modes below 120 Hz ring on in the low end
    if v["modes"]:
        for dim in v["dims"]:
            for m in range(1, 6):
                f = m * C / (2 * dim)
                if 28 < f < 120:
                    amp = rng.uniform(0.3, 1.0)
                    ph = rng.uniform(0, 2 * np.pi, 2)
                    env = np.exp(-6.91 * t / (v["rt"][0] * 1.1)) * fade_in
                    late += amp * 0.025 * np.sin(2 * np.pi * f * t[:, None] + ph) * env[:, None]

    # scale late tail to hit the target direct-to-reverberant ratio
    e_dir = np.sum(ir[: onset] ** 2)
    e_late = np.sum(late ** 2)
    late *= np.sqrt(e_dir / e_late / 10 ** (v["drr"][pos] / 10))
    ir += late

    # bass below 150 Hz is the same in both channels, so the kick sits dead centre
    low = sosfiltfilt(butter(4, 150, "lowpass", fs=SR, output="sos"), ir, axis=0)
    ir = ir - low + low.mean(axis=1, keepdims=True)
    # gentle tail fade, normalise loudness (energy) then guard peak
    tail = int(0.05 * SR)
    ir[-tail:] *= np.linspace(1, 0, tail)[:, None]
    ir /= np.sqrt(np.sum(ir ** 2) / 2)
    return ir.astype(np.float32)


out = sys.argv[1] if len(sys.argv) > 1 else "Resources/IRs"
os.makedirs(out, exist_ok=True)
irs = {(nm, p): make_ir(v, p) for nm, v in VENUES.items() for p in ["front", "middle", "back"]}
g = 0.9 / max(np.max(np.abs(x)) for x in irs.values())
for (name, pos), ir in irs.items():
    fn = f"{out}/{name}_{pos}.wav"
    sf.write(fn, ir * g, SR, subtype="PCM_16")
    print(fn, f"{len(ir)/SR:.2f}s")
