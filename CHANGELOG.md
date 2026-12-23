# Changelog

## 1.7.2 – 2026-12-23

- **Styly podle researche žánrů / Styles from genre research:** každý styl má vlastní strop komprese (GR),
  pre-delay a EQ reverbu, low cut a křivku Tone EQ. **Pop:** ~4 : 1, náběh ~10 ms, GR do ~6 dB, high-pass
  ~100 Hz, jas (1 kHz, 4,5 kHz, shelf 9 kHz) a **dynamická** pásma, která stáhnou boom pod 250 Hz a ostrost
  kolem 7 kHz jen když vyskočí; plate s pre-delay 25 ms a low cutem 400 Hz. Hip-hop suchý a dopředu,
  R&B jemný a teplý, Rock se středy dopředu. Preset Big pop má stejné dynamické hlídání výšek.
  Every style has its own GR limit, pre-delay, reverb EQ, low cut and Tone EQ; Pop gets dynamic control
  of boom and harshness so its bright boosts stay clean.

## 1.7.1 – 2026-12-23

- **Výraznější EQ / Bolder EQ:** korekční EQ míří víc k profesionální vokální křivce (70 % místo 50 %),
  pásma smí ubrat až 15 dB a přidat až 6 dB; Tone EQ presetů je o 40 % výraznější.
  The corrective EQ follows the pro vocal curve more closely (cuts up to 15 dB, boosts up to 6 dB); preset Tone EQ is 40 % bolder.
- **Výraznější Saturation / Bolder saturation:** analýza a presety dávají víc Drive a Mix.
- **Compressor jen se třemi ovladači / Compressor with three controls:** Amount, Speed a nový **GR**
  (nejvíc, o kolik smí vokál ztlumit). Makeup, Leveler a Ceiling běží automaticky na pozadí.
  Amount, Speed and a new **GR** limit; makeup, leveler and ceiling now run automatically.
- **Návod pro Cakewalk / Cakewalk guide:** zapojení Mix fit Linku v příručce. / How to set up the Mix fit Link.

## 1.7.0 – 2026-12-22

### Novinky / New
- **Korekční EQ až s 8 pásmy / Corrective EQ with up to 8 bands:** analýza změří dlouhodobé spektrum
  zpěvu, porovná ho s profesionální vokální křivkou a nedokonalosti narovná (cíl: flat). Pásma jde
  přidávat dvojklikem, mazat, měnit typ (Bell, Low/High shelf, Low/High cut).
  The analysis compares the long-term spectrum with a pro vocal curve and straightens it; add bands
  by double-click, remove them, change their type.
- **Dynamické pásmo / Dynamic band:** přepínač Dynamic u každého pásma, Range (o kolik dB nahoru/dolů)
  a Threshold, Q dál nastavitelné; graf ukazuje, o kolik se pásmo právě hýbe. Analýza sama udělá
  dynamické pásmo z rezonance, která vyskakuje jen někdy.
  Per-band Dynamic switch with Range (dB up/down) and Threshold, Q still adjustable; the graph shows the live movement.
- **Tone EQ** těsně před Delayem – barva podle presetu; každý preset má vlastní křivku (Warm: tělo
  a 1 kHz, Airy: vzduch, Dark: tlumené výšky, Radio: telefonní pásmo, …).
  A second EQ right before the Delay with a distinct curve for every preset.
- **Compressor: Leveler a Ceiling / Leveler and Ceiling:** Leveler pomalu dorovná hlasitost frází,
  Ceiling je strop na konci řetězce, přes který vokál nepřejde.
  The Leveler evens out phrases, the Ceiling holds the vocal's maximum at the end of the chain.
- **Mix fit M / S:** mute a solo u každého pásma beatu – slyšíte, jak beat uhýbá.
  Mute and solo per beat band to hear the ducking.
- **Gate z analýzy** leží mezi šumem pozadí a nejtišším zpěvem. / The analysed gate sits between the
  background noise and the quietest singing.
- **„by silenTone.“** pod logem; v DAW pod vydavatelem silenTone. / "by silenTone." under the logo.
- **UPDATE ukazuje „Co je nového“** a stáhne instalátor pro váš systém (Mac: instalátor sám odstraní
  karanténu). / UPDATE shows what's new and downloads the installer for your OS.

### Změny / Changes
- Pevná pásma EQ Mud / Presence / Air nahradila volná pásma; projekty z 1.6 se převedou samy.
  The fixed Mud / Presence / Air bands became free bands; 1.6 projects are converted automatically.
- Výchozí řetězec: … Saturation → Tone EQ → Delay → Reverb → Stereo – **Stereo je poslední, těsně před Mix fit**
  (i u projektů z 1.6 s původním pořadím); nové efekty se přidávají před Stereo.
  Default chain: … Tone EQ → Delay → Reverb → Stereo – Stereo last, right before Mix fit (also for 1.6 projects); new effects go before Stereo.

## 1.6.0 – 2026-12-20

