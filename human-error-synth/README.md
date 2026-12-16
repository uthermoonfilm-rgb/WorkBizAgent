# HUMAN ERROR — analog-style synth for Where We Fade

*Unauthorized sound.* A polyphonic virtual-analog instrument (AU / VST3) for Logic Pro. It's built for
the Where We Fade world, where the machines banned human imperfection, so the core of this synth is imperfection.

![UI](demos/ui.png)

## Fast sound design (start here)
- **SCULPT macros** work on top of any preset:
  - **Tone:** dark ↔ bright (cutoff + envelope)
  - **Grit:** drive, crush, wobble
  - **Space:** delay + reverb
  - **Motion:** filter sweep, drift, width
- **MUTATE** nudges every knob a little, giving you a cousin of the current sound. Click it repeatedly to wander.
- **ERROR** rolls a whole new patch, inside musical ranges so it always plays.
- Hear it: `demos/HumanError_macros_and_dice.mp3`

## Sound engine
- **2 oscillators** (saw / square / triangle / sine, anti-aliased), osc 2 semi + fine, **FM** (osc 2 → osc 1)
- **Unison** up to 7 voices with stereo spread, **sub** and **noise**
- **4-pole ladder filter** (zero-delay feedback, tanh-driven input), with envelope amount, key tracking, and resonance up to self-oscillation
- Separate **filter + amp ADSR**, **LFO** → pitch / filter, **mod wheel** → vibrato, pitch bend ±2
- **Mono/legato + glide**, 8-voice poly with voice stealing, sustain pedal
- **HUMAN ERROR section:** *Drift* (per-note + slow random pitch wander, like old analog), *Drive* (blown-out saturation), *Crush* (sample-rate + bit reduction)
- **Space:** tempo-synced ping-pong delay (follows Logic's BPM) and reverb

## Factory presets
| Preset | Lane |
|---|---|
| Blown Speaker | clipped 7-voice supersaw rage lead |
| Glass Halo | glassy FM dream bell |
| Ghost Choir | dark, breathy washed-out pad |
| Basement 808 | mono distorted sine 808 with glide |
| Toy Ritual | crushed, warbly lo-fi music box |
| Siren Signal | gliding square lead with vibrato + delay |
| Warehouse Acid | resonant mono acid line (techno) |
| Resistance Stab | dub-techno chord stab into long delay |
| Machine Hum | rolling offbeat techno bass |
| Signal Lost | crushed, drifting lo-fi pad |
| Chrome Arp | bright plucky arp |
| Last Human | warm drifting analog poly |
| Overclock | wide distorted mono rave lead |
| Wire Bell | crushed FM bell |
| Halo Saw Pad | huge airy supersaw pad |
| Pocket Lead | thin crushed square lead with glide |
| Fried Pluck | overdriven saw pluck |
| Lullaby Static | drifting, noisy music box |
| Hoover Protest | detuned rave hoover with glide |
| Concrete Sub | clean, deep sine sub |
| Dub Chord | dub stab into a long dotted-quarter delay |
| Scanner Sweep | slow resonant LFO filter sweep |
| Rubber Acid | square-wave acid, extra squelch |

Listen first: `demos/HumanError_preset_reel.mp3` (all presets back to back) or the individual files in `demos/`.

## Getting it into Logic
GitHub Actions builds it on a Mac (`.github/workflows/human-error-synth.yml`), runs Apple's `auval`
validation, and uploads **HumanError-mac.zip** containing a double-click **Human Error Installer.pkg**. See `INSTALL.txt`.

### Build it yourself on a Mac
```bash
cd human-error-synth
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j 8
cp -R "build/HumanError_artefacts/Release/AU/Human Error.component" ~/Library/Audio/Plug-Ins/Components/
```
(needs Xcode command line tools + CMake: `xcode-select --install`, `brew install cmake`)

### Render the preset demos (any OS)
```bash
cmake -B build -DHE_BUILD_RENDERER=ON && cmake --build build -j 8
./build/HumanErrorRender_artefacts/Release/HumanErrorRender demos-out
```

## License note
Built with JUCE 8, which is free for personal use under AGPLv3. If you ever **sell or distribute** this plugin
closed-source, you'll need a JUCE commercial license (the free "Starter" tier covers small revenue).
