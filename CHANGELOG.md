# Changelog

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
