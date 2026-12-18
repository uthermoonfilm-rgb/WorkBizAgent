"""Renders a 4-bar 140 BPM trap demo using the kit -> demo_140bpm.wav"""
import numpy as np, build_kit as k
s = {n: f() for n, f in k.KIT}
for n in s: s[n] = s[n] / np.max(np.abs(s[n]))
step = 60 / 140 / 4  # 16th note
out = np.zeros(int(k.SR * step * 64) + k.SR * 2)
def hit(name, i, g=1.0): k.place(out, s[name] * g, i * step)
for bar in range(4):
    b = bar * 16
    for i in [0, 10]: hit("01_Kick_Headboard", b + i, 0.9)
    for i in [0, 3, 10]: hit("08_808_Heartbeat", b + i, 0.7)
    hit("02_Snare_Spank", b + 4, 0.8); hit("03_Clap_SlapStack", b + 12, 0.8)
    for i in range(0, 16, 2): hit("04_HatClosed_Zipper", b + i, 0.35)
    if bar % 2: [hit("04_HatClosed_Zipper", b + 13 + j / 2, 0.3) for j in range(4)]
    hit("06_Perc_Kiss", b + 7, 0.4); hit("13_Rim_Snap", b + 14, 0.4)
hit("07_Perc_Bedspring", 30, 0.35); hit("05_HatOpen_Breath", 46, 0.4)
hit("10_Vox_Ahh", 28, 0.35); hit("09_Vox_Ooh", 60, 0.35); hit("11_Vox_Gasp", 62.2, 0.4)
hit("12_FX_Sheets", 0, 0.2)
k.write_wav("demo_140bpm.wav", out)
print("ok")