### Novinky / New
- **Instalátory na jeden dvojklik / One-click installers:** `VOCALIZER-<verze>-macOS-Installer.pkg`
  (průvodce macOS, plugin do `/Library/Audio/Plug-Ins/VST3`, starou kopii v uživatelské složce smaže)
  a `VOCALIZER-<verze>-Windows-Setup.exe` (průvodce CZ/EN, odinstalace v Nastavení → Aplikace).
  macOS Installer package and a Windows setup wizard (CZ/EN, with uninstaller).
- **UPDATE stáhne instalátor a rovnou ho otevře.** / UPDATE downloads the installer and opens it.
- GitHub instalátory při každém vydání sám nainstaluje a ověří (Windows i odinstaluje).
  CI installs and checks both installers on every release.

## 1.5.0 – 2026-12-20

### Novinky / New
- **Pásma Mix fit jdou přidávat a mazat / Add and remove Mix fit bands:** 1–8 pásem, která dělí celé
  spektrum beatu (výhybky Linkwitz-Riley s plochým součtem). **1 pásmo = ducking celého beatu.**
  Hranice pásem se táhnou myší, **+ Pásmo** rozdělí nejširší pásmo, **×** pásmo smaže.
  1–8 bands that split the whole spectrum (flat-sum LR4 crossovers); 1 band = the whole beat ducks;
  drag the edges, + Band splits the widest, × removes one.
- **Limit (max. GR) u každého pásma / Limit (max. GR) per band:** táhne se v grafu nahoru/dolů.
  Drag it up/down in the graph.
- Auto-ladění navrhne i rozdělení pásem a Limity. / Auto-tune also lays out the bands and their Limits.

### Změny / Changes
- Zrušeno: Range a přepínač Sidechain/Frequency (nahrazeno Limitem pásem a 1 pásmem).
  Removed: Range and the Sidechain/Frequency switch (replaced by per-band Limits and 1 band).
- Na dlaždici Mix fit je teď Threshold. / The Mix fit tile now shows Threshold.
- Preset nemění nastavení Mix fit. / Presets don't touch Mix fit.

## 1.4.0 – 2026-12-19

### Novinky / New
- **Presety s cílem / Goal presets:** Warm, Airy, Dreamy, Upfront, Intimate, Big pop, Dark & moody,
  Radio / Lo-fi. Pod výběrem je popsaný cíl; preset se přizpůsobí analýze hlasu.
  Each preset states its goal and adapts to the voice via the analysis.
- **Mix fit jako multibandový kompresor / Mix fit as a multiband compressor:** Threshold, Ratio,
  Attack, Release a Range místo Depth/Speed/Focus/Sensitivity; 10 pásem (nově i 50 a 100 Hz),
  každé jde vypnout kliknutím; GR u každého pásma a GR max.
  Threshold, Ratio, Attack, Release and Range; 10 switchable bands (now incl. 50/100 Hz); GR per band.
- **Auto-ladění Mix fit / Mix fit auto-tune:** po výběru beatu si plugin sám ~8 s poslechne vokál
  i beat a nastaví pásma, Range, Ratio a Release (podle tempa); tlačítko pro opakování.
  After a beat is linked, the plugin listens for ~8 s and sets bands, Range, Ratio and Release.

### Změny / Changes
- Ducking už nesčítá překrývající se pásma: 3 dB Range znamená max. 3 dB i přes několik sousedních
  pásem (dřív se mohlo nasčítat ~6 dB). / Overlapping bands no longer add up beyond Range.
- Bas a sub se ve výchozím stavu neduckují. / Bass and sub are not ducked by default.
- Výchozí Range 3 dB (styly 2,5–3,5 dB). / Default Range 3 dB.
- Starší projekty: nastavení Speed/Focus/Sensitivity se nahradí novými výchozími hodnotami.
  / Old projects: Speed/Focus/Sensitivity are replaced by the new defaults.

## 1.3.0 – 2026-12-19

### Novinky / New
- **Přidávání efektů / Add effects:** tlačítko **+ Přidat efekt** – další EQ, Gate, Compressor, De-esser,
  Saturation, Delay nebo Reverb, až 8 najednou, stejné typy i vícekrát, každý s vlastním nastavením.
  Pravé tlačítko na dlaždici: Duplikovat (i vestavěné moduly), Posunout, Odebrat.
  **+ Add effect** button – up to 8 extra effects of any type, duplicates allowed, each with its own
  settings. Right-click a tile to duplicate (built-in modules too), move or remove.
- **Pohyblivé dlaždice / Movable tiles:** pořadí řetězce měníte přetažením dlaždic.
  Drag the tiles to change the processing order.
- **Q v EQ / EQ Q:** **Alt/Option + tažení** bodu (nebo kolečko myši) mění šířku pásma; nové parametry
  Q pro všechny body EQ i EQ reverbu, frekvence Air shelfu je volná.
  Alt/Option + drag (or the mouse wheel) changes a point's Q; new Q parameters for every EQ and reverb
  EQ point; the Air shelf frequency can move.

