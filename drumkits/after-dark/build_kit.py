"""AFTER DARK — a suggestive, fully synthesized drum kit for Logic Pro.
Run: python3 build_kit.py   -> writes 24-bit/44.1k WAVs into ./samples
Only needs numpy.
"""
import math, os, wave
import numpy as np

SR = 44100
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "samples")
rng = np.random.default_rng(69)


def t(dur):
    return np.arange(int(SR * dur)) / SR


def env(dur, attack=0.001, decay=0.2):
    x = t(dur)
    a = np.clip(x / max(attack, 1e-6), 0, 1)
    return a * np.exp(-x / decay)


def biquad(x, kind, f, q=0.707):
    w = 2 * math.pi * f / SR
    al = math.sin(w) / (2 * q)
    c = math.cos(w)
    if kind == "lp":
        b = [(1 - c) / 2, 1 - c, (1 - c) / 2]
    elif kind == "hp":
        b = [(1 + c) / 2, -(1 + c), (1 + c) / 2]
    else:  # bandpass, peak gain = Q
        b = [al, 0, -al]
    a = [1 + al, -2 * c, 1 - al]
    b = [v / a[0] for v in b]
    a1, a2 = a[1] / a[0], a[2] / a[0]
    y = np.zeros_like(x)
    x1 = x2 = y1 = y2 = 0.0
    for i, xi in enumerate(x):
        yi = b[0] * xi + b[1] * x1 + b[2] * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, xi, y1, yi
        y[i] = yi
    return y


def noise(dur):
    return rng.uniform(-1, 1, int(SR * dur))


def sweep(dur, f0, f1, k=30):
    x = t(dur)
    f = f1 + (f0 - f1) * np.exp(-x * k)
    return np.sin(2 * np.pi * np.cumsum(f) / SR)


def sat(x, drive=1.5):
    return np.tanh(x * drive) / np.tanh(drive)


def place(dst, src, at):
    i = int(at * SR)
    n = min(len(src), len(dst) - i)
    dst[i:i + n] += src[:n]
    return dst


def formant_vox(dur, f0, formants, breath=0.25, vib=5.0):
    x = t(dur)
    pitch = f0 * (1 + 0.012 * np.sin(2 * np.pi * vib * x)) * (1 - 0.08 * x / dur)
    ph = np.cumsum(pitch) / SR
    src = 2 * (ph % 1.0) - 1  # saw glottal-ish source
    src = src + breath * noise(dur)
    out = sum(g * biquad(src, "bp", f, q) for f, q, g in formants)
    return out


# ---------------------------------------------------------------- sounds
def kick_headboard():
    d = 0.6
    body = sweep(d, 160, 48, 35) * env(d, 0.001, 0.18)
    knock = biquad(noise(0.04), "bp", 900, 4) * env(0.04, 0.0005, 0.008) * 3
    return sat(place(body, knock, 0) * 1.2, 2.2)


def snare_spank():
    d = 0.35
    skin = biquad(noise(d), "bp", 1800, 0.9) * env(d, 0.0003, 0.045) * 2.5
    smack = biquad(noise(d), "hp", 3500) * env(d, 0.0002, 0.012) * 1.5
    flesh = sweep(d, 420, 180, 60) * env(d, 0.0005, 0.03)
    return sat(skin + smack + flesh, 2.5)


def clap_slapstack():
    d = 0.5
    out = np.zeros(int(SR * d))
    for i, off in enumerate([0, 0.011, 0.019, 0.031]):
        hit = biquad(noise(0.2), "bp", 1400 + 150 * i, 1.2) * env(0.2, 0.0003, 0.02 if i < 3 else 0.09)
        place(out, hit * 2.2, off)
    return sat(out, 2)


def hat_zipper():
    d = 0.14
    clicks = np.zeros(int(SR * d))
    n = 16
    for k in range(n):
        tick = biquad(noise(0.006), "hp", 5000 + 250 * k) * env(0.006, 0.0001, 0.0015)
        place(clicks, tick * (0.5 + k / n), k * 0.0065)
    return clicks * env(d, 0.001, 0.08) * 2


def hat_breath():
    d = 0.9
    x = noise(d)
    b = biquad(biquad(x, "bp", 2600, 1.5), "bp", 1100, 0.8)
    e = env(d, 0.06, 0.25)
    return b * e * 6


