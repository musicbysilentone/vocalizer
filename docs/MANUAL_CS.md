# VOCALIZER 1.2 – Uživatelská příručka

VOCALIZER je VST3 plugin pro zpracování vokálů. Poslechne si 30 sekund samotného zpěvu,
změří hlas a podle zvoleného stylu (Pop, R&B, Hip-hop, Rock, Acoustic) sám nastaví celý řetězec:
gain staging, gate, EQ, de-esser, kompresor, saturaci, stereo, delay a reverb. Funkce **Mix fit**
navíc udělá vokálu místo v beatu. Všechno pak můžete doladit – jednoduše, nebo do detailu.

![VOCALIZER – hlavní okno](images/main-cs.png)

## Obsah

1. [Systémové požadavky](#1-systémové-požadavky)
2. [Instalace](#2-instalace)
3. [Rychlý start](#3-rychlý-start)
4. [Analýza vokálu](#4-analýza-vokálu)
5. [Ovládání a obrazovka](#5-ovládání-a-obrazovka)
6. [Moduly a parametry](#6-moduly-a-parametry)
7. [Mix fit – místo pro vokál v beatu](#7-mix-fit--místo-pro-vokál-v-beatu)
8. [Auto mix: Style, Auto amount a Character](#8-auto-mix-style-auto-amount-a-character)
9. [Měření: dBFS a LUFS](#9-měření-dbfs-a-lufs)
10. [Tipy pro práci](#10-tipy-pro-práci)
11. [Řešení problémů](#11-řešení-problémů)
12. [Technické informace](#12-technické-informace)

---

## 1. Systémové požadavky

| | Mac | Windows |
|---|---|---|
| Systém | macOS 10.13 nebo novější | Windows 10 / 11, 64bit |
| Procesor | Apple Silicon i Intel (univerzální binárka) | x64 |
| Formát | VST3 | VST3 |
| DAW | Ableton Live, FL Studio, Reaper, Cubase, Studio One, Bitwig… (jakýkoli hostitel VST3) | |

Plugin pracuje s mono i stereo stopou, výstup je vždy stereo. Vzorkovací frekvence 44,1 kHz a výš
(testováno 44,1 / 48 / 88,2 / 96 kHz).

## 2. Instalace

Stáhněte si zip pro svůj systém ze stránky **Releases** v repozitáři (nebo tlačítkem **UPDATE**
v pluginu, viz níže) a **zavřete DAW**. Zip obsahuje plugin, instalátor a tuto příručku.

### Mac

1. Rozbalte `VOCALIZER-1.2.0-macOS-VST3.zip`.
2. Ve složce `VOCALIZER` klikněte **pravým tlačítkem** na `install_mac.command` → **Otevřít**
   (poprvé to macOS chce potvrdit). Instalátor zkopíruje plugin do `~/Library/Audio/Plug-Ins/VST3/`
   a odstraní blokování staženého souboru.
3. Pokud by macOS plugin přesto blokoval, spusťte v Terminálu:

   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3
   ```

### Windows

1. Rozbalte `VOCALIZER-1.2.0-Windows-VST3.zip`.
2. Ve složce `VOCALIZER` dvakrát klikněte na `Install-VOCALIZER.bat` a povolte práva správce.
   Plugin se zkopíruje do `C:\Program Files\Common Files\VST3\`.

### Ruční instalace

Složku `VOCALIZER.vst3` můžete zkopírovat i ručně – Mac: `~/Library/Audio/Plug-Ins/VST3/`,
Windows: `C:\Program Files\Common Files\VST3\`.

### Aktualizace

VOCALIZER při otevření okna (jednou za spuštění DAW) zkontroluje, jestli na GitHubu nevyšla
novější verze. Pokud ano, objeví se v hlavičce žluté tlačítko **UPDATE**:

1. Klikněte na **UPDATE** → **Stáhnout**. Zip pro váš systém se uloží do složky *Stažené soubory*
   a otevře se.
2. Zavřete DAW (plugin se nemůže přepsat, dokud je načtený).
3. Spusťte instalátor ze zipu (viz výše) a DAW znovu otevřete. Projekty i nastavení zůstanou.

Automatická kontrola funguje od verze 1.2.0 – z verze 1.1 a starší aktualizujte jednou ručně.
Kontrola potřebuje připojení k internetu; bez něj se tlačítko jen neobjeví.

### Načtení v DAW

- **Ableton Live:** Settings → Plug-Ins → zapnout *Use VST3 Plug-In System Folders* → **Rescan**.
- **FL Studio:** Options → Manage plugins → **Find installed plugins** → VOCALIZER označte hvězdičkou.
- **Ostatní DAW:** spusťte nové prohledání pluginů.

## 3. Rychlý start

1. Vložte VOCALIZER jako **první efekt** na vokální stopu.
2. V pravém panelu vyberte **Styl** (Pop, R&B, Hip-hop, Rock, Acoustic).
3. Dejte stopu na **solo** a spusťte přehrávání. Plugin poslouchá a ukazuje průběh 00:00 / 00:30.
4. Po 30 sekundách zpěvu se vše nastaví samo a otevře se hlavní okno.
5. Chcete vokálu udělat místo v beatu? Viz [Mix fit](#7-mix-fit--místo-pro-vokál-v-beatu).
6. Dolaďte: **Auto amount**, **Character**, nebo klikněte na modul a upravte ho.

> Nevíte, co modul dělá? Klikněte na **Nápověda / Help** vpravo nahoře.

## 4. Analýza vokálu

![Analýza](images/analysis-cs.png)

Analýza se spustí sama při prvním otevření pluginu. Znovu ji spustíte tlačítkem
**Znovu analyzovat (30 s)** v pravém panelu.

- Počítá se jen čas, kdy hraje zvuk (nad −80 dBFS). Když DAW stojí, odpočet se zastaví.
- **Stop a analyzovat** – ukončí poslech dřív (nejdřív po 3 s).
- **Znovu** – začne poslouchat od začátku.
- **Přeskočit – výchozí nastavení** – analýzu vynechá; řetězec se nastaví podle stylu bez měření.
- **Použít jako Link (stopa s beatem)** – na stopě s beatem přepne plugin do režimu Link (kap. 7).

### Co analýza měří

| Měření | K čemu se použije |
|---|---|
| Úroveň vokálu (RMS zpívaných částí, integrovaná hlasitost v LUFS) | **Gain** – dorovná vokál na −20 dBFS RMS |
| Noise floor (šum v pauzách) | **Gate** – práh 8 dB nad šumem, nejvýš −38 dBFS |
| Dynamic range (hlasité vs. tiché pasáže) | **Compressor Amount** – spolu se stylem |
| Tónové vyvážení (200–500 Hz, 2–5 kHz, 10–15 kHz vůči středům) | **EQ** – Mud, Presence a Air se dorovnají k cílovému zvuku stylu |
| Nejnižší užitečná frekvence hlasu | **Low cut** – 0,75× této frekvence (60–180 Hz) |
| Sykavky (nejostřejších 15 % zpěvu, 4,5–10 kHz) | **De-esser Frequency** a **Amount** |

Výsledek analýzy se ukládá s projektem. Změna stylu později **nevyžaduje novou analýzu** –
plugin přepočítá nastavení z uloženého měření.

## 5. Ovládání a obrazovka

### Hlavička

| Prvek | Funkce |
|---|---|
| **Jednoduchý / Pokročilý** | Jednoduchý: u modulu 2–3 nejdůležitější ovladače. Pokročilý: všechny parametry modulu jako knoby. |
| **dBFS / LUFS** | Jednotky všech měřáků a naměřených úrovní (kap. 9). |
| **IN / OUT** | Měřák vstupu a výstupu pluginu. |
| **EN / CZ** | Jazyk rozhraní. Názvy ovladačů zůstávají v obou jazycích anglicky. |
| **Nápověda** | Pod každým modulem krátký popis, vpravo podrobná nápověda k vybranému modulu. |
| **⏻** | Bypass celého pluginu. |

### Dlaždice modulů

Devět dlaždic: Input, EQ, De-esser, Compressor, Saturation, Delay, Reverb, Stereo, Mix fit.
Každá má **hlavní knob** (Input má dva: Gain a Gate) a **vypínač**. Kliknutím na dlaždici
modul vyberete a dole se ukáže jeho detail.

- **Žlutá tečka** u názvu = modul jste ručně upravili.
- **Vrátit na auto** (v detailu modulu) vrátí automatické hodnoty.

### Ovládání

- knoby: tažení nahoru/dolů, posuvníky: tažení do stran,
- **body v grafech EQ a EQ reverbu**: tažení myší (do stran frekvence, nahoru/dolů úroveň),
- **dvojklik** na knob, posuvník nebo bod = výchozí hodnota,
- všechny parametry jdou automatizovat v DAW.

### Velikost okna

Okno se zvětšuje tažením za pravý dolní roh (60–150 %), poměr stran zůstává.

## 6. Moduly a parametry

Pořadí zpracování signálu:

```
Input → EQ → De-esser → Compressor → Saturation → Stereo ─┬─ (suchý signál) ─┬→ Output
                                                          ├→ Delay ──────────┤
                                                          └→ Reverb → EQ ────┘
                                        Mix fit: měří suchý vokál a posílá ho na stopu s beatem
```

V tabulkách: **S** = vidět v režimu Jednoduchý, **A** = jen v Pokročilém, **D** = na dlaždici.

### Input – gain staging a gate

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Gain | −24 až +24 dB | 0 dB | S, D | Zesílení vstupu. Nastaví ho analýza. |
| Gate | −90 až −20 dB (−90 = Off) | Off | S, D | Pod prahem se signál ztlumí o 30 dB. |
| Gate release | 10–500 ms | 80 ms | A | Jak rychle se gate po frázi zavře. |

Gate ztiší šum jen **v pauzách**, šum pod zpěvem neodstraní.

### EQ

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Mix | 0–100 % | 100 % | D | Jak silně se celý EQ uplatní (0 % = rovný). Low cut se nemění. |
| Low cut | 20–300 Hz | 80 Hz | S | Ořez basů, 24 dB/okt. Bod 1. |
| Presence | −6 až +9 dB | 0 dB | S | Srozumitelnost (zvon, Q 0,9). Bod 3. |
| Air | −3 až +9 dB | 0 dB | S | Vzdušnost, high shelf od 10 kHz. Bod 4. |
| Mud | −12 až +6 dB | 0 dB | A | Zahuhlání (zvon, Q 1,0). Bod 2. |
| Mud freq | 150–800 Hz | 320 Hz | A | Frekvence pásma Mud. |
| Presence freq | 1,5–6 kHz | 3,2 kHz | A | Frekvence pásma Presence. |

#### Graf EQ a živé spektrum

| V grafu | Význam |
|---|---|
| **Šedá plocha** | Spektrum vokálu **před EQ**. |
| **Světle fialová čára** | Spektrum **po EQ** – skutečný výsledný zvuk. |
| **Sytě fialová křivka s body 1–4** | **Nastavení EQ**: 1 Low cut, 2 Mud, 3 Presence, 4 Air. Body jdou **tahat myší**. |
| **Oranžová plocha – Ubráno** | Kde EQ zvuk **skutečně ztlumil**. |
| **Modrá plocha – Přidáno** | Kde EQ zvuk **skutečně zesílil**. |
| **Štítky** (např. „−2.9 dB @ 222 Hz“) | Největší útlum a největší zesílení. |

Tažení bodů: **do stran** = frekvence (bod 4 Air má frekvenci pevnou), **nahoru/dolů** = úroveň
(bod 1 Low cut má jen frekvenci). Dvojklik na bod vrátí výchozí hodnoty.
Spektrum se kreslí živě (~30× za s), má vlastní stupnici (−100 až −10 dB) a náklon +3 dB/okt.

### De-esser

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Amount | 0–100 % | 40 % | S, D | Síla: práh −12 až −38 dB, max. útlum 2–14 dB. |
| Frequency | 3–12 kHz | 6,5 kHz | S | Kde jsou sykavky. Nastaví ho analýza. |

### Compressor

Stereo propojený, měkké koleno 6 dB, automatické dorovnání hlasitosti.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Amount | 0–100 % | 50 % | S, D | Práh −10 až −32 dB a poměr 1,5:1 až 6:1 dohromady. |
| Speed | 0–100 % | 50 % | S | Pomalý (25 / 300 ms) až rychlý (2 / 50 ms). |
| Makeup | −6 až +12 dB | 0 dB | A | Hlasitost navíc k automatickému dorovnání. |

### Saturation

Dvojnásobné převzorkování (bez aliasingu). **Typ** se volí přepínačem v detailu modulu.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Type | Tube / Overdrive | Tube | přepínač | **Tube** – teplý, hladký, sudé harmonické. **Overdrive** – špinavý, agresivní, liché harmonické, víc středů. |
| Warmth | 0–100 % | 20 % | S, D | Míra saturace. |
| Mix | 0–100 % | 50 % | S | Poměr saturovaného a čistého signálu. |
| Tone | −10 až +10 | 0 | A | Barva saturace (±6 dB nad 3 kHz). |

### Delay

Ping-pong delay v tempu projektu, při zpěvu ustoupí.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Mix | 0–60 % | 10 % | S, D | Hlasitost ozvěn. |
| Time | 1/4, 1/8 D, 1/8, 1/16, 1/4 D, 1/2 | 1/8 D | S | Délka podle tempa (D = s tečkou). |
| Feedback | 0–90 % | 25 % | A | Počet opakování. |
| Ducking | 0–18 dB | 6 dB | A | O kolik dB ozvěny ztiší během zpěvu. |
| Tone | 1–12 kHz | 4 kHz | A | Horní propust ozvěn. |

### Reverb

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Mix | 0–60 % | 12 % | S, D | Hlasitost dozvuku. |
| Size | 0–100 % | 50 % | S | Velikost prostoru. |
| Pre-delay | 0–100 ms | 25 ms | A | Zpoždění dozvuku. |
| Damping | 0–100 % | 50 % | A | Tlumení výšek v dozvuku. |
| Low cut | 20–1000 Hz | 250 Hz | A, graf L | Pod touto frekvencí reverb nezní (proti zahuhlání). |
| High cut | 1–20 kHz | 8 kHz | A, graf H | Nad touto frekvencí reverb nezní (proti syčení). |
| Mid | −12 až +12 dB | 0 dB | A, graf M | Zesílení/útlum pásma uprostřed. |
| Mid freq | 200 Hz – 5 kHz | 1 kHz | A, graf M | Frekvence středního pásma. |

**EQ reverbu** určuje, v jakých frekvencích prostor zní – působí jen na dozvuk, ne na vokál.
V grafu jde tahat body **L** (Low cut), **M** (Mid – do stran i nahoru/dolů) a **H** (High cut).

### Stereo

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Width | 0–200 % | 110 % | S, D | Šířka (100 % = beze změny, 0 % = mono). |
| Doubler | 0–100 % | 12 % | S | Jemné zdvojení. |
| Mono below | 20–300 Hz | 120 Hz | A | Pod touto frekvencí zůstává vokál v mono. |

### Mix fit

Viz kapitola 7.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Mode | Sidechain / Frequency | Frequency | přepínač | **Frequency** – uhnou jen kolidující frekvence. **Sidechain** – uhne celý beat. |
| Depth | 0–12 dB | 4 dB | S, D | Maximální ztlumení beatu. |
| Speed | 0–100 % | 50 % | S | Pomalé (30 / 400 ms) až rychlé (3 / 80 ms) uhýbání. |
| Focus low | 100–2000 Hz | 300 Hz | A | Spodní hranice pásma, ve kterém se uhýbá. |
| Focus high | 1–12 kHz | 5 kHz | A | Horní hranice pásma. |
| Sensitivity | 0–100 % | 50 % | A | Jak tichý zpěv už spustí uhýbání. |

### Output

| Parametr | Rozsah | Výchozí | Popis |
|---|---|---|---|
| Output | −12 až +12 dB | 0 dB | Výstupní hlasitost (pravý panel). |

## 7. Mix fit – místo pro vokál v beatu

Mix fit ztlumí beat **jen tam a jen tehdy**, kdy se tluče s hlasem. Vokál pak sedne do mixu,
aniž by musel být hlasitější.

![Mix fit](images/mixfit-cs.png)

Plugin na vokálu nemůže sám měnit jinou stopu, proto se Mix fit zapojuje takto:

1. Na stopu s beatem (nebo skupinu/bus s podkladem) vložte **další VOCALIZER**.
2. V jeho okně klikněte na **Použít jako Link (stopa s beatem)**. Plugin se přepne do režimu **Link**:
   nic dalšího nezpracovává, jen uhýbá vokálu. Název Linku se převezme z názvu stopy (dá se přepsat).
3. Ve VOCALIZERU na vokálu otevřete modul **Mix fit** a v poli **Source** vyberte tuto stopu.
4. Pusťte přehrávání. Graf ukazuje pro 8 pásem fialově aktivitu vokálu a oranžově, o kolik dB
   se beat v tom pásmu právě ztlumil. Okno Linku ukazuje totéž na straně beatu.

Všechna nastavení Mix fit (Mode, Depth, Speed, Focus, Sensitivity) jsou v pluginu **na vokálu**
a jdou automatizovat. Link zpět na normální VOCALIZER přepnete tlačítkem **Přepnout zpět na vokál**.

> **Důležité:** Mix fit funguje, když obě stopy běží ve **stejném procesu DAW**. To je výchozí
> stav v Abletonu i FL Studiu. Pokud DAW spouští pluginy odděleně (FL Studio s volbou „bridged“
> nebo „Make bridged“, Bitwig v režimu sandbox *Individually*), Link se v seznamu Source neobjeví –
> vypněte u obou VOCALIZERŮ oddělené spouštění (v Bitwigu zvolte *Together* nebo *Within Bitwig*).

## 8. Auto mix: Style, Auto amount a Character

### Style (Styl)

Styl určuje, k jakému zvuku automatika míří – jak se vokál v daném žánru profesionálně míchá.

| Styl | Tónové vyvážení | Dynamika | Saturace | Efekty | Stereo |
|---|---|---|---|---|---|
| **Pop** | jasný, hodně vzduchu | výraznější komprese | Tube | delay 1/8 D, střední reverb | širší, zdvojení |
| **R&B** | hladký, teplý, vzduch | středně rychlá komprese | Tube | delay 1/4, delší reverb | nejširší |
| **Hip-hop** | dopředu, srozumitelný | silná a rychlá komprese | Overdrive | krátký delay 1/8, málo reverbu | úzký, suchý |
| **Rock** | středy dopředu | silná komprese | Overdrive (víc) | delay 1/8 D | střední |
| **Acoustic** | přirozený, otevřený | jemná, pomalá komprese | Tube (málo) | delay 1/4, přirozený prostor | přirozené |

EQ se nastavuje tak, aby se změřené vyvážení vašeho hlasu přiblížilo cíli stylu.

### Auto amount

0–100 % (výchozí 80 %): jak moc se řetězec řídí analýzou a stylem. 0 % = neutrální,
100 % = plné korekce a plné efekty stylu. Gain a Gate se nastavují vždy naplno.

### Character

| Character | Co udělá |
|---|---|
| Natural | Méně saturace, vzduchu a efektů. |
| Warm | Víc saturace, tmavší výšky. |
| Bright | Víc Presence a Air. |
| Airy | Hodně Air, víc reverbu a delaye, širší stereo. |

Změna stylu, Auto amount nebo Character **přepočítá jen moduly, které jste neupravovali**
(bez žluté tečky). Vaše ruční úpravy zůstanou.

## 9. Měření: dBFS a LUFS

- **dBFS** – špičková úroveň vůči 0 dBFS. Žlutý pruh = signál u 0 dBFS (riziko přebuzení).
- **LUFS** – vnímaná hlasitost podle ITU-R BS.1770 / EBU R128. Měřáky ukazují *momentary*
  (400 ms), analýza *integrovanou* hlasitost s hradlováním.

## 10. Tipy pro práci

- VOCALIZER dejte **jako první** do řetězce, ladění (Auto-Tune apod.) až za něj.
- Pro analýzu vyberte úsek s tichým i hlasitým zpěvem.
- Každý vokál (lead, dablování, backing) = vlastní instance a analýza.
- Mix fit: Link dejte na **bus s celým podkladem**, ne na každou stopu zvlášť.
- Ztrácí se vokál za beatem? Nejdřív zkuste Mix fit, teprve pak hlasitější vokál.
- Reverb duní? Zvedněte **Low cut** reverbu na 300–500 Hz.

## 11. Řešení problémů

| Problém | Řešení |
|---|---|
| Mac: „plugin je poškozený“ | `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3` a restart DAW. |
| Mac: instalátor nejde otevřít | Klikněte na `install_mac.command` pravým tlačítkem → Otevřít (ne dvojklikem). |
| Tlačítko UPDATE se neukazuje | Máte nejnovější verzi, nebo nejste online. Kontrola proběhne jednou za spuštění DAW. |
| DAW plugin nevidí | Zkontrolujte složku VST3 a spusťte nové prohledání pluginů. |
| Analýza stojí na „Čekám na zvuk“ | Spusťte přehrávání; stopa musí mít signál nad −80 dBFS. |
| Link není v seznamu Source | Obě instance musí běžet ve stejném procesu DAW (kap. 7). Link musí být zapnutý (okno „VOCALIZER Link“). |
| Mix fit nic nedělá | Zkontrolujte vypínač na dlaždici Mix fit, Depth > 0, a že hraje beat i vokál. Stav ukazuje zelený nápis nad grafem. |
| Usekává začátky/konce slov | Snižte **Gate** nebo prodlužte **Gate release**. |
| Vokál je přimáčknutý | Snižte **Amount** kompresoru nebo **Auto amount**. |

## 12. Technické informace

- VST3, 64bit; Mac univerzální (arm64 + x86_64), Windows x64.
- Vstup mono nebo stereo, výstup stereo.
- Latence: několik vzorků (převzorkování saturace), v režimu Link 0. DAW ji kompenzuje.
- Mix fit: 8 pásem (180 Hz – 7,5 kHz), dynamický EQ na beatu; data z vokálu se předávají
  každý blok (zpoždění max. jeden blok zvukové karty).
- Stav (parametry, analýza, styl, jazyk, jednotky, režim Link a výběr Source) se ukládá s projektem.
- Postaveno na frameworku JUCE 8.

### Plánováno

- Spektrální odšumovač (Denoise).
- Presety.
