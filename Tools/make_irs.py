"""Venue impulse responses for the Venue Simulator (v2: band-by-band model).

Built per octave band so each position can be shaped the way real PA rigs
behave in real rooms:

- Air absorption on every path (ISO 9613-1 style values, 20 C / 50 % RH):
  high frequencies fade with distance; bass doesn't.
- Line arrays are directional at mid/high frequencies, but bass is
  omnidirectional, so the direct-to-reverb ratio (DRR) is set per band.
- Bass reverb is kept no longer than the mids: the best-rated rock/pop venues
  (Adelman-Larsen et al.) have short reverb at 63-250 Hz, and bass clarity was
  the strongest predictor of how good a venue sounded.
- Big rooms have delay speakers for the middle and back, timed a few ms after
  the main PA (precedence effect), feeding tops only (no subs, no comb filtering
  in the bass).
- Early reflections are short, dense, smeared bursts (no single echoes = no slap).
- Bass below 150 Hz is mono so the kick stays centred.
"""
import os
import sys
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt, sosfiltfilt, firwin2

SR = 48000
C = 343.0
rng = np.random.default_rng(7)
BANDS = np.array([63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000])
AIR_DB_PER_KM = np.array([0.1, 0.4, 1.0, 2.0, 5.0, 10.0, 29.0, 105.0, 370.0])   # 20 C, 50 % RH
# how much more reverberant the bass is than the mids at the listener, in dB
# (line arrays beam the mids/highs at the crowd; bass spreads everywhere)
DIRECTIVITY_DB = np.array([-4.0, -3.0, -1.5, 0.0, 0.5, 1.5, 2.5, 3.0, 3.0])

VENUES = {
    # rt: reverb time per band (s), crowd in. drr: mid-band direct-to-reverb (dB)
    # at each position, counting delay speakers. fills: delay speaker level (dB vs main) per position.
    "warehouse": dict(rt=[2.5, 2.3, 2.3, 2.3, 2.2, 1.9, 1.5, 1.0, 0.6],
                      dims=(140, 50, 14), dist=dict(front=6, middle=30, back=70),
                      drr=dict(front=8, middle=5, back=3), fills=dict(middle=-6, back=-2)),
    "hall":      dict(rt=[2.1, 1.9, 1.9, 1.9, 1.8, 1.6, 1.2, 0.8, 0.5],
                      dims=(45, 25, 18), dist=dict(front=4, middle=15, back=32),
                      drr=dict(front=8, middle=5, back=3.5), fills=dict(middle=-8, back=-4)),
    "basement":  dict(rt=[0.8, 0.7, 0.65, 0.6, 0.55, 0.5, 0.4, 0.3, 0.2],
                      dims=(22, 12, 3.5), dist=dict(front=2, middle=7, back=15),
                      drr=dict(front=9, middle=6, back=3.5), fills=dict()),
    "festival":  dict(rt=[0.5, 0.45, 0.4, 0.35, 0.3, 0.25, 0.2, 0.15, 0.1],
                      dims=None, dist=dict(front=8, middle=40, back=100),
                      drr=dict(front=18, middle=13, back=9), fills=dict(middle=-6, back=-1), outdoor=True),
    # gritty on purpose: raw concrete, parallel walls (flutter), no treatment, no fills
    "bunker":    dict(rt=[1.7, 1.6, 1.5, 1.4, 1.4, 1.2, 0.9, 0.6, 0.35],
                      dims=(32, 11, 4.2), dist=dict(front=3, middle=12, back=24),
                      drr=dict(front=5, middle=3, back=1.5), fills=dict(), flutter=0.065),
}


def band_sos(fc, order=2):
    lo, hi = fc / np.sqrt(2), min(fc * np.sqrt(2), SR / 2 * 0.95)
    if fc == BANDS[0]:
        return butter(order, hi, "lowpass", fs=SR, output="sos")
    if fc == BANDS[-1]:
        return butter(order, lo, "highpass", fs=SR, output="sos")
    return butter(order, [lo, hi], "bandpass", fs=SR, output="sos")


def air_fir(distance):
    """Linear-phase FIR with the air absorption over this distance (same length for all, so arrivals line up)."""
    loss_db = AIR_DB_PER_KM * distance / 1000.0
    freqs = np.concatenate([[0], BANDS, [SR / 2]]) / (SR / 2)
    gains = 10 ** (-np.concatenate([[0], loss_db, [loss_db[-1] * 1.6]]) / 20)
    return firwin2(129, freqs, gains)