def perc_kiss():
    d = 0.18
    pop = sweep(d, 2400, 700, 140) * env(d, 0.0003, 0.012)
    wet = biquad(noise(d), "bp", 3200, 3) * env(d, 0.004, 0.02) * 2
    return sat(pop + wet, 1.6)


def perc_bedspring():
    d = 1.2
    x = t(d)
    wob = 1 + 0.06 * np.sin(2 * np.pi * 7 * x) * np.exp(-x * 2)
    partials = [(612, 1.0), (1438, 0.6), (2301, 0.45), (3177, 0.3), (4520, 0.2)]
    out = sum(a * np.sin(2 * np.pi * f * np.cumsum(wob) / SR) * np.exp(-x * (3 + f / 900))
              for f, a in partials)
    creak = biquad(noise(d), "bp", 380, 6) * env(d, 0.02, 0.15) * 1.5
    return out * np.clip(x / 0.002, 0, 1) + creak


def sub_heartbeat():
    d = 1.0
    out = np.zeros(int(SR * d))
    for off, amp in [(0, 1.0), (0.22, 0.7)]:
        beat = sweep(0.5, 90, 42, 20) * env(0.5, 0.004, 0.13) * amp
        place(out, beat, off)
    return sat(out, 1.8)


def vox_ooh():
    d = 0.9
    v = formant_vox(d, 210, [(300, 6, 1.0), (870, 8, 0.4), (2240, 10, 0.15)], breath=0.4)
    return v * env(d, 0.08, 0.35)


def vox_ahh():
    d = 1.0
    v = formant_vox(d, 240, [(800, 6, 1.0), (1150, 7, 0.6), (2900, 10, 0.2)], breath=0.35)
    x = t(d)
    shape = np.clip(x / 0.03, 0, 1) * np.exp(-((x - 0.25) ** 2) / 0.08)
    return v * shape


def vox_gasp():
    d = 0.45
    x = t(d)
    n = biquad(biquad(noise(d), "bp", 1800, 1.2), "hp", 600)
    rise = (x / d) ** 2.5 * (x < d * 0.92) + (x >= d * 0.92) * np.exp(-(x - d * 0.92) * 300)
    return n * rise * 5


def fx_sheets():
    d = 1.4
    x = t(d)
    grain = noise(d) * (rng.uniform(0, 1, len(x)) > 0.6)
    mod = 0.5 + 0.5 * np.sin(2 * np.pi * 2.3 * x) * np.sin(2 * np.pi * 0.7 * x)
    return biquad(biquad(grain, "hp", 1500), "lp", 7000) * mod * np.sin(np.pi * x / d) * 1.4


def rim_snap():
    d = 0.15
    crack = biquad(noise(d), "bp", 2900, 2.5) * env(d, 0.0002, 0.01) * 4
    tone = sweep(d, 1800, 1300, 80) * env(d, 0.0002, 0.015) * 0.6
    return sat(crack + tone, 2)


KIT = [
    ("01_Kick_Headboard", kick_headboard),
    ("02_Snare_Spank", snare_spank),
    ("03_Clap_SlapStack", clap_slapstack),
    ("04_HatClosed_Zipper", hat_zipper),
    ("05_HatOpen_Breath", hat_breath),
    ("06_Perc_Kiss", perc_kiss),
    ("07_Perc_Bedspring", perc_bedspring),
    ("08_808_Heartbeat", sub_heartbeat),
    ("09_Vox_Ooh", vox_ooh),
    ("10_Vox_Ahh", vox_ahh),
    ("11_Vox_Gasp", vox_gasp),
    ("12_FX_Sheets", fx_sheets),
    ("13_Rim_Snap", rim_snap),
]


def write_wav(path, x):
    x = x - np.mean(x)
    fade = min(len(x), int(SR * 0.005))
    x[-fade:] *= np.linspace(1, 0, fade)
    x = x / (np.max(np.abs(x)) + 1e-9) * 0.89  # ~ -1 dBFS
    pcm = (x * (2 ** 23 - 1)).astype(np.int32)
    raw = b"".join(int(s).to_bytes(4, "little", signed=True)[:3] for s in pcm)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(3)
        w.setframerate(SR)
        w.writeframes(raw)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for name, fn in KIT:
        write_wav(os.path.join(OUT, name + ".wav"), fn())
        print("wrote", name)
