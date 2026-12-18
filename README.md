# VOCALIZER – vokální řetězec (VST3)

Plugin pro zpracování vokálů: poslechne 30 s samotného vokálu, změří hlas a sám nastaví
Input (gain staging + gate) → EQ → De-esser → Kompresor → Saturace → Stereo → Delay → Reverb.
Všechno jde doladit ručně, UI má režim Simple/Advanced, nápovědu a přepínač CZ/EN.

Verze 0.1 – fáze 1. Mix fit (sidechain / frequency ducking + VOCALIZER Link) přijde ve fázi 2.

## Nejjednodušší cesta: nechat to sestavit GitHub

1. Založte si na GitHubu nový (klidně soukromý) repozitář a nahrajte do něj obsah této složky
   (včetně skryté složky `.github`).
2. Na GitHubu otevřete záložku **Actions** – sestavení pro macOS i Windows se spustí samo (~10 min).
3. Po doběhnutí si dole u běhu stáhněte **VOCALIZER-VST3-macOS** a **VOCALIZER-VST3-Windows**.

## Sestavení na vlastním počítači

Potřebujete CMake 3.22+ a:
- **Mac:** Xcode (z App Store) + Command Line Tools
- **Windows:** Visual Studio 2022 Community s „Desktop development with C++“

V terminálu ve složce projektu:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target VOCALIZER_VST3
```

JUCE se stáhne automaticky. Hotový plugin je v `build/VOCALIZER_artefacts/Release/VST3/VOCALIZER.vst3`.

## Instalace

- **Mac:** zkopírujte `VOCALIZER.vst3` do `~/Library/Audio/Plug-Ins/VST3/`.
  Plugin není podepsaný certifikátem Apple, proto ho poprvé odblokujte v Terminálu:
  `xattr -cr ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3`
- **Windows:** zkopírujte celou složku `VOCALIZER.vst3` do `C:\Program Files\Common Files\VST3\`.

Pak v Abletonu (Options → Plug-ins → Rescan) nebo FL Studiu (Options → Manage plugins → Find plugins)
znovu prohledejte pluginy.

## Jak se používá

1. Vložte VOCALIZER na vokální stopu, dejte ji na solo a pusťte přehrávání.
2. Plugin poslouchá 30 s zpěvu (ticho nepočítá) a pak sám nastaví celý řetězec.
   Můžete taky dát „Stop a analyzovat“ dřív (po 3 s), nebo analýzu přeskočit.
3. Dolaďte: každý modul má na dlaždici hlavní knob, v detailu 2–3 posuvníky,
   v režimu Advanced všechny parametry. Žlutá tečka = upraveno ručně, „Vrátit na auto“ to vrátí.
4. **Síla autonastavení** a **Charakter** (Přirozený / Teplý / Jasný / Vzdušný) přepočítají všechny
   moduly, které jste ručně neupravovali.

## Struktura

- `Source/DSP.h` – zpracování zvuku (všechny moduly)
- `Source/Analyzer.cpp` – analýza 30s úryvku
- `Source/Params.cpp` – parametry a všechny texty CZ/EN
- `Source/PluginEditor.cpp` – UI
- `test/TestMain.cpp` – offline testy (`cmake -B build -DVOCALIZER_TESTS=ON`)

## Licence JUCE

JUCE 8 je zdarma pod licencí AGPLv3, nebo s bezplatnou licencí „JUCE Starter“ pro osobní použití
a firmy s obratem do 50 000 USD. Pokud budete plugin prodávat, zkontrolujte podmínky na juce.com.
