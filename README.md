# VOCALIZER

**Vokální řetězec, který se nastaví sám.** VST3 plugin pro Mac a Windows: poslechne 30 sekund
samotného vokálu, změří hlas a nastaví gain staging, gate, korekční EQ, de-esser, kompresor,
saturaci, stereo, Tone EQ, delay a reverb. Cíl: **profesionální vokál** – flat spektrum a stálá hlasitost. Pak si všechno doladíte – třemi posuvníky, nebo do detailu.

*A vocal chain that sets itself up. VST3 for Mac and Windows – listens to 30 s of solo vocals and
configures the whole chain. [English manual →](docs/MANUAL_EN.md)*

![VOCALIZER](docs/images/main-cs.png)

## Stažení a instalace

Hotové soubory jsou na stránce **[Releases](../../releases)**. Zavřete DAW a spusťte instalátor dvojklikem:

| Systém | Soubor |
|---|---|
| macOS 10.13+ (Apple Silicon i Intel) | `VOCALIZER-<verze>-macOS-Installer.pkg` |
| Windows 10 / 11 (64bit) | `VOCALIZER-<verze>-Windows-Setup.exe` |

Instalátory zatím nejsou podepsané u Applu / Microsoftu: macOS je poprvé povolí v *Nastavení systému →
Soukromí a zabezpečení → Přesto otevřít*, Windows v *Další informace → Přesto spustit*
([podrobně v příručce](docs/MANUAL_CS.md#2-instalace)). Na Releases je i zip pro ruční instalaci.

Pak v DAW spusťte nové prohledání pluginů.

**Aktualizace:** od verze 1.2 plugin sám zjistí novou verzi a ukáže v hlavičce tlačítko **UPDATE**,
které stáhne instalátor pro váš systém a otevře ho; instalátor dá plugin, kam patří (na Macu sám
odstraní karanténu) – nic dalšího řešit nemusíte. *UPDATE downloads the installer for your OS and opens it;
it installs everything where it belongs (and clears the macOS quarantine flag).*

## Funkce

- **Automatická analýza 30 s vokálu** – úroveň, šum (gate bez šumu z pozadí), spektrum (flat EQ), dynamika, sykavky, nejnižší frekvence hlasu.
- **Řetězec:** Input (gain staging + gate) → EQ → De-esser → Compressor → Saturation → Tone EQ → Delay → Reverb → Stereo –
  **pořadí měníte přetažením dlaždic**, tlačítkem **+ Přidat efekt** přidáte další EQ, Gate, Compressor, De-esser,
  Saturation, Delay nebo Reverb (až 8, i stejné typy vícekrát, každý s vlastním nastavením).
- **Auto amount a Character** (Natural / Warm / Bright / Airy) – jedním ovladačem změníte celý mix; ruční úpravy zůstanou.
- **Simple / Advanced** – 1–3 posuvníky na modul, nebo všechny parametry.
- **Nápověda** ke každému modulu – co dělá a kdy na něj sáhnout.
- **Styl** (Pop, R&B, Hip-hop, Rock, Acoustic) – automatika míří na profesionální zvuk žánru.
- **Presety s cílem** – Warm, Airy, Dreamy, Upfront, Intimate, Big pop, Dark & moody, Radio / Lo-fi; přizpůsobí se analýze hlasu.
- **Mix fit** – beat plynule uhne vokálu jen tam, kde se s ním tluče (druhý VOCALIZER na beatu v režimu Link):
  1–8 pásem (přidávání, mazání, posouvání hranic; 1 pásmo = celý beat), Threshold, Ratio, Attack, Release,
  u každého pásma Limit (max. GR), zapnutí/vypnutí a živé GR;
  **auto-ladění** si samo poslechne vokál i beat a nastaví ho.
- **Korekční EQ až s 8 pásmy** – analýza najde nedokonalosti spektra a narovná je; pásma jde přidávat
  (dvojklik), mazat, měnit typ (Bell, shelfy, Low/High cut) a přepnout na **Dynamic** s nastavitelným
  Range (o kolik dB nahoru/dolů) a Threshold; graf ukazuje, o kolik se pásmo právě hýbe.
- **Tone EQ** těsně před Delayem – barva podle presetu (Warm boostne tělo a 1 kHz, Airy vzduch nad 10 kHz, …).
- **Compressor jen se třemi ovladači** – Amount, Speed a GR (strop ztlumení); vyrovnání frází a strop špiček běží automaticky.
- **Mix fit M / S** – mute a solo u každého pásma beatu: slyšíte, jak beat uhýbá.
- **Živé spektrum v EQ** – před a po EQ, oranžově co EQ ubral, modře co přidal; body v grafu jdou tahat,
  **Alt/Option + tažení mění Q**, gain pásem až ±36 dB.
- **Saturace Tube / Overdrive**, **EQ reverbu** s grafem.
- **CZ / EN** rozhraní, **dBFS / LUFS** měření (EBU R128), zvětšovatelné okno.

## Dokumentace

- 📖 [Uživatelská příručka (čeština)](docs/MANUAL_CS.md)
- 📖 [User manual (English)](docs/MANUAL_EN.md)
- 📝 [Changelog](CHANGELOG.md)

| Analýza | Mix fit | Reverb EQ |
|---|---|---|
| ![](docs/images/analysis-cs.png) | ![](docs/images/mixfit-cs.png) | ![](docs/images/reverb-cs.png) |
| **Link (beat)** | **Nápověda + LUFS** | **Advanced** |
| ![](docs/images/link-cs.png) | ![](docs/images/help-lufs-cs.png) | ![](docs/images/advanced-en.png) |

## Sestavení ze zdrojového kódu

Každý push do `main` sestaví plugin pro Mac i Windows automaticky (záložka **Actions**).
Vydání nové verze: zvyšte `VERSION` v `CMakeLists.txt`, přidejte `docs/release-notes/v<verze>.md`
a pushněte do `main` – po úspěšném sestavení GitHub sám vytvoří Release `v<verze>` se zipy pro oba systémy.

Ručně (CMake 3.22+, na Macu Xcode, na Windows Visual Studio 2022 s C++):

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target VOCALIZER_VST3
```

JUCE se stáhne automaticky. Výsledek: `build/VOCALIZER_artefacts/Release/VST3/VOCALIZER.vst3`.

Offline testy (Linux, potřebují displej – např. `xvfb-run`):

```
cmake -B build -DVOCALIZER_TESTS=ON && cmake --build build --target VocalizerTests
xvfb-run build/VocalizerTests_artefacts/Release/VocalizerTests out/
```

### Struktura

| Soubor | Obsah |
|---|---|
| `Source/DSP.h` | Zpracování zvuku – všechny moduly, LUFS měřák, Mix fit |
| `Source/Link.h` | Propojení vokálu a beatu pro Mix fit (sdílené v rámci procesu DAW) |
| `Source/Analyzer.cpp` | Analýza 30s úryvku a návrh nastavení |
| `Source/Params.cpp` | Parametry a všechny texty CZ / EN |
| `Source/PluginProcessor.cpp` | Plugin: zpracování, analýza, auto nastavení, ukládání stavu |
| `Source/PluginEditor.cpp` | Uživatelské rozhraní |
| `test/TestMain.cpp` | Offline testy a snímky UI |

## Licence

Plugin je postavený na [JUCE 8](https://juce.com), který je k dispozici pod licencí AGPLv3 nebo pod
licencí JUCE (včetně bezplatné varianty pro menší projekty). Před veřejným šířením nebo prodejem
zkontrolujte podmínky na [juce.com/get-juce](https://juce.com/get-juce).
