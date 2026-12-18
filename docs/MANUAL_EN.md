# VOCALIZER 1.0 – User Manual

VOCALIZER is a VST3 vocal processing plugin. It listens to 30 seconds of solo vocals, measures
the voice and sets up the whole chain for you: gain staging, gate, EQ, de-esser, compressor,
saturation, stereo, delay and reverb. Then you fine-tune anything you like – with three sliders,
or in full detail in Advanced view.

![VOCALIZER – main window](images/main-en.png)

## Contents

1. [System requirements](#1-system-requirements)
2. [Installation](#2-installation)
3. [Quick start](#3-quick-start)
4. [Vocal analysis](#4-vocal-analysis)
5. [Controls and screen](#5-controls-and-screen)
6. [Modules and parameters](#6-modules-and-parameters)
7. [Auto mix: Auto amount and Character](#7-auto-mix-auto-amount-and-character)
8. [Metering: dBFS and LUFS](#8-metering-dbfs-and-lufs)
9. [Tips](#9-tips)
10. [Troubleshooting](#10-troubleshooting)
11. [Technical details](#11-technical-details)

---

## 1. System requirements

| | Mac | Windows |
|---|---|---|
| OS | macOS 10.13 or later | Windows 10 / 11, 64-bit |
| CPU | Apple Silicon and Intel (universal binary) | x64 |
| Format | VST3 | VST3 |
| Host | Ableton Live, FL Studio, Reaper, Cubase, Studio One, Bitwig… (any VST3 host) | |

Mono or stereo tracks; output is always stereo. Sample rates 44.1 kHz and up (tested at 44.1 / 48 / 88.2 / 96 kHz).

## 2. Installation

Download the zip for your system from the repository's **Releases** page.

### Mac

1. Unzip `VOCALIZER-1.0.0-macOS-VST3.zip`.
2. Copy the `VOCALIZER.vst3` folder to `~/Library/Audio/Plug-Ins/VST3/`
   (Finder: Go → Go to Folder… → paste the path).
3. The plugin is not signed with an Apple Developer certificate. Unblock it once in Terminal:

   ```
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3
   ```

### Windows

1. Unzip `VOCALIZER-1.0.0-Windows-VST3.zip`.
2. Copy the whole `VOCALIZER.vst3` folder to `C:\Program Files\Common Files\VST3\`.

### Loading it in your DAW

- **Ableton Live:** Settings → Plug-Ins → enable *Use VST3 Plug-In System Folders* → **Rescan**.
- **FL Studio:** Options → Manage plugins → **Find installed plugins**, then star VOCALIZER as a favourite.
- **Other hosts:** run a plugin rescan.

## 3. Quick start

1. Insert VOCALIZER as the **first effect** on your vocal track.
2. **Solo** the track and press play. The plugin listens and shows 00:00 / 00:30.
3. After 30 seconds of singing everything is set and the main window opens.
4. Listen. To change things:
   - **Auto amount** scales the whole automatic setup up or down,
   - **Character** changes the colour (Natural / Warm / Bright / Airy),
   - or click a module and adjust its sliders.

> Not sure what a module does? Click **Help** in the top right corner.

## 4. Vocal analysis

The analysis starts by itself the first time you open the plugin. Run it again any time with
**Re-analyze (30 s)** in the right panel.

- Only time with sound counts (above −80 dBFS). When the DAW is stopped, the countdown pauses.
- **Stop & analyze now** – finish early (after at least 3 s), useful for short takes.
- **Restart** – throw away what was recorded and listen again.
- **Skip – use defaults** – skip the analysis and start from a neutral chain. You can analyse later.

### What the analysis measures

| Measurement | Used for |
|---|---|
| Vocal level (RMS of sung parts; integrated loudness in LUFS) | **Gain** – brings the vocal to −20 dBFS RMS |
| Noise floor (between phrases) | **Gate** – threshold 8 dB above the noise, never higher than −38 dBFS |
| Dynamic range (loud vs quiet singing) | **Compressor Amount** – more range, more compression |
| Mud zone (200–500 Hz vs mids) | **Mud** – cut of up to −6 dB at the detected frequency |
| Lowest useful frequency of the voice | **Low cut** – 0.75 × that frequency (60–180 Hz) |
| 2–5 kHz presence and 10–15 kHz air | **Presence** (−2 to +5 dB), **Air** (0 to +6 dB) |
| Sibilance (the sharpest 15 % of the singing, 4.5–10 kHz) | **De-esser Frequency** and **Amount** |

Delay, reverb, saturation and stereo are not measured – they follow **Auto amount** and
**Character** (section 7). The analysis result is saved with your project.

## 5. Controls and screen

![Advanced view](images/advanced-en.png)

### Header

| Control | What it does |
|---|---|
| **Simple / Advanced** | Simple: 1–3 key sliders per module. Advanced: every parameter of the module as a knob. |
| **dBFS / LUFS** | Units for all meters and measured levels (section 8). |
| **IN / OUT** | Input and output meters. |
| **EN / CZ** | Interface language. Control names stay in English in both languages. |
| **Help** | Shows a one-line description under every module and detailed help for the selected module on the right: *What it does* and *When to touch it*. |
| **⏻** | Bypasses the whole plugin. |

### Module tiles

Every module has a tile with its **main knob** (Input has two: Gain and Gate) and an **on/off switch**.
Click a tile to select the module; its detail appears below.

- **Amber dot** next to the name = you changed the module by hand.
- **Reset to auto** (in the module detail) brings back the automatic values.

### Knobs and sliders

- drag up/down (knobs) or sideways (sliders),
- **double-click** resets to the default,
- every parameter can be automated in your DAW.

### Window size

Drag the bottom-right corner to resize (60–150 %); the aspect ratio is kept.

## 6. Modules and parameters

Signal flow:

```
Input → EQ → De-esser → Compressor → Saturation → Stereo ─┬─ (dry) ──────────┬→ Output
                                                          ├→ Delay ──────────┤
                                                          └→ Reverb ─────────┘
```

Delay and reverb run in parallel like sends – the dry vocal stays clean and the effects are mixed in.

In the tables: **S** = shown in Simple view, **A** = Advanced only.

### Input – gain staging and gate

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Gain | −24 to +24 dB | 0 dB | S | Input gain. Set by the analysis. |
| Gate | −90 to −20 dB (−90 = Off) | Off | S | Below the threshold the signal is turned down by 30 dB. |
| Gate release | 10–500 ms | 80 ms | A | How fast the gate closes after a phrase. |

The gate silences noise **in the pauses** only. It does not remove noise under the singing.

### EQ

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Low cut | 20–300 Hz | 80 Hz | S | High-pass, 24 dB/octave. Removes rumble and handling noise. |
| Presence | −6 to +9 dB | 0 dB | S | Intelligibility (bell, Q 0.9). |
| Air | −3 to +9 dB | 0 dB | S | Air, high shelf from 10 kHz. |
| Mud | −12 to +6 dB | 0 dB | A | Muddiness, bell Q 1.0. |
| Mud freq | 150–800 Hz | 320 Hz | A | Frequency of the Mud band. |
| Presence freq | 1.5–6 kHz | 3.2 kHz | A | Frequency of the Presence band. |

The graph shows the real EQ curve. Points: 1 Low cut, 2 Mud, 3 Presence, 4 Air.

### De-esser

Split-band: only the sibilance band is turned down, and only while a sibilant sound plays.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Amount | 0–100 % | 40 % | S | Strength: threshold −12 to −38 dB, max reduction 2–14 dB. |
| Frequency | 3–12 kHz | 6.5 kHz | S | Where the sibilance is. Set by the analysis. |

The **GR** bar shows the current gain reduction.

### Compressor

Stereo-linked, 6 dB soft knee, automatic makeup gain.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Amount | 0–100 % | 50 % | S | Threshold −10 to −32 dB and ratio 1.5:1 to 6:1 in one control. |
| Speed | 0–100 % | 50 % | S | Slow (attack 25 ms / release 300 ms) to fast (2 ms / 50 ms). |
| Makeup | −6 to +12 dB | 0 dB | A | Extra level on top of the automatic makeup. |

### Saturation

Warm tape-style saturation, 2× oversampled to avoid aliasing.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Warmth | 0–100 % | 20 % | S | Amount of saturation. |
| Mix | 0–100 % | 50 % | S | Saturated vs clean signal. |
| Tone | −10 to +10 | 0 | A | Colour of the saturation (±6 dB above 3 kHz). |

### Delay

Tempo-synced ping-pong delay that ducks while you sing.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Mix | 0–60 % | 10 % | S | Level of the echoes. |
| Time | 1/4, 1/8 D, 1/8, 1/16, 1/4 D, 1/2 | 1/8 D | S | Note length at the project tempo (D = dotted). |
| Feedback | 0–90 % | 25 % | A | Number of repeats. |
| Ducking | 0–18 dB | 6 dB | A | How much the echoes step back while you sing. |
| Tone | 1–12 kHz | 4 kHz | A | Low-pass on the echoes – lower is darker. |

### Reverb

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Mix | 0–60 % | 12 % | S | Reverb level. |
| Size | 0–100 % | 50 % | S | Size of the space. |
| Pre-delay | 0–100 ms | 25 ms | A | Delay before the reverb – keeps the vocal upfront. |
| Damping | 0–100 % | 50 % | A | High-frequency damping of the tail. |

The reverb is fed with the vocal high-passed at 220 Hz plus a little of the delay.

### Stereo

Works on the dry vocal.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Width | 0–200 % | 110 % | S | Stereo width (100 % = unchanged, 0 % = mono). |
| Doubler | 0–100 % | 12 % | S | Subtle doubling for a fuller, wider vocal. |
| Mono below | 20–300 Hz | 120 Hz | A | Below this frequency the vocal stays mono. |

### Output

| Parameter | Range | Default | Description |
|---|---|---|---|
| Output | −12 to +12 dB | 0 dB | Output level (right panel). |

## 7. Auto mix: Auto amount and Character

**Auto amount** (0–100 %, default 80 %) sets how strongly the chain follows the analysis:

- 0 % – neutral (gentle EQ, medium compression, minimal effects),
- 100 % – full corrections from the analysis plus more delay, reverb, saturation and width.

Gain and Gate are always applied in full – they are level corrections, not style.

**Character** adds colour:

| Character | Effect |
|---|---|
| Natural | Less saturation, air and effects – as natural as possible. |
| Warm | More saturation, darker top, less presence. |
| Bright | More presence and air, brighter saturation. |
| Airy | Lots of air, more reverb and delay, wider stereo. |

Changing Auto amount or Character **only recalculates modules you have not edited** (no amber dot).
Your own changes are kept.

## 8. Metering: dBFS and LUFS

The **dBFS / LUFS** switch in the header applies to every meter and measured level:

- **dBFS** – peak level relative to digital full scale (0 dBFS). An amber bar means the signal is at 0 dBFS (risk of clipping).
- **LUFS** – perceived loudness per ITU-R BS.1770 / EBU R128 (K-weighting).
  The IN/OUT meters show *momentary loudness* (400 ms window).
  The vocal level from the analysis is *integrated loudness* with gating (absolute −70 LUFS, relative −10 LU).

## 9. Tips

- Put VOCALIZER **first** in the chain; pitch correction can go after it.
- For the analysis pick a part with both quiet and loud singing (end of a verse into the chorus).
- Use a separate instance and analysis for each vocal (lead, doubles, backing vocals).
- Backing vocals: try **Airy** and more **Width**. Rap: **Natural** and a low delay Mix.
- **Auto amount** around 50–80 % is usually the most natural; 100 % is a finished-mix sound with obvious effects.

## 10. Troubleshooting

| Problem | Fix |
|---|---|
| Mac: "plugin is damaged" / DAW won't load it | Run `xattr -cr ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3` and restart the DAW. |
| DAW doesn't list the plugin | Check the VST3 folder (section 2) and rescan plugins. |
| Analysis stuck on "Waiting for audio" | Press play; the track must have signal above −80 dBFS and VOCALIZER must be on that track. |
| Word starts/ends get cut | Lower **Gate** (Input) or raise **Gate release** in Advanced. |
| Vocal sounds squashed | Lower the compressor **Amount** or **Auto amount**. |
| Sibilance still harsh | Raise **De-esser Amount** or move **Frequency**. |
| Too many effects | Lower **Auto amount** or the Delay/Reverb Mix, or choose **Natural**. |

## 11. Technical details

- VST3, 64-bit; Mac universal (arm64 + x86_64), Windows x64.
- Mono or stereo in, stereo out.
- Latency: a few samples (saturation oversampling), compensated automatically by the DAW.
- Tail: up to 4 s.
- Plugin state (parameters, analysis result, language, units, view) is saved with the project.
- Built with JUCE 8.

### Planned

- **Mix fit** – sidechain and frequency ducking of the backing track (VOCALIZER Link companion).
- Spectral denoiser.
- Presets.
