# VOCALIZER 1.6 – User Manual

VOCALIZER is a VST3 vocal processing plugin. It listens to 30 seconds of solo vocals, measures
the voice and, following the style you pick (Pop, R&B, Hip-hop, Rock, Acoustic), sets up the whole
chain: gain staging, gate, EQ, de-esser, compressor, saturation, stereo, delay and reverb.
**Mix fit** also makes room for the vocal in the beat. Then you fine-tune anything you like and
**add more effects** (another EQ, Gate, Compressor, …) anywhere in the chain.

![VOCALIZER – main window](images/main-en.png)

## Contents

1. [System requirements](#1-system-requirements)
2. [Installation](#2-installation)
3. [Quick start](#3-quick-start)
4. [Vocal analysis](#4-vocal-analysis)
5. [Controls and screen](#5-controls-and-screen)
6. [Modules and parameters](#6-modules-and-parameters)
7. [Mix fit – room for the vocal in the beat](#7-mix-fit--room-for-the-vocal-in-the-beat)
8. [Auto mix: Preset, Style, Auto amount and Character](#8-auto-mix-preset-style-auto-amount-and-character)
9. [Metering: dBFS and LUFS](#9-metering-dbfs-and-lufs)
10. [Tips](#10-tips)
11. [Troubleshooting](#11-troubleshooting)
12. [Technical details](#12-technical-details)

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

Download the **installer** for your system from the repository's **Releases** page and **close your DAW**.

| System | File |
|---|---|
| macOS 10.13+ (Apple Silicon and Intel) | `VOCALIZER-<version>-macOS-Installer.pkg` |
| Windows 10 / 11 (64-bit) | `VOCALIZER-<version>-Windows-Setup.exe` |

### Mac

1. Double-click `VOCALIZER-<version>-macOS-Installer.pkg`.
2. Go through the steps (Continue → Install) and enter your Mac password.
   The plugin goes to `/Library/Audio/Plug-Ins/VST3/`. An older copy in your user folder is removed
   so the DAW doesn't see two VOCALIZERs.

**If macOS won't open the installer** ("Apple could not verify…"): the plugin isn't signed with Apple
yet. Click **Done**, open **System Settings → Privacy & Security**, scroll down and click **Open Anyway**
next to the VOCALIZER message, then enter your password. On macOS 14 and older, **right-click** the
installer → **Open** is enough. You need this only once per downloaded installer.

### Windows

1. Double-click `VOCALIZER-<version>-Windows-Setup.exe` and allow administrator rights.
2. Go through the steps (English or Czech). The plugin goes to `C:\Program Files\Common Files\VST3\`.

**If "Windows protected your PC" appears** (SmartScreen, for unsigned programs): click
**More info → Run anyway**.

Uninstall: **Settings → Apps → VOCALIZER → Uninstall**.

### Zip (no installer)

Releases also have a zip with the plugin and simple scripts (Mac: `install_mac.command`, Windows:
`Install-VOCALIZER.bat`). You can also copy the `VOCALIZER.vst3` folder yourself – Mac:
`/Library/Audio/Plug-Ins/VST3/` or `~/Library/Audio/Plug-Ins/VST3/`, Windows:
`C:\Program Files\Common Files\VST3\`. If macOS blocks a hand-copied plugin:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3
```

### Updates

When its window opens (once per DAW session), VOCALIZER checks GitHub for a newer version. If there
is one, an amber **UPDATE** button appears in the header:

1. Click **UPDATE** → **Download**. The installer is saved to your *Downloads* folder and opens by itself.
2. Close your DAW (the plugin cannot replace itself while it is loaded).
3. Click through the installer and reopen your DAW. Projects and settings are kept.

The check needs an internet connection; without one the button simply does not appear.

### Loading it in your DAW

- **Ableton Live:** Settings → Plug-Ins → enable *Use VST3 Plug-In System Folders* → **Rescan**.
- **FL Studio:** Options → Manage plugins → **Find installed plugins**, then star VOCALIZER.
- **Other hosts:** run a plugin rescan.

## 3. Quick start

1. Insert VOCALIZER as the **first effect** on your vocal track.
2. Pick a **Style** in the right panel (Pop, R&B, Hip-hop, Rock, Acoustic).
3. **Solo** the track and press play. The plugin listens and shows 00:00 / 00:30.
4. After 30 seconds of singing everything is set and the main window opens.
5. Want room for the vocal in the beat? See [Mix fit](#7-mix-fit--room-for-the-vocal-in-the-beat).
6. Fine-tune: **Auto amount**, **Character**, or click a module and adjust it.

> Not sure what a module does? Click **Help** in the top right corner.

## 4. Vocal analysis

The analysis starts by itself the first time you open the plugin. Run it again with
**Re-analyze (30 s)** in the right panel.

- Only time with sound counts (above −80 dBFS). When the DAW is stopped, the countdown pauses.
- **Stop & analyze now** – finish early (after at least 3 s).
- **Restart** – listen again from the start.
- **Skip – use defaults** – skip the analysis; the chain follows the style without measurements.
- **Use as Link (beat track)** – on a beat track, switches the plugin to Link mode (section 7).

### What the analysis measures

| Measurement | Used for |
|---|---|
| Vocal level (RMS of sung parts; integrated loudness in LUFS) | **Gain** – brings the vocal to −20 dBFS RMS |
| Noise floor (between phrases) | **Gate** – 8 dB above the noise, never higher than −38 dBFS |
| Dynamic range (loud vs quiet singing) | **Compressor Amount** – together with the style |
| Tonal balance (200–500 Hz, 2–5 kHz, 10–15 kHz vs the mids) | **EQ** – Mud, Presence and Air move the voice towards the style's target |
| Lowest useful frequency of the voice | **Low cut** – 0.75 × that frequency (60–180 Hz) |
| Sibilance (the sharpest 15 % of the singing, 4.5–10 kHz) | **De-esser Frequency** and **Amount** |

The analysis result is saved with the project. Changing the style later **does not need a new
analysis** – the plugin recalculates from the stored measurements.

## 5. Controls and screen

![Advanced view](images/advanced-en.png)

### Header

| Control | What it does |
|---|---|
| **Simple / Advanced** | Simple: the 2–3 key controls of a module. Advanced: every parameter as a knob. |
| **dBFS / LUFS** | Units for all meters and measured levels (section 9). |
| **IN / OUT** | Input and output meters. |
| **EN / CZ** | Interface language. Control names stay in English in both languages. |
| **Help** | A one-line description under every module and detailed help for the selected module. |
| **⏻** | Bypasses the whole plugin. |

### Module tiles = the chain

The tiles run left to right **in the order the sound is processed**. Default row: Input, EQ,
De-esser, Compressor, Saturation, Stereo, Delay, Reverb, then the **+ Add effect** button and Mix fit
at the end. Each tile has a **main knob** (Input has two: Gain and Gate) and an **on/off switch**.
Click a tile to select the module; its detail appears below.

- **Moving:** grab a tile (anywhere except the knob and the switch) and drag it left or right.
  A purple line shows where it will go. This changes the processing order – e.g. compressor before EQ.
- **Right-click** a tile: **Duplicate**, **Move left / right**, and **Remove** for added effects.
- **+ Add effect** adds another effect at the end of the chain: EQ, Gate, Compressor, De-esser,
  Saturation, Delay or Reverb (section 6, Added effects). Every type can be in the chain several
  times, each in a different place with different settings.
- When the tiles don't fit, a **scrollbar** appears below them; the mouse wheel scrolls the row too.
- **Amber dot** next to the name = you changed the module by hand. **Purple stripe** top-left = an added effect.
- **Reset to auto** (in the module detail) brings back the automatic values; **Reset** for added effects.

### Controls

- knobs: drag up/down, sliders: drag sideways,
- **points in the EQ and reverb EQ graphs**: drag (sideways = frequency, up/down = level),
- **Q (bandwidth) of a point**: drag while holding **Alt** (**Option** on Mac) – up = narrower,
  down = wider; or use the **mouse wheel** over the point,
- **double-click** a knob, slider or point to reset it,
- every parameter can be automated in your DAW.

### Window size

Drag the bottom-right corner to resize (60–150 %); the aspect ratio is kept.

## 6. Modules and parameters

Default signal flow (change it by dragging the tiles):

```
Input → EQ → De-esser → Compressor → Saturation → Stereo → Delay → Reverb → Output
                                                         ↑
           Mix fit measures the vocal here – before the first Delay or Reverb – and sends it to the beat track
```

Delay and Reverb add echoes/reverb to the signal passing through them (the dry signal stays whole,
Mix sets the effect level). With Reverb after Delay, the echoes get reverb too.

In the tables: **S** = shown in Simple, **A** = Advanced only, **T** = on the tile.

### Input – gain staging and gate

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Gain | −24 to +24 dB | 0 dB | S, T | Input gain. Set by the analysis. |
| Gate | −90 to −20 dB (−90 = Off) | Off | S, T | Below the threshold the signal is turned down by 30 dB. |
| Gate release | 10–500 ms | 80 ms | A | How fast the gate closes after a phrase. |

The gate removes noise **between phrases** only, not under the singing.

### EQ

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Mix | 0–100 % | 100 % | T | How strongly the whole EQ applies (0 % = flat). Low cut is not affected. |
| Low cut | 20–300 Hz | 80 Hz | S | High-pass, 24 dB/oct. Point 1. |
| Presence | −36 to +36 dB | 0 dB | S | Intelligibility (bell). Point 3. |
| Air | −36 to +36 dB | 0 dB | S | High shelf. Point 4. |
| Mud | −36 to +36 dB | 0 dB | A | Muddiness (bell). Point 2. |
| Mud freq | 60–1500 Hz | 320 Hz | A | Frequency of the Mud band. |
| Presence freq | 0.8–9 kHz | 3.2 kHz | A | Frequency of the Presence band. |
| Air freq | 3–18 kHz | 10 kHz | A | Where the Air shelf starts. |
| Low cut Q | 0.4–2.5 | 0.71 | A | Resonance of the cut (0.71 = no bump). |
| Mud Q / Presence Q | 0.2–12 | 1.0 / 0.9 | A | Bandwidth (low Q = wide, high Q = narrow). |
| Air Q | 0.3–2.5 | 0.71 | A | Steepness of the shelf. |

Band gains have no practical ceiling: ±36 dB.

#### EQ graph and live spectrum

| In the graph | Meaning |
|---|---|
| **Grey area** | Spectrum **before EQ**. |
| **Light purple line** | Spectrum **after EQ** – the actual resulting sound. |
| **Strong purple curve with points 1–4** | The **EQ settings**: 1 Low cut, 2 Mud, 3 Presence, 4 Air. **Drag the points.** |
| **Orange area – Reduced** | Where the EQ **actually turned the sound down**. |
| **Blue area – Boosted** | Where the EQ **actually turned the sound up**. |
| **Tags** (e.g. "−2.9 dB @ 222 Hz") | The strongest cut and the strongest boost. |

Dragging: **sideways** = frequency, **up/down** = level (point 1 Low cut has frequency only).
**Alt / Option + drag** (or the mouse wheel over a point) changes **Q** – the bandwidth, or the
resonance for Low cut. While dragging or hovering, the point shows its frequency, gain and Q.
Double-click a point to reset it. You can drag past the edge of the graph – **the graph's scale grows
by itself** (±18 dB up to ±42 dB), so big boosts and cuts stay fully visible.
The spectrum updates live (~30 times per second), has its own scale (−100 to −10 dB) and a +3 dB/oct tilt.

### De-esser

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Amount | 0–100 % | 40 % | S, T | Threshold −12 to −38 dB, max reduction 2–14 dB. |
| Frequency | 3–12 kHz | 6.5 kHz | S | Where the sibilance is. Set by the analysis. |

### Compressor

Stereo-linked, 6 dB soft knee, automatic makeup gain.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Amount | 0–100 % | 50 % | S, T | Threshold −10 to −32 dB and ratio 1.5:1 to 6:1 in one control. |
| Speed | 0–100 % | 50 % | S | Slow (25 / 300 ms) to fast (2 / 50 ms). |
| Makeup | −6 to +12 dB | 0 dB | A | Extra level on top of the automatic makeup. |

### Saturation

2× oversampled. The **type** is chosen with the switch in the module detail.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Type | Tube / Overdrive | Tube | switch | **Tube** – warm, smooth, even harmonics. **Overdrive** – gritty, aggressive, odd harmonics, more mids. |
| Warmth | 0–100 % | 20 % | S, T | Amount of saturation. |
| Mix | 0–100 % | 50 % | S | Saturated vs clean signal. |
| Tone | −10 to +10 | 0 | A | Colour of the saturation (±6 dB above 3 kHz). |

### Delay

Tempo-synced ping-pong delay that ducks while you sing.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Mix | 0–60 % | 10 % | S, T | Level of the echoes. |
| Time | 1/4, 1/8 D, 1/8, 1/16, 1/4 D, 1/2 | 1/8 D | S | Note length at the project tempo (D = dotted). |
| Feedback | 0–90 % | 25 % | A | Number of repeats. |
| Ducking | 0–18 dB | 6 dB | A | How many dB the echoes drop while you sing. |
| Tone | 1–12 kHz | 4 kHz | A | Low-pass on the echoes. |

### Reverb

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Mix | 0–60 % | 12 % | S, T | Reverb level. |
| Size | 0–100 % | 50 % | S | Size of the space. |
| Pre-delay | 0–100 ms | 25 ms | A | Delay before the reverb. |
| Damping | 0–100 % | 50 % | A | High-frequency damping of the tail. |
| Low cut | 20–1000 Hz | 250 Hz | A, graph L | No reverb below this frequency (against mud). |
| High cut | 1–20 kHz | 8 kHz | A, graph H | No reverb above this frequency (against hiss). |
| Mid | −36 to +36 dB | 0 dB | A, graph M | Boost/cut of a middle band. |
| Mid freq | 200 Hz – 5 kHz | 1 kHz | A, graph M | Frequency of the middle band. |
| Low cut Q / High cut Q | 0.4–2.5 | 0.71 | A | Resonance of the cuts. |
| Mid Q | 0.2–12 | 0.8 | A | Width of the middle band. |

The **reverb EQ** decides which frequencies the space has – it shapes only the reverb, not the
vocal. Drag the points **L** (Low cut), **M** (Mid – sideways and up/down) and **H** (High cut);
Alt/Option + drag changes Q.

### Stereo

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Width | 0–200 % | 110 % | S, T | Stereo width (100 % = unchanged, 0 % = mono). |
| Doubler | 0–100 % | 12 % | S | Subtle doubling. |
| Mono below | 20–300 Hz | 120 Hz | A | Below this frequency the vocal stays mono. |

### Mix fit

See section 7.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Threshold | −30 to +6 dB | −4 dB | knob, T | How loud the singing must be to duck. 0 dB = your vocal's normal level in that band (measured continuously), −4 dB = ducks at normal singing, positive = only on loud parts. |
| Ratio | 1–10 : 1 | 2 : 1 | knob | How much it ducks per dB of singing above the threshold (2 : 1 = half a dB). |
| Attack | 5–500 ms | 80 ms | knob | How fast the beat ducks when you start singing. |
| Release | 30–3000 ms | 400 ms | knob | How fast the beat comes back when you stop. |
| Bands | 1–8 | 4 (20–150 Hz off, 150 Hz–1 kHz, 1–5 kHz, 5–20 kHz) | graph | The bands split the beat's whole spectrum. **1 band = the whole beat ducks.** |
| Limit (per band) | 0–12 dB | 3 dB | graph | The most the beat may duck in this band (maximum GR). |
| ON / OFF (per band) | | 20–150 Hz OFF | graph | A switched-off band is never ducked. |

### Added effects

![An added EQ 2 in the chain](images/chain-en.png)

**+ Add effect** (or **Duplicate** in the right-click menu) adds another effect to the chain. Up to
**8 effects** can be added, any types and any number of each (e.g. two EQs and three compressors).
Each has **its own settings**; the analysis and Style/Character never change it. Names are numbered
in chain order: the first EQ added after the built-in one is **EQ 2**. **Duplicate** on a built-in
module creates an added effect of the same type with the same sound (Stereo and Mix fit can't be duplicated).

| Type | Parameters | On the tile |
|---|---|---|
| **EQ** | Low cut, 2 bell bands (frequency, gain ±36 dB, Q), high shelf (frequency, gain, Q), High cut, Mix. Graph with spectrum and points **L, 1, 2, 3, H**. | Mix |
| **Gate** | Threshold (−90 = Off), Range (how far it turns down, 0–80 dB), Attack, Release, input Gain. | Threshold |
| **Compressor** | Threshold, Ratio 1–20 : 1, Attack 0.1–100 ms, Release, Knee, Makeup, Mix (parallel compression). Shows GR. | Threshold |
| **De-esser** | Amount, Frequency, Range (max. reduction). | Amount |
| **Saturation** | Drive, Type Tube / Overdrive, Mix, Tone, Output. | Drive |
| **Delay** | Mix, Time (tempo-synced), Feedback, Tone, Ducking, Ping-pong. | Mix |
| **Reverb** | Mix, Size, Damping, Pre-delay, Low cut, High cut, Width. | Mix |

Added effects are saved with the project (type, order and values) and can be automated: in the DAW
they are called **FX 1 P1 … FX 8 P12** and show their values in real units (Hz, dB, ms).

### Output

| Parameter | Range | Default | Description |
|---|---|---|---|
| Output | −12 to +12 dB | 0 dB | Output level (right panel). |

## 7. Mix fit – room for the vocal in the beat

Mix fit turns the beat down **only where and when** it clashes with the voice, so the vocal sits in
the mix without being louder.

![Mix fit](images/mixfit-cs.png)

A plugin on the vocal cannot change another track by itself, so Mix fit is set up like this:

1. Put **another VOCALIZER** on the beat track (or the bus/group with the backing track).
2. Click **Use as Link (beat track)** in its window. It switches to **Link** mode: it does nothing
   else but make room for the vocal. The Link takes the track's name (you can rename it).
3. In the vocal's VOCALIZER open **Mix fit** and pick that track under **Source**.
4. Press play. The plugin **tunes Mix fit by itself** (see below).

### The band graph

The graph shows the bands on a frequency axis (20 Hz – 20 kHz). Each band shows the **GR** in orange
– how many dB the beat is turned down there right now (number at the bottom) – and the vocal's level
in purple. **GR max** above is the largest.

- **Limit:** the orange line with a handle. Drag inside a band up/down – the lower, the more the
  band may duck (0–12 dB). The value is under the GR ("Limit 3.0"). A band never ducks more.
- **Band edges:** drag the purple vertical lines between bands left/right.
- **ON / OFF** above a band switches it.
- **×** above a band removes it; the neighbouring band takes over its range. The last band can't be removed.
- **+ Band** splits the widest band in two (max. 8 bands).
- **1 band** covers the whole spectrum: the whole beat ducks, like a classic sidechain.

### How the ducking works

Mix fit is a **multiband compressor on the beat, driven by your voice**. The beat is split into the
bands with Linkwitz-Riley 24 dB/oct crossovers (together they give exactly the original sound). In
every band that is on, the plugin compares the vocal's level in the same band with **Threshold**;
whatever is above ducks the beat by **Ratio**, at the speed of **Attack** and **Release**, and never
more than the band's **Limit**.

- The bands don't overlap, so the GR in the graph is exactly what the beat gets in that band.
- Short gaps between syllables are held and the gain goes through two smoothing stages, so the
  beat doesn't pump.
- **Bass and sub** (20–150 Hz) are **off** by default – kick and bass keep the groove.
- Want gentler ducking? Lower the **Limit** or **Ratio**, or lengthen **Attack**.

### Auto-tune

The first time you pick a beat track under **Source**, the plugin starts listening by itself (the
button shows **Listening… %**). Just play the song – it needs about **8 s** of vocal and beat playing
together. Then it sets:

- **bands**: splits the spectrum where the vocal and the beat clash and switches those on (never bass or sub),
- each band's **Limit** and the **Ratio** from how much the beat masks the vocal (gently – Limit max. 4 dB),
- **Release** from the tempo (about half a beat), **Attack** 80 ms, **Threshold** −4 dB.

The result shows "✓ Tuned automatically" and becomes the new automatic setting (**Reset to auto**
goes back to it). Re-tune any time with the **Auto-tune** button.

All Mix fit settings (Threshold, Ratio, Attack, Release, the bands, their edges and Limits) live in the plugin **on the vocal**
and can be automated. Turn the Link back into a normal VOCALIZER with **Switch back to vocal mode**.

> **Important:** Mix fit works when both tracks run in the **same DAW process** – the default in
> Ableton Live and FL Studio. If the host runs plugins separately (FL Studio "bridged" /
> "Make bridged", Bitwig sandbox *Individually*), the Link does not appear under Source – turn off
> separate hosting for both VOCALIZERs (in Bitwig use *Together* or *Within Bitwig*).

## 8. Auto mix: Preset, Style, Auto amount and Character

### Preset

A preset is **a goal for the sound**. Pick it in the right panel above Style; the line below tells
you what it aims for. The preset adapts to your voice: its EQ moves are added to the analysis'
corrections, everything else (saturation, delay, reverb, stereo) is set to the preset's values.
Choosing a preset **overwrites the modules, including your edits** (not the added effects or
Mix fit). Character is added on top of the preset too.

| Preset | Goal |
|---|---|
| **None (style only)** | No preset – the analysis and the Style decide. |
| **Warm vocal** | Thick, soft and close. Body kept, highs rounded off, tube warmth, dark short room. |
| **Airy vocal** | Open and breathy. Silky top end, tight low end, sibilance under control, light bright space. |
| **Dreamy vocal** | Floating and wide. Long soft reverb, dotted (1/4 D) echoes, wide doubler. |
| **Upfront vocal** | In your face. Dense compression, forward presence, Overdrive, almost dry. |
| **Intimate vocal** | Close and personal, like a whisper in the ear. Natural tone, very little space. |
| **Big pop vocal** | Polished radio pop. Bright, wide, glued, with a doubler and a shiny reverb. |
| **Dark & moody** | Dark and emotional. Rolled-off highs, warm saturation, long dark reverb and echoes. |
| **Radio / Lo-fi** | Old radio or phone. Narrow band, pushed mids, Overdrive, small dark room. |

![Preset](images/preset-en.png)

### Style

The style sets the target sound – how a vocal is professionally mixed in that genre.

| Style | Tonal balance | Dynamics | Saturation | Effects | Stereo |
|---|---|---|---|---|---|
| **Pop** | bright, lots of air | firm compression | Tube | 1/8 D delay, medium reverb | wider, doubled |
| **R&B** | smooth, warm, airy | medium-speed compression | Tube | 1/4 delay, longer reverb | widest |
| **Hip-hop** | forward, clear | strong, fast compression | Overdrive | short 1/8 delay, little reverb | narrow, dry |
| **Rock** | mid-forward | strong compression | Overdrive (more) | 1/8 D delay | medium |
| **Acoustic** | natural, open | gentle, slow compression | Tube (light) | 1/4 delay, natural space | natural |

The EQ moves the measured balance of your voice towards the style's target.

### Auto amount

0–100 % (default 80 %): how strongly the chain follows the analysis and the style. 0 % = neutral,
100 % = full corrections and the style's full effects. Gain and Gate are always applied in full.

### Character

| Character | Effect |
|---|---|
| Natural | Less saturation, air and effects. |
| Warm | More saturation, darker top. |
| Bright | More presence and air. |
| Airy | Lots of air, more reverb and delay, wider stereo. |

Changing Style, Auto amount or Character **only recalculates modules you have not edited**
(no amber dot). Your own changes are kept.

## 9. Metering: dBFS and LUFS

- **dBFS** – peak level relative to 0 dBFS. An amber bar means the signal is at 0 dBFS.
- **LUFS** – perceived loudness per ITU-R BS.1770 / EBU R128. Meters show *momentary* loudness
  (400 ms); the analysis shows *integrated* loudness with gating.

## 10. Tips

- Put VOCALIZER **first** in the chain; pitch correction can go after it.
- For the analysis pick a part with both quiet and loud singing.
- Use a separate instance and analysis for each vocal (lead, doubles, backing vocals).
- Mix fit: put the Link on the **bus with the whole backing track**, not on every track.
- Vocal lost behind the beat? Try Mix fit before turning the vocal up.
- Muddy reverb? Raise the reverb's **Low cut** to 300–500 Hz.

## 11. Troubleshooting

| Problem | Fix |
|---|---|
| Mac: "plugin is damaged" | Run `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3` and restart the DAW. |
| Mac: the installer won't open | System Settings → Privacy & Security → **Open Anyway** (section 2). |
| No UPDATE button | You have the latest version, or you are offline. The check runs once per DAW session. |
| DAW doesn't list the plugin | Check the VST3 folder and rescan plugins. |
| Analysis stuck on "Waiting for audio" | Press play; the track must have signal above −80 dBFS. |
| The Link is not under Source | Both instances must run in the same DAW process (section 7); the Link must be on (window "VOCALIZER Link"). |
| Mix fit pumps or ducks too much | Lower a band's **Limit** or the **Ratio**, lengthen **Attack**/**Release**, or click **Auto-tune**. |
| Mix fit ducks the bass | Switch off the lowest band (OFF above it) or move its edge up. |
| The tiles don't fit | There is a scrollbar under the tiles; the mouse wheel scrolls the row too. |
| Mix fit does nothing | Check the Mix fit switch on its tile, Limit > 0, bands switched on, and that both the beat and the vocal play. The green line above the graph shows the status. |
| Word starts/ends get cut | Lower **Gate** or raise **Gate release**. |
| Vocal sounds squashed | Lower the compressor **Amount** or **Auto amount**. |

## 12. Technical details

- VST3, 64-bit; Mac universal (arm64 + x86_64), Windows x64.
- Mono or stereo in, stereo out.
- Latency: a few samples (saturation oversampling), 0 in Link mode; compensated by the DAW.
- Mix fit: 1–8 bands, Linkwitz-Riley 24 dB/oct crossovers with phase compensation (flat sum);
  compressor curve with a 6 dB soft knee on the vocal's activity relative to its continuously measured
  normal level in the same band; a Limit (max. GR) per band; hold up to 250 ms, two-stage
  attack/release with a rate limit; the vocal data is passed every block. Auto-tune measures on a fixed
  10-band grid.
- Added effects: up to 8 slots; their saturation uses anti-aliasing (ADAA) without oversampling,
  so adding them doesn't change the plugin's latency.
- State (parameters, analysis, preset, style, Mix fit auto-tune result, language, units, chain order, added effects, Link mode and Source) is saved with the project.
- Built with JUCE 8.

### Planned

- Spectral denoiser.
- Presets.
