# VOCALIZER 1.0 – Uživatelská příručka

VOCALIZER je VST3 plugin pro zpracování vokálů. Poslechne si 30 sekund samotného zpěvu,
změří hlas a sám nastaví celý řetězec efektů: gain staging, gate, EQ, de-esser, kompresor,
saturaci, stereo, delay a reverb. Všechno pak můžete doladit – jednoduše třemi posuvníky,
nebo do detailu v režimu Advanced.

![VOCALIZER – hlavní okno](images/main-cs.png)

## Obsah

1. [Systémové požadavky](#1-systémové-požadavky)
2. [Instalace](#2-instalace)
3. [Rychlý start](#3-rychlý-start)
4. [Analýza vokálu](#4-analýza-vokálu)
5. [Ovládání a obrazovka](#5-ovládání-a-obrazovka)
6. [Moduly a parametry](#6-moduly-a-parametry)
7. [Auto mix: Auto amount a Character](#7-auto-mix-auto-amount-a-character)
8. [Měření: dBFS a LUFS](#8-měření-dbfs-a-lufs)
9. [Tipy pro práci](#9-tipy-pro-práci)
10. [Řešení problémů](#10-řešení-problémů)
11. [Technické informace](#11-technické-informace)

---

## 1. Systémové požadavky

| | Mac | Windows |
|---|---|---|
| Systém | macOS 10.13 nebo novější | Windows 10 / 11, 64bit |
| Procesor | Apple Silicon i Intel (univerzální binárka) | x64 |
| Formát | VST3 | VST3 |
| DAW | Ableton Live, FL Studio, Reaper, Cubase, Studio One, Bitwig… (jakýkoli hostitel VST3) | |

Plugin pracuje s mono i stereo stopou, výstup je vždy stereo. Podporované vzorkovací
frekvence: 44,1 kHz a výš (testováno 44,1 / 48 / 96 kHz).

## 2. Instalace

Stáhněte si zip pro svůj systém ze stránky **Releases** v repozitáři.

### Mac

1. Rozbalte `VOCALIZER-1.0.1-macOS-VST3.zip`.
2. Složku `VOCALIZER.vst3` zkopírujte do `~/Library/Audio/Plug-Ins/VST3/`
   (ve Finderu: Přejít → Přejít na složku… → vložte cestu).
3. Plugin není podepsaný certifikátem Apple. Poprvé ho proto odblokujte v Terminálu:

   ```
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3
   ```

### Windows

1. Rozbalte `VOCALIZER-1.0.1-Windows-VST3.zip`.
2. Celou složku `VOCALIZER.vst3` zkopírujte do `C:\Program Files\Common Files\VST3\`.

### Načtení v DAW

- **Ableton Live:** Settings → Plug-Ins → zapnout *Use VST3 Plug-In System Folders* → **Rescan**.
- **FL Studio:** Options → Manage plugins → **Find installed plugins** → VOCALIZER označte hvězdičkou (oblíbené).
- **Ostatní DAW:** spusťte nové prohledání pluginů.

## 3. Rychlý start

1. Vložte VOCALIZER jako **první efekt** na vokální stopu.
2. Dejte stopu na **solo** a spusťte přehrávání. Plugin poslouchá a ukazuje průběh 00:00 / 00:30.
3. Po 30 sekundách zpěvu se vše nastaví samo a otevře se hlavní okno.
4. Poslechněte si výsledek. Když chcete něco změnit:
   - **Auto amount** zeslabí nebo zesílí celé automatické nastavení,
   - **Character** změní barvu (Natural / Warm / Bright / Airy),
   - nebo klikněte na modul a dolaďte jeho posuvníky.

> Tip: nevíte, co modul dělá? Klikněte na **Nápověda / Help** vpravo nahoře.

## 4. Analýza vokálu

![Analýza](images/analysis-cs.png)

Analýza se spustí sama při prvním otevření pluginu. Znovu ji spustíte tlačítkem
**Znovu analyzovat (30 s)** v pravém panelu.

- Počítá se jen čas, kdy hraje zvuk (nad −80 dBFS). Když DAW stojí, odpočet se zastaví.
- **Stop a analyzovat** – ukončí poslech dřív (nejdřív po 3 s), hodí se pro krátké nahrávky.
- **Znovu** – smaže dosavadní záznam a začne poslouchat od začátku.
- **Přeskočit – výchozí nastavení** – analýzu vynechá a nastaví neutrální řetězec. Analýzu můžete udělat kdykoli později.

### Co analýza měří

| Měření | K čemu se použije |
|---|---|
| Úroveň vokálu (RMS zpívaných částí, integrovaná hlasitost v LUFS) | **Gain** – dorovná vokál na cílových −20 dBFS RMS |
| Noise floor (šum v pauzách) | **Gate** – práh 8 dB nad šumem, nikdy ne výš než −38 dBFS |
| Dynamic range (rozdíl hlasitých a tichých míst) | **Compressor Amount** – čím větší rozsah, tím víc komprese |
| Zahuhlané pásmo (200–500 Hz vůči středům) | **Mud** – útlum až −6 dB na nalezené frekvenci |
| Nejnižší užitečná frekvence hlasu | **Low cut** – 0,75× této frekvence (60–180 Hz) |
| Středy 2–5 kHz a výšky 10–15 kHz | **Presence** (−2 až +5 dB), **Air** (0 až +6 dB) |
| Sykavky (nejostřejších 15 % zpěvu, 4,5–10 kHz) | **De-esser Frequency** a **Amount** |

Delay, reverb, saturace a stereo nejsou z analýzy – nastavují se přes **Auto amount** a **Character**
(kap. 7).

Výsledek analýzy se ukládá s projektem, takže po otevření projektu se už znovu neanalyzuje.

## 5. Ovládání a obrazovka

![Nápověda a LUFS](images/help-lufs-cs.png)

### Hlavička

| Prvek | Funkce |
|---|---|
| **Jednoduchý / Pokročilý** | Simple: u každého modulu 1–3 nejdůležitější posuvníky. Advanced: všechny parametry modulu jako knoby. |
| **dBFS / LUFS** | Jednotky všech měřáků a naměřených úrovní (kap. 8). |
| **IN / OUT** | Měřák vstupu a výstupu pluginu. |
| **EN / CZ** | Jazyk rozhraní. Názvy ovladačů zůstávají v obou jazycích anglicky (jak je ve studiu zvykem). |
| **Nápověda / Help** | Pod každým modulem ukáže krátký popis a vpravo podrobnou nápovědu k vybranému modulu: *Co dělá* a *Kdy na to sáhnout*. |
| **⏻** | Bypass celého pluginu. |

### Dlaždice modulů

Každý modul má dlaždici s **hlavním knobem** (Input má dva: Gain a Gate) a **vypínačem**.
Kliknutím na dlaždici modul vyberete a dole se ukáže jeho detail.

- **Žlutá tečka** u názvu = modul jste ručně upravili a liší se od automatického nastavení.
- **Vrátit na auto** (v detailu modulu) vrátí jeho automatické hodnoty.

### Ovládání knobů a posuvníků

- tažení myší nahoru/dolů (knoby) nebo do stran (posuvníky),
- **dvojklik** vrátí výchozí hodnotu,
- všechny parametry jdou automatizovat v DAW.

### Velikost okna

Okno se zvětšuje a zmenšuje tažením za pravý dolní roh (60–150 %), poměr stran zůstává.

## 6. Moduly a parametry

Pořadí zpracování signálu:

```
Input → EQ → De-esser → Compressor → Saturation → Stereo ─┬─ (suchý signál) ─┬→ Output
                                                          ├→ Delay ──────────┤
                                                          └→ Reverb ─────────┘
```

Delay a reverb běží paralelně jako „sendy“ – suchý vokál zůstává čistý a efekty se k němu přimíchávají.

V tabulkách: **S** = vidět v režimu Simple, **A** = jen v Advanced.

### Input – gain staging a gate

Dorovná vstupní úroveň a v pauzách ztiší šum.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Gain | −24 až +24 dB | 0 dB | S | Zesílení vstupu. Nastaví ho analýza. |
| Gate | −90 až −20 dB (−90 = Off) | Off | S | Práh: pod ním se signál ztlumí o 30 dB. |
| Gate release | 10–500 ms | 80 ms | A | Jak rychle se gate po frázi zavře. |

Gate ztiší šum jen **v pauzách**. Šum pod samotným zpěvem neodstraní (to umí jen spektrální odšumovač).

### EQ

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Low cut | 20–300 Hz | 80 Hz | S | Ořez basů, 24 dB/oktávu. Odstraní dunění a ruchy. |
| Presence | −6 až +9 dB | 0 dB | S | Srozumitelnost hlasu (zvon, Q 0,9). |
| Air | −3 až +9 dB | 0 dB | S | Vzdušnost, high shelf od 10 kHz. |
| Mud | −12 až +6 dB | 0 dB | A | Zahuhlání, zvon Q 1,0. |
| Mud freq | 150–800 Hz | 320 Hz | A | Frekvence pásma Mud. |
| Presence freq | 1,5–6 kHz | 3,2 kHz | A | Frekvence pásma Presence. |

Graf v detailu ukazuje skutečnou křivku EQ. Body: 1 Low cut, 2 Mud, 3 Presence, 4 Air.

### De-esser

Rozdělí signál a ztlumí jen pásmo sykavek, a jen když sykavka zazní.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Amount | 0–100 % | 40 % | S | Síla: práh −12 až −38 dB, max. útlum 2–14 dB. |
| Frequency | 3–12 kHz | 6,5 kHz | S | Kde jsou sykavky. Nastaví ho analýza. |

Pruh **GR** v detailu ukazuje aktuální útlum.

### Compressor

Stereo propojený kompresor s měkkým kolenem (6 dB) a automatickým dorovnáním hlasitosti.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Amount | 0–100 % | 50 % | S | Práh −10 až −32 dB a poměr 1,5:1 až 6:1 dohromady. |
| Speed | 0–100 % | 50 % | S | Pomalý (attack 25 ms / release 300 ms) až rychlý (2 ms / 50 ms). |
| Makeup | −6 až +12 dB | 0 dB | A | Úprava hlasitosti nad automatické dorovnání. |

### Saturation

Teplá „páskovitá“ saturace s dvojnásobným převzorkováním (bez nežádoucího aliasingu).

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Warmth | 0–100 % | 20 % | S | Míra saturace. |
| Mix | 0–100 % | 50 % | S | Poměr saturovaného a čistého signálu. |
| Tone | −10 až +10 | 0 | A | Barva saturace (±6 dB nad 3 kHz). |

### Delay

Ping-pong delay synchronizovaný s tempem projektu. Když zpíváte, ustoupí (ducking).

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Mix | 0–60 % | 10 % | S | Hlasitost ozvěn. |
| Time | 1/16, 1/8, 1/8 D, 1/4, 1/4 D, 1/2 | 1/8 D | S | Délka podle tempa (D = s tečkou). |
| Feedback | 0–90 % | 25 % | A | Počet opakování. |
| Ducking | 0–18 dB | 6 dB | A | O kolik ozvěny ustoupí během zpěvu. |
| Tone | 1–12 kHz | 4 kHz | A | Horní propust ozvěn – nižší = tmavší. |

### Reverb

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Mix | 0–60 % | 12 % | S | Hlasitost dozvuku. |
| Size | 0–100 % | 50 % | S | Velikost prostoru. |
| Pre-delay | 0–100 ms | 25 ms | A | Zpoždění dozvuku – vokál zůstane vepředu. |
| Damping | 0–100 % | 50 % | A | Tlumení výšek v dozvuku. |

Do reverbu jde vokál bez basů pod 220 Hz a s trochou delaye.

### Stereo

Působí na suchý vokál.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Width | 0–200 % | 110 % | S | Šířka stereo obrazu (100 % = beze změny, 0 % = mono). |
| Doubler | 0–100 % | 12 % | S | Jemné zdvojení – vokál zní plněji a šířeji. |
| Mono below | 20–300 Hz | 120 Hz | A | Pod touto frekvencí zůstává vokál v mono. |

### Output

| Parametr | Rozsah | Výchozí | Popis |
|---|---|---|---|
| Output | −12 až +12 dB | 0 dB | Výstupní hlasitost (pravý panel). |

## 7. Auto mix: Auto amount a Character

**Auto amount** (0–100 %, výchozí 80 %) určuje, jak moc se řetězec řídí analýzou:

- 0 % – neutrální nastavení (jemný EQ, střední komprese, minimum efektů),
- 100 % – plné korekce z analýzy a víc delaye, reverbu, saturace a šířky.

Gain a Gate se nastavují vždy naplno – jde o korekci úrovně, ne o „styl“.

**Character** přidá barvu:

| Character | Co udělá |
|---|---|
| Natural | Méně saturace, méně vzduchu a efektů – co nejpřirozenější. |
| Warm | Víc saturace, tmavší výšky, méně Presence. |
| Bright | Víc Presence a Air, jasnější saturace. |
| Airy | Hodně Air, víc reverbu a delaye, širší stereo. |

Změna Auto amount nebo Character **přepočítá jen moduly, které jste neupravovali** (bez žluté tečky).
Vaše ruční úpravy zůstanou.

## 8. Měření: dBFS a LUFS

Přepínač **dBFS / LUFS** v hlavičce platí pro všechny měřáky a údaje:

- **dBFS** – špičková úroveň (peak) vůči digitálnímu maximu 0 dBFS. Žlutý pruh = signál u 0 dBFS (riziko přebuzení).
- **LUFS** – vnímaná hlasitost podle normy ITU-R BS.1770 / EBU R128 (K-weighting).
  Měřáky IN/OUT ukazují *momentary loudness* (okno 400 ms).
  Úroveň vokálu z analýzy je *integrovaná hlasitost* s hradlováním (absolutní −70 LUFS, relativní −10 LU).

## 9. Tipy pro práci

- Vložte VOCALIZER **jako první** do řetězce, před případné ladění (Auto-Tune apod.) ho dejte až za.
- Pro analýzu vyberte úsek s tichým i hlasitým zpěvem (konec sloky + refrén).
- Na každý vokál (lead, dablování, backing vokály) dejte vlastní instanci a vlastní analýzu.
- U backing vokálů zkuste Character **Airy** a víc **Width**, u rapu **Natural** a nízký Mix delaye.
- **Auto amount** kolem 50–80 % bývá nejpřirozenější; 100 % je „hotový mix“ s výraznými efekty.

## 10. Řešení problémů

| Problém | Řešení |
|---|---|
| Mac: „plugin je poškozený“ / DAW ho nenačte | Spusťte `xattr -cr ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3` a DAW restartujte. |
| DAW plugin nevidí | Zkontrolujte složku VST3 (kap. 2) a spusťte nové prohledání pluginů. |
| Analýza stojí na „Čekám na zvuk“ | Spusťte přehrávání; stopa musí mít signál nad −80 dBFS a VOCALIZER musí být na ní, ne na jiné. |
| Usekává začátky/konce slov | Snižte **Gate** (Input) nebo prodlužte **Gate release** v Advanced. |
| Vokál je přimáčknutý | Snižte **Amount** kompresoru nebo **Auto amount**. |
| Sykavky pořád řežou | Zvyšte **De-esser Amount**, případně posuňte **Frequency**. |
| Moc efektů | Snižte **Auto amount** nebo Mix u Delay/Reverb, nebo zvolte Character **Natural**. |

## 11. Technické informace

- Formát: VST3, 64bit; Mac univerzální (arm64 + x86_64), Windows x64.
- Vstup mono nebo stereo, výstup stereo.
- Latence: několik vzorků (převzorkování saturace), DAW ji automaticky kompenzuje.
- Dozvuk (tail): až 4 s.
- Stav pluginu (parametry, výsledek analýzy, jazyk, jednotky, režim) se ukládá s projektem.
- Postaveno na frameworku JUCE 8.

### Plánováno

- **Mix fit** – sidechain a frekvenční ducking podkladu (doplněk VOCALIZER Link).
- Spektrální odšumovač (Denoise).
- Presety.
