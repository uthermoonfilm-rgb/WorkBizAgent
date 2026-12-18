# AFTER DARK — Drum Kit for Logic Pro

Every sound here was synthesized from scratch (no samples) by `build_kit.py`, so you own all of it.

| Pad | Sound | Vibe |
|---|---|---|
| C1 | 01 Kick – Headboard | thump + wood knock |
| C#1 | 02 Snare – Spank | skin slap crack |
| D1 | 03 Clap – Slap Stack | layered slaps |
| D#1 | 04 Hat – Zipper | rising zip ticks |
| E1 | 05 Open Hat – Breath | breathy exhale |
| F1 | 06 Perc – Kiss | wet lip pop |
| F#1 | 07 Perc – Bedspring | metallic creak |
| G1 | 08 808 – Heartbeat | double sub thump |
| G#1 | 09 Vox – Ooh | synth formant "ooh" |
| A1 | 10 Vox – Ahh | synth formant "ahh" |
| A#1 | 11 Vox – Gasp | sharp inhale |
| B1 | 12 FX – Sheets | rustle texture |
| C2 | 13 Rim – Snap | finger snap |

## Load it in Logic
**Fastest (Drum Machine Designer):** New Software Instrument track → Drum Machine Designer → drag each WAV onto a pad.

**One instrument (Sampler):** New track → Sampler → select all 13 WAVs in Finder, drag onto the Sampler → drop on **"Drum"** zone mapping. They map chromatically from C1 in file order. Save the patch (Library → Save) so it shows up as "After Dark" forever.

## Tweak / rebuild
Edit numbers in `build_kit.py` (pitch sweeps, decays, formants) and run `python3 build_kit.py`. `demo_beat.py` renders a 140 BPM preview.
