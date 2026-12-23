# VOCALIZER 1.7 – User Manual

VOCALIZER is a VST3 vocal processing plugin. It listens to 30 seconds of solo vocals, measures
the voice and, following the style you pick (Pop, R&B, Hip-hop, Rock, Acoustic), sets up the whole
chain: gain staging, gate, corrective EQ, de-esser, compressor, saturation, stereo, Tone EQ, delay
and reverb. There is one goal: **a professional vocal** – a flat frequency spectrum and a steady level.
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
is one, an amber **UPDATE** button appears in the header; clicking it shows the new version number
and a **What's new** list:

1. Click **UPDATE** → **Download**. The plugin downloads **the installer for your system** (Mac `.pkg`,
   Windows `Setup.exe`) to your *Downloads* folder and opens it.
2. Close your DAW (the plugin cannot replace itself while it is loaded).
3. Click through the installer. It puts the plugin where it belongs, on a Mac it **clears the
   quarantine flag itself** (`xattr`) and removes an old copy – nothing else to do. Reopen your DAW.
   Projects and settings are kept.

The check needs an internet connection; without one the button simply does not appear.

> Why macOS may still warn once: Gatekeeper checks the installer itself **before** any of its code
> runs, so allowing the installer (Open Anyway) has to be done by you. The plugin itself is then
> released from quarantine by the installer.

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

Every detection has a clear goal:

| Module | Goal | What the analysis measures and sets |
|---|---|---|
| **Gain** | the right level for the whole chain | RMS of the sung parts → brings the vocal to −20 dBFS RMS |
| **Gate** | **no background noise** in the vocal | Noise floor in the pauses and the quietest singing → threshold between them: at least 3 dB above the noise, ideally 8 dB above the noise and 10 dB below the quietest singing |
| **EQ** (corrective) | a spectrum **as flat as possible** | Long-term spectrum of the singing (1/12 oct) vs a professional vocal curve → up to 7 bands + Low cut; where a resonance only jumps out sometimes, the band is **dynamic** |
| **De-esser** | find **sibilance** and soften it | The sharpest 15 % of the singing at 4.5–10 kHz → Frequency and Amount |
| **Compressor** | the vocal **doesn't jump in level** and holds its maximum | Dynamic range → Amount and GR; phrase levelling and the peak ceiling run automatically |
| **Reverb** | add **space** | Style and preset → size, pre-delay and Mix |
| **Tone EQ** | colour from the preset | The preset's curve (Warm, Airy, …), section 8 |

Low cut = 0.75 × the lowest useful frequency of the voice (60–180 Hz).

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
| **Logo** | VOCALIZER with "by silenTone." below it (in Ableton the plugin is listed under the vendor **silenTone**). |
| **EN / CZ** | Interface language. Control names stay in English in both languages. |
| **Help** | A one-line description under every module and detailed help for the selected module. |
| **⏻** | Bypasses the whole plugin. |

### Module tiles = the chain

The tiles run left to right **in the order the sound is processed**. Default row: Input, EQ,
De-esser, Compressor, Saturation, Tone EQ, Delay, Reverb, Stereo, then the **+ Add effect** button and Mix fit
at the end. Each tile has a **main knob** (Input has two: Gain and Gate) and an **on/off switch**.
Click a tile to select the module; its detail appears below.

- **Moving:** grab a tile (anywhere except the knob and the switch) and drag it left or right.
  A purple line shows where it will go. This changes the processing order – e.g. compressor before EQ.
- **Right-click** a tile: **Duplicate**, **Move left / right**, and **Remove** for added effects.
- **+ Add effect** adds another effect at the end of the chain (before Stereo, which stays right before Mix fit): EQ, Gate, Compressor, De-esser,
  Saturation, Delay or Reverb (section 6, Added effects). Every type can be in the chain several
  times, each in a different place with different settings.
- When the tiles don't fit, a **scrollbar** appears below them; the mouse wheel scrolls the row too.
- **Amber dot** next to the name = you changed the module by hand. **Purple stripe** top-left = an added effect.
- **Reset to auto** (in the module detail) brings back the automatic values; **Reset** for added effects.

### Controls

- knobs: drag up/down, sliders: drag sideways,
- **points in the EQ and reverb EQ graphs**: drag (sideways = frequency, up/down = level),
- **in the EQ and Tone EQ graph**: click a point = select the band, **double-click empty space = add a
  band**, **right-click** = band type, Dynamic, remove / add,
- **Q (bandwidth) of a point**: drag while holding **Alt** (**Option** on Mac) – up = narrower,
  down = wider; or use the **mouse wheel** over the point,
- **double-click** a knob, slider or point to reset it,
- every parameter can be automated in your DAW.

### Window size

