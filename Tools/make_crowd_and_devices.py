"""Synthetic crowd-noise loops (indoor + outdoor) and device impulse responses
(phone speaker, car, earbuds) for the Venue Simulator plugin.
Usage: python make_crowd_and_devices.py <Resources dir>
"""
import sys
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt, lfilter, fftconvolve

SR = 48000
OUT = sys.argv[1]
rng = np.random.default_rng(42)


def bp(x, lo, hi, order=2):
    return sosfilt(butter(order, [lo, hi], "bandpass", fs=SR, output="sos"), x, axis=0)


def pink(n):
    # Paul Kellet-style pink filter on white noise
    b = [0.049922035, -0.095993537, 0.050612699, -0.004408786]
    a = [1, -2.494956002, 2.017265875, -0.522189400]
    return lfilter(b, a, rng.standard_normal(n))


def smooth_rand(n, rate_hz, lo, hi):
    k = int(n / SR * rate_hz) + 3
    pts = rng.uniform(lo, hi, k)
    return np.interp(np.arange(n), np.linspace(0, n, k), pts)


# ------------------------------------------------------------- crowd noise
LOOP = 16.0
n = int((LOOP + 1.0) * SR)
t = np.arange(n) / SR
crowd = np.zeros((n, 2))

# 1) the roar: many voices blurred together
for ch in range(2):
    r = bp(pink(n), 180, 2600) * smooth_rand(n, 0.4, 0.6, 1.0)
    crowd[:, ch] += r / np.std(r) * 0.5

# 2) "woo"s: sung glides through vowel formants
FORMANTS = [(300, 870), (700, 1200), (400, 1900)]
for _ in range(70):
    dur = rng.uniform(0.5, 1.6)
    start = rng.uniform(0, LOOP + 1.0 - dur)
    m = int(dur * SR)
    tt = np.arange(m) / SR
    f_lo, f_hi = rng.uniform(230, 380), rng.uniform(450, 720)
    shape = np.sin(np.pi * np.clip(tt / dur, 0, 1)) ** 0.7
    f0 = (f_lo + (f_hi - f_lo) * shape) * (1 + 0.012 * np.sin(2 * np.pi * 5.5 * tt))
    ph = 2 * np.pi * np.cumsum(f0) / SR
    src = sum(np.sin(k * ph) / k for k in range(1, 12))
    f1, f2 = FORMANTS[rng.integers(len(FORMANTS))]
    voice = bp(src, f1 * 0.7, f1 * 1.4) + 0.5 * bp(src, f2 * 0.8, f2 * 1.25)
    env = np.minimum(1, tt / 0.12) * np.minimum(1, (dur - tt) / 0.35)
    voice = voice * env / (np.max(np.abs(voice)) + 1e-9) * rng.uniform(0.15, 0.5)
    pan = rng.uniform(0.15, 0.85)
    i0 = int(start * SR)
    crowd[i0:i0 + m, 0] += voice * np.sqrt(1 - pan)
    crowd[i0:i0 + m, 1] += voice * np.sqrt(pan)

# 3) whistles
for _ in range(14):
    dur = rng.uniform(0.35, 1.1)
    start = rng.uniform(0, LOOP + 1.0 - dur)
    m = int(dur * SR)
    tt = np.arange(m) / SR
    f = rng.uniform(2100, 2900) * (1 + 0.15 * tt / dur) * (1 + 0.01 * np.sin(2 * np.pi * 7 * tt))
    w = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.minimum(1, tt / 0.03) * np.minimum(1, (dur - tt) / 0.1)
    w *= rng.uniform(0.05, 0.14)
    pan = rng.uniform(0.1, 0.9)
    i0 = int(start * SR)
    crowd[i0:i0 + m, 0] += w * np.sqrt(1 - pan)
    crowd[i0:i0 + m, 1] += w * np.sqrt(pan)

# seamless loop: crossfade the extra second into the start
L = int(LOOP * SR)
x = int(1.0 * SR)
fade = np.linspace(0, 1, x)[:, None]
loop = crowd[:L].copy()
loop[:x] = crowd[L:L + x] * (1 - fade) + crowd[:x] * fade


def finish(sig, name):
    sig = sig / np.sqrt(np.mean(sig ** 2)) * 10 ** (-20 / 20)    # -20 dBFS RMS
    sig = np.clip(sig, -0.99, 0.99)
    sf.write(f"{OUT}/Crowd/{name}.wav", sig.astype(np.float32), SR, subtype="PCM_16")
    print(name, f"{len(sig)/SR:.1f}s")


def room(sig, ir_path, wet):
    ir, _ = sf.read(ir_path)
    out = np.stack([fftconvolve(sig[:, c], ir[:, c])[: len(sig)] for c in range(2)], axis=1)
    # wrap the tail round so the loop stays seamless
    full = np.stack([fftconvolve(sig[:, c], ir[:, c]) for c in range(2)], axis=1)
    tail = full[len(sig):]
    out[: len(tail)] += tail[: len(sig)]
    out = out / np.std(out) * np.std(sig)
    return sig * (1 - wet) + out * wet


import os
os.makedirs(f"{OUT}/Crowd", exist_ok=True)
finish(room(loop, f"{OUT}/IRs/warehouse_middle.wav", 0.7), "crowd_indoor")
finish(room(loop, f"{OUT}/IRs/festival_middle.wav", 0.4), "crowd_outdoor")

# ------------------------------------------------------------- device IRs
def write_ir(ir, name):
    ir = ir / np.sqrt(np.sum(ir ** 2) / 2)
    ir *= 0.9 / max(np.max(np.abs(ir)), 0.9)
    sf.write(f"{OUT}/IRs/{name}_front.wav", ir.astype(np.float32), SR, subtype="PCM_16")
    print(name, f"{len(ir)/SR:.2f}s")


# phone: tiny resonant box + a couple of reflections off your hand/face
m = int(0.03 * SR)
ir = np.zeros((m, 2))
ir[10] = 1.0
for d, g in ((0.0011, 0.35), (0.0023, -0.2), (0.004, 0.1)):
    ir[10 + int(d * SR)] += g
write_ir(ir, "phone")

# car: small hard cabin, about 0.08 s of reverb
m = int(0.25 * SR)
tt = np.arange(m) / SR
ir = np.zeros((m, 2))
ir[10] = 1.0
for _ in range(25):
    for ch in range(2):
        ir[10 + int(rng.uniform(0.001, 0.012) * SR), ch] += rng.uniform(-0.35, 0.35)
late = bp(rng.standard_normal((m, 2)), 100, 8000) * np.exp(-6.91 * tt / 0.08)[:, None]
ir += late * 0.25
write_ir(ir, "car")

# earbuds: no room at all, straight into your ears
ir = np.zeros((256, 2))
ir[10] = 1.0
write_ir(ir, "earbuds")