def put(buf, idx, sig, ch=None):
    end = min(len(buf), idx + len(sig))
    if idx >= len(buf) or end <= idx:
        return
    if ch is None:
        buf[idx:end] += sig[: end - idx, None]
    else:
        buf[idx:end, ch] += sig[: end - idx]


def make_ir(v, pos):
    d = v["dist"][pos]
    outdoor = v.get("outdoor", False)
    length = max(v["rt"]) * 1.15 + 0.15
    n = int(length * SR)
    t = np.arange(n) / SR
    t0 = int(0.002 * SR)

    # ---- direct sound (main PA), with air absorption
    early = np.zeros((n, 2))
    put(early, t0, air_fir(d))

    # ---- delay speakers: tops only, a cluster 6-14 ms after the main (precedence effect)
    fill_db = v["fills"].get(pos)
    if fill_db is not None:
        hp = butter(2, 180, "highpass", fs=SR, output="sos")
        taps = 6
        for k in range(taps):
            dt = rng.uniform(0.006, 0.014)
            g = 10 ** (fill_db / 20) / np.sqrt(taps) * rng.uniform(0.7, 1.0)
            tap = sosfilt(hp, air_fir(12.0)) * g
            for ch in range(2):
                put(early, t0 + int((dt + rng.uniform(0, 0.0015)) * SR), tap * rng.choice([1, -1]), ch)

    # ---- early reflections: dense, smeared, within ~50 ms
    if outdoor:
        refl = [(0.004 + d * 0.0001, 0.35), (0.09, 0.05), (0.17, 0.035)]     # ground bounce + faint slaps
        for dt, g in refl:
            burst = int(0.004 * SR)
            b = np.hanning(burst * 2)[burst:] * rng.standard_normal(burst)
            b /= np.sqrt(np.sum(b ** 2))
            for ch in range(2):
                put(early, t0 + int(dt * SR), b * g, ch)
    else:
        for _ in range(28):
            extra = rng.uniform(3.0, 17.0)
            path = d + extra
            g = 0.22 * (d / path) ** 1.5 * (0.6 if d > 20 else 1.0)
            burst = int(rng.uniform(0.002, 0.005) * SR)
            b = np.hanning(burst * 2)[burst:] * rng.standard_normal(burst)
            b /= np.sqrt(np.sum(b ** 2)) + 1e-12
            for ch in range(2):
                put(early, t0 + int((extra / C + rng.uniform(0, 0.002)) * SR), b * g * rng.choice([-1, 1]), ch)
        if v.get("flutter"):
            for k in range(1, 14):
                put(early, t0 + int(k * v["flutter"] * SR), np.array([0.2 * 0.7 ** k]) * (1 if k % 2 else -1))

    # ---- late reverb, per band, scaled to that band's target direct-to-reverb ratio
    onset = t0 + int((0.01 if outdoor else 0.015) * SR)
    fade_in = np.clip((np.arange(n) - onset) / (0.025 * SR), 0, 1) ** 2
    late = np.zeros((n, 2))
    target_mid = v["drr"][pos]
    for i, (fc, rt) in enumerate(zip(BANDS, v["rt"])):
        sos = band_sos(fc)
        e_band = np.sum(sosfiltfilt(sos, early, axis=0)[: onset + int(0.05 * SR)] ** 2)
        env = np.exp(-6.91 * t / rt) * fade_in
        noise = sosfilt(sos, rng.standard_normal((n, 2)), axis=0) * env[:, None]
        e_noise = np.sum(sosfiltfilt(sos, noise, axis=0) ** 2) + 1e-15
        drr_b = target_mid + DIRECTIVITY_DB[i]
        late += noise * np.sqrt(e_band / e_noise / 10 ** (drr_b / 10))

    # gentle low room modes (much quieter than before: they were part of the mud)
    if not outdoor:
        for dim in v["dims"]:
            for m in range(1, 4):
                f = m * C / (2 * dim)
                if 30 < f < 100:
                    ph = rng.uniform(0, 2 * np.pi, 2)
                    env = np.exp(-6.91 * t / (v["rt"][0] * 0.9)) * fade_in
                    late += 0.004 * rng.uniform(0.4, 1.0) * np.sin(2 * np.pi * f * t[:, None] + ph) * env[:, None]

    ir = early + late

    # bass below 150 Hz the same in both channels, so the kick sits dead centre
    low = sosfiltfilt(butter(4, 150, "lowpass", fs=SR, output="sos"), ir, axis=0)
    ir = ir - low + low.mean(axis=1, keepdims=True)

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