Drag the bottom-right corner to resize (60–150 %); the aspect ratio is kept.

## 6. Modules and parameters

Default signal flow (change it by dragging the tiles):

```
Input → EQ → De-esser → Compressor → Saturation → Tone EQ → Delay → Reverb → Stereo → Output
      (correction: flat)                         (preset colour)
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
| Gate | −90 to −20 dB (−90 = Off) | Off | S, T | Below the threshold the signal is turned down by 30 dB. The analysis puts it between the noise and the quietest singing. |
| Gate release | 10–500 ms | 80 ms | A | How fast the gate closes after a phrase. |

The gate removes noise **between phrases** only, not under the singing.

### EQ

The corrective EQ has one job: **straighten the voice's spectrum** so it is as flat as possible. The
analysis finds resonances and dips (nasal, muddy, harsh spots) and straightens them with **up to 8
bands**. The colour comes from the second EQ – **Tone EQ** before the Delay.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Mix | 0–100 % | 100 % | T | How strongly the whole EQ applies (0 % = flat). |
| Bands | 0–8 | 1 (Low cut) | graph | The analysis usually places 3–8. |
| Band type | Bell, Low shelf, High shelf, Low cut, High cut | | menu | Low/High cut 24 dB/oct. |
| Freq | 20 Hz – 20 kHz | | knob, graph | Band frequency. |
| Gain | −36 to +36 dB | 0 dB | knob, graph | Boost/cut (not used by the cuts). |
| Q | 0.2–12 | | knob, Alt/Option + drag | Bandwidth (low Q = wide). |
| **Dynamic** | off/on | off | switch | The band moves with how loud its frequency is right now. |
| Range | −24 to +24 dB | | knob | How far a dynamic band may move: **negative = down** (cuts when the frequency jumps out), **positive = up**. |
| Threshold | −80 to 0 dB | | knob | From what level in the band a dynamic band starts to move. |

**Working with bands:** click a point to select a band – its controls appear under the graph (type,
Dynamic, Freq, Gain, Q, Range, Threshold, **Remove band**). **Double-click empty space** in the graph
to add a band (max. 8). **Right-click** a point: type, Dynamic, remove; empty space: add a band.

#### Dynamic band

A static band cuts all the time. A dynamic one only **when its frequency jumps out** – for example
when the voice gets nasal or harsh on loud notes. The analysis makes a band dynamic by itself when
a resonance only appears sometimes (the band's level spreads by more than 5 dB). In the graph:

- the point shows a **D**,
- a vertical **bracket** shows how far the band can move (Gain + Range),
- a **live dot with a number** shows how many dB the band has moved up/down **right now**,
- the **amber curve** is the current shape of the EQ while dynamic bands move.

It moves 2 : 1 above the threshold, 8 ms attack and 120 ms release, and never beyond Range.

#### EQ graph and live spectrum

| In the graph | Meaning |
|---|---|
| **Grey area** | Spectrum **before EQ**. |
| **Light purple line** | Spectrum **after EQ** – the actual resulting sound. |
| **Strong purple curve with points 1–8** | The **EQ settings** – band numbers. **Drag the points.** |
| **Ring around a point** | The selected band (its controls are under the graph). |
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

Goal: the vocal **doesn't jump in level** and **holds its maximum**. You control just three things:

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Amount | 0–100 % | 50 % | S, T | Threshold −10 to −32 dB and ratio 1.5:1 to 6:1 in one control. |
| Speed | 0–100 % | 50 % | S | Slow (25 / 300 ms) to fast (2 / 50 ms). |
| **GR** | 1–24 dB | from the analysis | S | The most the compressor may turn the vocal down. Above 70 % of the limit the reduction stops softly. |

The rest runs **automatically in the background**, set by the analysis: makeup gain, slow level
riding of phrases (Leveler, max. ±9 dB, only while singing) and a peak ceiling at the end of the chain
(Ceiling −3 dB). The GR meter in the detail adds up the compressor's and the ceiling's reduction.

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

Stereo is **last in the chain, right before Mix fit**: width and doubler also apply to the echoes and reverb,
and Mono below keeps the lows mono at the very end.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Width | 0–200 % | 110 % | S, T | Stereo width (100 % = unchanged, 0 % = mono). |
| Doubler | 0–100 % | 12 % | S | Subtle doubling. |
| Mono below | 20–300 Hz | 120 Hz | A | Below this frequency the vocal stays mono. |

### Tone EQ

The second EQ, right **before the Delay**. The corrective EQ straightens the voice; Tone EQ gives it
**the preset's colour** (Warm, Airy, Dreamy, …). It works like the EQ (up to 8 bands, types,
Dynamic, Range, Threshold); the tile shows Mix. Without a preset, Style and Character set it; the
preset curves are in section 8. Tone EQ sits after the compressor, so colour boosts don't change how
the compressor works, and echoes and reverb get the same colour as the voice.

### Mix fit

See section 7.

| Parameter | Range | Default | | Description |
|---|---|---|---|---|
| Threshold | −30 to +6 dB | −4 dB | knob, T | How loud the singing must be to duck. 0 dB = your vocal's normal level in that band (measured continuously), −4 dB = ducks at normal singing, positive = only on loud parts. |
| Ratio | 1–10 : 1 | 2 : 1 | knob | How much it ducks per dB of singing above the threshold (2 : 1 = half a dB). |
| **M / S** (per band) | | off | graph | Listening to the beat: **M** mutes a band, **S** plays only the soloed bands. For listening only, not saved with the project. |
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

#### Setting it up in Cakewalk (Cakewalk / Sonar by BandLab)

1. **Find the plugin:** *Edit → Preferences → File → VST Settings*. The paths must include
   `C:\Program Files\Common Files\VST3` (the installer puts it there). Click **Scan**.
2. **Vocal:** in the vocal track's *FX Rack* (in the Inspector or the track header) right-click
   → *Insert Audio FX → VST3 → silenTone → VOCALIZER*.
3. **Beat on one track:** insert VOCALIZER into the beat track's FX Rack the same way.
   **Beat on several tracks:** in the *Bus* pane (right-click → *Insert Stereo Bus*) create a bus "Beat",
   set the **Output** of every beat track to it and insert VOCALIZER into the bus's FX Rack. Send the bus to the Master.
4. In the beat's VOCALIZER window click **Use as Link (beat track)**. If the track name doesn't come
   through, type one (e.g. "Beat").
5. In the vocal's VOCALIZER: **Mix fit** module → **Source** → pick "Beat". Press play.

Cakewalk runs all plugins in one process, so the two VOCALIZERs always find each other. If you
freeze the vocal or the beat, the plugin on the frozen track stops running and the Link disconnects – freeze last.

### The band graph

The graph shows the bands on a frequency axis (20 Hz – 20 kHz). Each band shows the **GR** in orange
– how many dB the beat is turned down there right now (number at the bottom) – and the vocal's level
in purple. **GR max** above is the largest.

- **Limit:** the orange line with a handle. Drag inside a band up/down – the lower, the more the
  band may duck (0–12 dB). The value is under the GR ("Limit 3.0"). A band never ducks more.
- **Band edges:** drag the purple vertical lines between bands left/right.
- **ON / OFF** above a band switches it.
- **M (mute)** and **S (solo)** at the bottom of a band: listen to the beat band by band. **S** plays only
  the soloed bands (green), **M** mutes a band (amber). You hear exactly how the beat ducks in that band
  and can set Limit and Threshold to match. Solo wins over Mute. For listening only – switch both off
  when you're done. Adding or removing a band clears M/S.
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
you what it aims for. The corrective EQ stays as the analysis set it (straightening the voice); the
preset sets the **Tone EQ** (colour) plus saturation, delay, reverb and stereo. Choosing a preset
**overwrites the modules, including your edits** (not the added effects or Mix fit). Character is
added on top of the preset too.

| Preset | Goal | Tone EQ curve |
|---|---|---|
| **None (style only)** | No preset – the analysis and the Style decide. | from the style |
| **Warm vocal** | Thick, soft and close. | Low shelf 220 Hz +2.5 · Bell 1 kHz +1.5 · Bell 3.5 kHz −1.5 · High shelf 8 kHz −2 |
| **Airy vocal** | Open and breathy. | Low cut 110 Hz · 300 Hz −1.5 · 5 kHz +1 · High shelf 10 kHz +4 · 14 kHz +2 |
| **Dreamy vocal** | Floating and wide. | Low cut 140 Hz · 350 Hz −2 · 3 kHz −1.5 · High shelf 9 kHz +3 · High cut 16 kHz |
| **Upfront vocal** | In your face. | 250 Hz −2 · 1.2 kHz +1.5 · 3 kHz +3 · High shelf 10 kHz +1.5 |
| **Intimate vocal** | Close and personal, like a whisper in the ear. | Low shelf 180 Hz +1.5 · 2.5 kHz −1 · 5 kHz +1.5 · High shelf 12 kHz +1 |
| **Big pop vocal** | Polished radio pop. | Low cut 100 Hz · 300 Hz −1.5 · 1.5 kHz +0.8 · 4 kHz +2 · High shelf 10 kHz +3.5 |
| **Dark & moody** | Dark and emotional. | Low shelf 200 Hz +2 · 800 Hz +1 · 3 kHz −2 · High shelf 6 kHz −3 · High cut 12 kHz |
| **Radio / Lo-fi** | Old radio or phone. | Low cut 400 Hz · 800 Hz −2 · 1.5 kHz +5 · High cut 3.5 kHz |

Why these frequencies: **100–300 Hz** is the body of the voice, **200–500 Hz** mud, **800 Hz – 1.5 kHz**
nasal and "telephone", **3–5 kHz** presence and intelligibility, **10–15 kHz** air. Warm adds body and
1 kHz and softens the highs, Airy cleans the lows and opens the air, Upfront pushes presence, Dark
pulls the highs down and Radio keeps only the telephone band 400 Hz – 3.5 kHz with a bump around 1.5 kHz.

![Preset](images/preset-en.png)

### Style

The style sets the target sound – how a vocal is professionally mixed in that genre.

| Style | Tone EQ | Compressor | Low cut | Reverb | Saturation, delay, stereo |
|---|---|---|---|---|---|
| **Pop** | 1 kHz +0.8, 4.5 kHz +1.5, 9 kHz shelf +2.5; **dynamically** pulls down boom below 250 Hz (up to −4 dB) and harshness around 7 kHz (up to −3 dB) | ~4 : 1, ~10 ms attack, ~125 ms release, up to ~6 dB GR | ~100 Hz (against plosives) | 25 ms pre-delay, 400 Hz low cut, 9 kHz high cut | Tube, 1/8 D delay, wider, doubled |
| **R&B** | warmth 200 Hz +1, 3 kHz −0.8, air 11 kHz +2 | gentle, up to ~5 dB GR | 70 Hz (body kept) | 30 ms pre-delay, 8.5 kHz high cut (darker tail) | Tube, 1/4 delay, widest |
| **Hip-hop** | weight 150 Hz +1, 350 Hz −1, bite 3.5 kHz +2, air | strong and fast, up to ~8 dB GR | 70 Hz (low-end power) | 15 ms pre-delay, little reverb | Overdrive, short 1/8 delay, narrow, dry |
| **Rock** | mids 1 kHz +1.5 and 2.5 kHz +2, highs 8 kHz +1.5 | strongest, up to ~9 dB GR | 110 Hz | 20 ms pre-delay | Overdrive (more), 1/8 D delay |
| **Acoustic** | body 200 Hz +1, air 10 kHz +1.5 | gentlest, up to ~4 dB GR | 60 Hz | 20 ms pre-delay, natural space | Tube (light), 1/4 delay |

GR is also adjusted to the dynamics of your singing (more dynamics = a little more). The low cut never
reaches the lowest notes of your voice. The corrective EQ is the same for every style (straightening the
voice); the style sets the colour in Tone EQ when no preset is selected. The values follow the methods of
professional mix engineers (Sound On Sound, iZotope, Universal Audio and others): pop vocal ~4 : 1 with 3–6 dB GR,
high-pass around 100 Hz, "boost the top and keep it in check" (dynamically), a plate with 20–30 ms pre-delay;
rap dry and upfront; R&B gentle and warm.

### Auto amount

0–100 % (default 80 %): how strongly the chain follows the analysis and the style. 0 % = neutral,
100 % = full corrections and the style's full effects. Gain and Gate are always applied in full.

### Character

| Character | Effect |
|---|---|
| Natural | Less saturation, air and effects. |
| Warm | More saturation, darker top. |
| Bright | More presence and air (in Tone EQ). |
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
- Want to hear what Mix fit does to the beat? Press **S** on one band and toggle the Mix fit switch.
- Change the colour in **Tone EQ**, not in the corrective EQ – that one keeps the voice flat, even when you switch presets.
- Vocal jumps in level? Raise **Amount**; if the compressor turns down too much, lower **GR**.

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
| Compressor turns down too much | Lower **GR** (the reduction limit) or **Amount**. |
| EQ sounds too "flattened" | Lower the corrective EQ's **Mix** or **Auto amount**; Tone EQ stays. |
| Beat on the Link is quiet / only part of it plays | Are **M** or **S** on in a Mix fit band? Switch them off. |

## 12. Technical details

- VST3, 64-bit; Mac universal (arm64 + x86_64), Windows x64.
- Mono or stereo in, stereo out.
- Latency: a few samples (saturation oversampling), 0 in Link mode; compensated by the DAW.
- EQ and Tone EQ: up to 8 bands (Bell, shelves, 24 dB/oct cuts); the analysis measures the long-term
  spectrum of the sung parts at 1/12 oct, target = half a professional vocal curve + half the voice's
  own trend; dynamic bands use an in-band detector, 2 : 1, 8 ms attack, 120 ms release.
- Compressor: Leveler (300 ms RMS, max. ±9 dB, adapts only while singing) → compressor → Ceiling
  (limiter at the end of the chain, instant attack, 80 ms release).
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
