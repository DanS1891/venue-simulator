"""Short IRs for the 'check on' modes (phone, car, laptop): small spaces only.
The tone of each speaker is done with EQ in the plugin."""
import sys, numpy as np, soundfile as sf
from scipy.signal import butter, sosfilt, sosfiltfilt
SR = 48000
rng = np.random.default_rng(3)
OUT = sys.argv[1]
spec = {"phone": (0.05, 0.25, 6), "car": (0.12, 0.35, 14), "laptop": (0.07, 0.2, 8)}
for name, (rt, late_gain, n_refl) in spec.items():
    n = int((rt * 1.3 + 0.02) * SR)
    t = np.arange(n) / SR
    ir = np.zeros((n, 2))
    ir[int(0.001 * SR)] = 1.0
    for _ in range(n_refl):
        for ch in range(2):
            i = int(rng.uniform(0.0015, 0.012) * SR)
            ir[i, ch] += rng.uniform(-0.4, 0.4)
    late = sosfilt(butter(2, 6000, "lowpass", fs=SR, output="sos"), rng.standard_normal((n, 2)), axis=0)
    late *= np.exp(-6.91 * t / rt)[:, None] * np.clip((t - 0.002) / 0.003, 0, 1)[:, None]
    late *= late_gain / np.sqrt(np.mean(late[: int(0.02 * SR)] ** 2) + 1e-9) * 0.05
    ir += late
    # bass below 150 Hz is the same in both channels, so the kick sits dead centre
    low = sosfiltfilt(butter(4, 150, "lowpass", fs=SR, output="sos"), ir, axis=0)
    ir = ir - low + low.mean(axis=1, keepdims=True)
    ir /= np.sqrt(np.sum(ir ** 2) / 2)
    ir *= 0.9 / np.max(np.abs(ir))
    sf.write(f"{OUT}/{name}_middle.wav", ir.astype(np.float32), SR, subtype="PCM_16")
    print(name, n / SR)
