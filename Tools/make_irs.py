"""Rough-estimate venue impulse responses for a schranz 'venue simulator'.
Synthetic: frequency-dependent exponential decay, early reflections from
room dimensions, axial room modes, distance-based direct level + air loss.
"""
import os
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt

SR = 48000
C = 343.0
rng = np.random.default_rng(7)
BANDS = [63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000]

VENUES = {
    # RT60 per band (s), roughly "half-to-full crowd"; dims L,W,H (m)
    "Concrete Warehouse": dict(
        rt=[4.2, 3.8, 3.2, 2.8, 2.6, 2.2, 1.6, 1.0, 0.6],
        dims=(140, 50, 14), drr=dict(Front=6, Middle=-1, Back=-8), dist=dict(Front=6, Middle=30, Back=70),
        modes=True, outdoor=False),
    "Small Basement Club": dict(
        rt=[1.1, 0.95, 0.75, 0.6, 0.55, 0.5, 0.4, 0.3, 0.2],
        dims=(22, 12, 3.5), drr=dict(Front=9, Middle=3, Back=-2), dist=dict(Front=2, Middle=7, Back=15),
        modes=True, outdoor=False),
    "Industrial Hall": dict(
        rt=[3.4, 3.0, 2.6, 2.3, 2.1, 1.8, 1.3, 0.8, 0.5],
        dims=(45, 25, 18), drr=dict(Front=7, Middle=0, Back=-6), dist=dict(Front=4, Middle=15, Back=32),
        modes=True, outdoor=False),
    "Festival Main Stage": dict(
        rt=[0.5, 0.45, 0.4, 0.35, 0.3, 0.25, 0.2, 0.15, 0.1],
        dims=None, drr=dict(Front=18, Middle=11, Back=6), dist=dict(Front=8, Middle=40, Back=100),
        modes=False, outdoor=True),
}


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
        for _ in range(40):
            path = d + rng.uniform(0.3, 2.2) * min(H, W) + rng.uniform(0, L * 0.3)
            dt = (path - d) / C
            g = 0.7 * (d / path) * direct_gain + 0.02
            for ch in range(2):
                i = int((dt + rng.uniform(0, 0.003)) * SR) + t0
                if i < n:
                    ir[i, ch] += g * rng.choice([-1, 1]) * rng.uniform(0.4, 1)
    ir = air_lp(ir, d)

    # late reverb: decorrelated noise, per-band exponential decay
    onset = t0 + int((0.01 if v["outdoor"] else min(v["dims"]) / C) * SR)
    fade_in = np.clip((np.arange(n) - onset) / (0.03 * SR), 0, 1)
    late = np.zeros((n, 2))
    for fc, rt in zip(BANDS, v["rt"]):
        env = np.exp(-6.91 * t / rt) * fade_in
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
                    late += amp * 0.04 * np.sin(2 * np.pi * f * t[:, None] + ph) * env[:, None]

    # scale late tail to hit the target direct-to-reverberant ratio
    e_dir = np.sum(ir[: onset] ** 2)
    e_late = np.sum(late ** 2)
    late *= np.sqrt(e_dir / e_late / 10 ** (v["drr"][pos] / 10))
    ir += late

    # gentle tail fade, normalise loudness (energy) then guard peak
    tail = int(0.05 * SR)
    ir[-tail:] *= np.linspace(1, 0, tail)[:, None]
    ir /= np.sqrt(np.sum(ir ** 2) / 2)
    return ir.astype(np.float32)


out = "Venue IRs"
os.makedirs(out, exist_ok=True)
irs = {(nm, p): make_ir(v, p) for nm, v in VENUES.items() for p in ["Front", "Middle", "Back"]}
g = 0.9 / max(np.max(np.abs(x)) for x in irs.values())
for (name, pos), ir in irs.items():
        ir = ir * g
        fn = f"{out}/{name} - {pos}.wav"
        sf.write(fn, ir, SR, subtype="PCM_24")
        print(fn, f"{len(ir)/SR:.2f}s peak {np.max(np.abs(ir)):.2f}")