### Změny / Changes
- **EQ bez limitu / No EQ limit:** gain pásem −36 až +36 dB (dřív −6…+9 apod.), graf si stupnici
  roztáhne sám (±18 až ±42 dB), tažení funguje i za okraj grafu. Band gains ±36 dB, auto-scaling graph.
- **Plynulý Mix fit / Smooth Mix fit:** ducking beatu už neskáče – delší sledování vokálu, držení přes
  mezery mezi slabikami, pásma zjemněná se sousedy, dvoustupňové vyhlazení a omezení rychlosti změny.
  Ducking no longer jumps: longer vocal tracking, hold through syllable gaps, neighbouring bands
  blended, two-stage smoothing and a rate limit. Never more than Depth.
- Delay a Reverb jsou teď v řetězci za sebou (Reverb dostává i ozvěny). / Delay and Reverb now run in series.
- Při tažení bodu EQ se ukazuje frekvence, gain a Q. / Dragging an EQ point shows frequency, gain and Q.

## 1.2.0 – 2026-12-19

### Novinky / New
- **Automatické aktualizace (jako GUNMAN):** jednou za spuštění DAW plugin zkontroluje GitHub Releases;
  při novější verzi ukáže v hlavičce tlačítko **UPDATE**, které stáhne zip pro váš systém do Stažených souborů.
  **Automatic updates:** once per DAW session the plugin checks GitHub Releases and shows an **UPDATE**
  button that downloads the zip for your system to Downloads.
- **Instalátory v zipu / Installers in the zip:** Mac `install_mac.command` (odstraní i karanténu / also
  removes the quarantine), Windows `Install-VOCALIZER.bat`; v zipu je i INSTALL.txt a příručky.

## 1.1.0 – 2026-12-18

### Novinky / New
- **Mix fit:** VOCALIZER na stopě s beatem se přepne do režimu Link a uhýbá vokálu – frekvenčně
  (jen kolidující pásma) nebo jako sidechain (celý beat). Výběr stopy v poli Source, živý graf.
  **Mix fit:** a VOCALIZER on the beat track switches to Link mode and ducks for the vocal –
  per frequency band or as a whole (sidechain). Pick the track under Source; live graph.
- **Styl / Style:** Pop, R&B, Hip-hop, Rock, Acoustic – automatika nastaví vše podle cílového zvuku
  žánru (EQ vůči měření hlasu, komprese, saturace, efekty, stereo). / The automatic setup aims at the
  genre's target sound.
- **Živé spektrum v EQ / Live spectrum in the EQ:** před/po EQ, oranžově ubráno, modře přidáno, štítky.
- **Body v grafu EQ jdou tahat myší / EQ graph points can be dragged** (frekvence i úroveň, dvojklik = reset).
- **EQ Mix** na dlaždici EQ – jak silně se celý EQ uplatní. / On the EQ tile – how strongly the whole EQ applies.
- **Saturace / Saturation:** volba typu **Tube** nebo **Overdrive**. / Choice of Tube or Overdrive.
- **EQ reverbu / Reverb EQ:** Low cut, High cut, Mid + Mid freq, s grafem a tahatelnými body.

### Změny / Changes
- Srovnané rozložení: dlaždice, ovladače a panely na jedné mřížce. / Aligned layout on one grid.
- Ducking u Delaye bez znaménka; velké knoby lépe vidět. / Delay Ducking without sign; clearer big knobs.
- Windows build překládá zdrojáky jako UTF-8 (správná čeština). / Windows build compiles sources as UTF-8.

## 1.0.1 – 2026-12-18

- Výrobce pluginu je teď silenTone (v DAW je vedle GUNMAN a MELODIZER). ID pluginu se nezměnilo, staré projekty fungují.
  Vendor is now silenTone; plugin ID unchanged, existing projects keep working.

## 1.0.0 – 2026-12-18

První vydání / First release.

### Funkce / Features
- Automatická analýza 30 s samotného vokálu (úroveň, šum, dynamika, zahuhlání, sykavky, nejnižší frekvence)
  a automatické nastavení celého řetězce.
  Automatic 30 s solo-vocal analysis and automatic setup of the whole chain.
- Řetězec / Chain: Input (gain staging + gate) → EQ → De-esser → Compressor → Saturation (2× oversampling)
  → Stereo → Delay (tempo sync, ping-pong, ducking) a Reverb jako paralelní sendy / as parallel sends.
- Auto amount a Character (Natural / Warm / Bright / Airy); ručně upravené moduly zůstávají beze změny.
- Režimy Simple / Advanced, nápověda ke každému modulu, rozhraní CZ / EN.
- Měření v dBFS nebo LUFS (ITU-R BS.1770 / EBU R128).
- Zvětšovatelné okno (60–150 %), ovládání Output, bypass.
- Stav (parametry, analýza, jazyk, jednotky) se ukládá s projektem.

### Opraveno před vydáním / Fixed before release
- Zpožďovací linka (delay, pre-delay, doubler) mohla kvůli zaokrouhlení číst za koncem bufferu,
  což občas způsobilo rozkmitání výstupu. / The delay line could read past the end of its buffer
  due to floating-point rounding, which occasionally made the output blow up.
