# VOCALIZER 1.7 – Uživatelská příručka

VOCALIZER je VST3 plugin pro zpracování vokálů. Poslechne si 30 sekund samotného zpěvu,
změří hlas a podle zvoleného stylu (Pop, R&B, Hip-hop, Rock, Acoustic) sám nastaví celý řetězec:
gain staging, gate, korekční EQ, de-esser, kompresor, saturaci, stereo, Tone EQ, delay a reverb.
Cíl je jediný: **profesionální vokál** – vyrovnané frekvenční spektrum a stálá hlasitost. Funkce **Mix fit**
navíc udělá vokálu místo v beatu. Všechno pak můžete doladit – jednoduše, nebo do detailu – a do
řetězce **přidat další efekty** (další EQ, Gate, Compressor, …) na libovolné místo.

![VOCALIZER – hlavní okno](images/main-cs.png)

## Obsah

1. [Systémové požadavky](#1-systémové-požadavky)
2. [Instalace](#2-instalace)
3. [Rychlý start](#3-rychlý-start)
4. [Analýza vokálu](#4-analýza-vokálu)
5. [Ovládání a obrazovka](#5-ovládání-a-obrazovka)
6. [Moduly a parametry](#6-moduly-a-parametry)
7. [Mix fit – místo pro vokál v beatu](#7-mix-fit--místo-pro-vokál-v-beatu)
8. [Auto mix: Preset, Style, Auto amount a Character](#8-auto-mix-preset-style-auto-amount-a-character)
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

Na stránce **Releases** v repozitáři si stáhněte **instalátor** pro svůj systém a **zavřete DAW**.

| Systém | Soubor |
|---|---|
| macOS 10.13+ (Apple Silicon i Intel) | `VOCALIZER-<verze>-macOS-Installer.pkg` |
| Windows 10 / 11 (64bit) | `VOCALIZER-<verze>-Windows-Setup.exe` |

### Mac

1. Dvakrát klikněte na `VOCALIZER-<verze>-macOS-Installer.pkg`.
2. Projděte průvodce (Pokračovat → Instalovat) a zadejte heslo k Macu.
   Plugin se uloží do `/Library/Audio/Plug-Ins/VST3/`. Starší kopii ve vaší uživatelské složce
   instalátor sám smaže, aby DAW neviděl dva VOCALIZERy.

**Když macOS instalátor nechce otevřít** („Apple nemůže ověřit…“): plugin zatím není podepsaný
u Applu. Klikněte na **Hotovo**, otevřete **Nastavení systému → Soukromí a zabezpečení**, sjeďte dolů
a u hlášky o VOCALIZERU klikněte na **Přesto otevřít** a zadejte heslo. Na macOS 14 a starším stačí na
instalátor kliknout **pravým tlačítkem → Otevřít**. Je to potřeba jen jednou pro každý stažený instalátor.

### Windows

1. Dvakrát klikněte na `VOCALIZER-<verze>-Windows-Setup.exe` a povolte práva správce.
2. Projděte průvodce (česky nebo anglicky). Plugin se uloží do `C:\Program Files\Common Files\VST3\`.

**Když se objeví „Systém Windows ochránil váš počítač“** (SmartScreen u nepodepsaných programů):
klikněte na **Další informace → Přesto spustit**.

Odinstalace: **Nastavení → Aplikace → VOCALIZER → Odinstalovat**.

### Zip (bez instalátoru)

Na Releases je i zip s pluginem a jednoduchými skripty (Mac: `install_mac.command`, Windows:
`Install-VOCALIZER.bat`). Složku `VOCALIZER.vst3` můžete zkopírovat i ručně – Mac:
`/Library/Audio/Plug-Ins/VST3/` nebo `~/Library/Audio/Plug-Ins/VST3/`, Windows:
`C:\Program Files\Common Files\VST3\`. Pokud by macOS ručně zkopírovaný plugin blokoval:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3
```

### Aktualizace

VOCALIZER při otevření okna (jednou za spuštění DAW) zkontroluje, jestli na GitHubu nevyšla
novější verze. Pokud ano, objeví se v hlavičce žluté tlačítko **UPDATE** a po kliknutí okno
s číslem nové verze a seznamem **Co je nového**:

1. Klikněte na **UPDATE** → **Stáhnout**. Plugin stáhne **instalátor pro váš systém** (Mac `.pkg`,
   Windows `Setup.exe`) do složky *Stažené soubory* a sám ho otevře.
2. Zavřete DAW (plugin se nemůže přepsat, dokud je načtený).
3. Proklikejte instalátor. Ten sám dá plugin tam, kam patří, na Macu **sám odstraní karanténu**
   (`xattr`) a smaže starou kopii – nic dalšího řešit nemusíte. Pak DAW znovu otevřete.
   Projekty i nastavení zůstanou.

Kontrola potřebuje připojení k internetu; bez něj se tlačítko jen neobjeví.

> Proč macOS i tak jednou ukáže varování: Gatekeeper kontroluje samotný instalátor **dřív**, než se
> spustí jakýkoli jeho kód, takže povolení instalátoru (Přesto otevřít) musí udělat uživatel. Plugin
> samotný už instalátor z karantény uvolní.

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
6. Dolaďte: vyberte **Preset** (třeba Warm, Airy, Dreamy), **Auto amount**, **Character**, nebo klikněte na modul a upravte ho.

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

Každá detekce má jasný cíl:

| Modul | Cíl | Co analýza měří a nastaví |
|---|---|---|
| **Gain** | správná úroveň pro celý řetězec | RMS zpívaných částí → dorovná vokál na −20 dBFS RMS |
| **Gate** | ve vokálu **není šum z pozadí** | Noise floor v pauzách a nejtišší zpívané úseky → práh mezi nimi: aspoň 3 dB nad šumem, ideálně 8 dB nad šumem a 10 dB pod nejtišším zpěvem |
| **EQ** (korekční) | spektrum **co nejvíc flat** | Dlouhodobé spektrum zpěvu (1/12 okt.) vůči profesionální vokální křivce → až 7 pásem + Low cut; kde rezonance „skáče“ jen někdy, pásmo je **dynamické** |
| **De-esser** | najít **sykavky** a změkčit je | Nejostřejších 15 % zpěvu v 4,5–10 kHz → Frequency a Amount |
| **Compressor** | vokál **nepřeskakuje hlasitost** a drží svoje maximum | Dynamic range → Amount a GR; vyrovnání frází a strop špiček běží automaticky |
| **Reverb** | přidat **prostor** | Styl a preset → velikost, pre-delay a Mix |
| **Tone EQ** | barva podle presetu | Křivka presetu (Warm, Airy, …), kap. 8 |

Low cut = 0,75× nejnižší užitečné frekvence hlasu (60–180 Hz).

Výsledek analýzy se ukládá s projektem. Změna stylu později **nevyžaduje novou analýzu** –
plugin přepočítá nastavení z uloženého měření.

## 5. Ovládání a obrazovka

### Hlavička

| Prvek | Funkce |
|---|---|
| **Logo** | VOCALIZER a pod ním „by silenTone.“ (v Abletonu je plugin pod vydavatelem **silenTone**). |
| **Jednoduchý / Pokročilý** | Jednoduchý: u modulu 2–3 nejdůležitější ovladače. Pokročilý: všechny parametry modulu jako knoby. |
| **dBFS / LUFS** | Jednotky všech měřáků a naměřených úrovní (kap. 9). |
| **IN / OUT** | Měřák vstupu a výstupu pluginu. |
| **EN / CZ** | Jazyk rozhraní. Názvy ovladačů zůstávají v obou jazycích anglicky. |
| **Nápověda** | Pod každým modulem krátký popis, vpravo podrobná nápověda k vybranému modulu. |
| **⏻** | Bypass celého pluginu. |

### Dlaždice modulů = řetězec

Dlaždice jdou zleva doprava **v pořadí, ve kterém se zvuk zpracovává**. Výchozí řada: Input, EQ,
De-esser, Compressor, Saturation, Tone EQ, Delay, Reverb, Stereo, za ní tlačítko **+ Přidat efekt** a na konci
Mix fit. Každá dlaždice má **hlavní knob** (Input má dva: Gain a Gate) a **vypínač**. Kliknutím na
dlaždici modul vyberete a dole se ukáže jeho detail.

- **Přesouvání:** chyťte dlaždici (kdekoli mimo knob a vypínač) a táhněte ji doleva nebo doprava.
  Fialová čárka ukazuje, kam se vloží. Tím změníte pořadí zpracování – třeba kompresor před EQ.
- **Pravé tlačítko** na dlaždici: **Duplikovat**, **Posunout doleva / doprava**, u přidaných efektů
  **Odebrat**.
- **+ Přidat efekt** přidá na konec řetězce (před Stereo, které zůstává těsně před Mix fit) další efekt: EQ, Gate, Compressor, De-esser, Saturation,
  Delay nebo Reverb (kap. 6, Přidané efekty). Každý typ může být v řetězci víckrát, každý na jiném
  místě a s jiným nastavením.
- Když se dlaždice nevejdou, pod nimi se objeví **posuvník**; řada jde posouvat i kolečkem myši.
- **Žlutá tečka** u názvu = modul jste ručně upravili. **Fialový proužek** vlevo nahoře = přidaný efekt.
- **Vrátit na auto** (v detailu modulu) vrátí automatické hodnoty; u přidaného efektu **Výchozí**.

### Ovládání

- knoby: tažení nahoru/dolů, posuvníky: tažení do stran,
- **body v grafech EQ a EQ reverbu**: tažení myší (do stran frekvence, nahoru/dolů úroveň),
- **v grafu EQ a Tone EQ**: klik na bod = vybrat pásmo, **dvojklik do prázdna = přidat pásmo**,
  **pravé tlačítko** = typ pásma, Dynamic, smazat / přidat,
- **Q (šířka pásma) bodu**: tažení s podrženým **Alt** (na Macu **Option**) – nahoru užší, dolů širší;
  nebo **kolečko myši** nad bodem,
- **dvojklik** na knob, posuvník nebo bod = výchozí hodnota,
- všechny parametry jdou automatizovat v DAW.

### Velikost okna

Okno se zvětšuje tažením za pravý dolní roh (60–150 %), poměr stran zůstává.

## 6. Moduly a parametry

Výchozí pořadí zpracování signálu (dá se změnit přetažením dlaždic):

```
Input → EQ → De-esser → Compressor → Saturation → Tone EQ → Delay → Reverb → Stereo → Output
      (korekce: flat)                            (barva presetu)
                                                          ↑
                Mix fit měří vokál tady – před prvním Delayem nebo Reverbem – a posílá ho na stopu s beatem
```

Delay a Reverb přidávají ozvěny/dozvuk k signálu, který jimi prochází (suchý signál zůstává celý,
Mix určuje hlasitost efektu). Když dáte Reverb za Delay, ozvěny dostanou i dozvuk.

V tabulkách: **S** = vidět v režimu Jednoduchý, **A** = jen v Pokročilém, **D** = na dlaždici.

### Input – gain staging a gate

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Gain | −24 až +24 dB | 0 dB | S, D | Zesílení vstupu. Nastaví ho analýza. |
| Gate | −90 až −20 dB (−90 = Off) | Off | S, D | Pod prahem se signál ztlumí o 30 dB. Analýza ho dá mezi šum a nejtišší zpěv. |
| Gate release | 10–500 ms | 80 ms | A | Jak rychle se gate po frázi zavře. |

Gate ztiší šum jen **v pauzách**, šum pod zpěvem neodstraní.

### EQ

Korekční EQ má jediný úkol: **narovnat spektrum hlasu**, aby byl co nejvíc flat. Analýza najde
rezonance a díry (nosovost, zahuhlání, ostrá místa) a narovná je **až 8 pásmy**. Barvu zvuku pak
dělá druhý EQ – **Tone EQ** před Delayem.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Mix | 0–100 % | 100 % | D | Jak silně se celý EQ uplatní (0 % = rovný). |
| Pásma | 0–8 | 1 (Low cut) | graf | Analýza jich obvykle dá 3–8. |
| Typ pásma | Bell, Low shelf, High shelf, Low cut, High cut | | výběr | Low/High cut 24 dB/okt. |
| Freq | 20 Hz – 20 kHz | | knob, graf | Frekvence pásma. |
| Gain | −36 až +36 dB | 0 dB | knob, graf | Zesílení/útlum (u cutů se nepoužije). |
| Q | 0,2–12 | | knob, Alt/Option + tažení | Šířka pásma (malé Q = široké). |
| **Dynamic** | vyp/zap | vyp | přepínač | Pásmo se hýbe podle toho, jak hlasitá jeho frekvence právě je. |
| Range | −24 až +24 dB | | knob | O kolik dB se dynamické pásmo smí pohnout: **záporné = dolů** (ztlumí, když frekvence vyskočí), **kladné = nahoru**. |
| Threshold | −80 až 0 dB | | knob | Od jaké úrovně v pásmu se dynamické pásmo začne hýbat. |

**Práce s pásmy:** klikněte na bod = vyberete pásmo a pod grafem se ukážou jeho ovladače (typ,
Dynamic, Freq, Gain, Q, Range, Threshold, **Smazat pásmo**). **Dvojklik do prázdného místa** grafu
přidá pásmo (max. 8). **Pravé tlačítko** na bodu: typ, Dynamic, smazat; do prázdna: přidat pásmo.

#### Dynamické pásmo

Statické pásmo ubírá pořád. Dynamické jen **ve chvíli, kdy jeho frekvence vyskočí** – třeba když
hlas v hlasitých tónech zní nosově nebo ostře. Analýza z něj udělá dynamické pásmo sama, když se
rezonance objevuje jen někdy (rozptyl úrovně pásma větší než 5 dB). V grafu:

- u bodu je písmeno **D**,
- svislá **závorka** ukazuje rozsah, kam až se pásmo může pohnout (Gain + Range),
- **živá tečka s číslem** ukazuje, o kolik dB se pásmo **právě teď** pohnulo nahoru/dolů,
- **oranžová křivka** je aktuální tvar EQ, když se dynamická pásma hýbou.

Pohyb má poměr 2 : 1 nad prahem, náběh 8 ms a návrat 120 ms, a nikdy nepřekročí Range.

### De-esser

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Amount | 0–100 % | 40 % | S, D | Síla: práh −12 až −38 dB, max. útlum 2–14 dB. |
| Frequency | 3–12 kHz | 6,5 kHz | S | Kde jsou sykavky. Nastaví ho analýza. |

### Compressor

Cíl: vokál **nepřeskakuje hlasitost** a **drží si svoje maximum**. Ovládáte jen tři věci:

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Amount | 0–100 % | 50 % | S, D | Práh −10 až −32 dB a poměr 1,5:1 až 6:1 dohromady. |
| Speed | 0–100 % | 50 % | S | Pomalý (25 / 300 ms) až rychlý (2 / 50 ms). |
| **GR** | 1–24 dB | podle analýzy | S | Nejvíc, o kolik smí kompresor vokál ztlumit. Nad 70 % limitu se ztlumení měkce zastaví. |

Zbytek běží **automaticky na pozadí** a nastaví ho analýza: dorovnání hlasitosti (makeup),
pomalé vyrovnávání hlasitosti frází (Leveler, max. ±9 dB, jen při zpěvu) a strop špiček na konci
řetězce (Ceiling −3 dB). Ukazatel GR na detailu sčítá útlum kompresoru a stropu.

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
| Mid | −36 až +36 dB | 0 dB | A, graf M | Zesílení/útlum pásma uprostřed. |
| Mid freq | 200 Hz – 5 kHz | 1 kHz | A, graf M | Frekvence středního pásma. |
| Low cut Q / High cut Q | 0,4–2,5 | 0,71 | A | Rezonance ořezů. |
| Mid Q | 0,2–12 | 0,8 | A | Šířka středního pásma. |

**EQ reverbu** určuje, v jakých frekvencích prostor zní – působí jen na dozvuk, ne na vokál.
V grafu jde tahat body **L** (Low cut), **M** (Mid – do stran i nahoru/dolů) a **H** (High cut);
Alt/Option + tažení mění Q.

### Stereo

Stereo je **poslední v řetězci, těsně před Mix fit**: šířka a doubler se tak uplatní i na ozvěny a dozvuk
a Mono below drží basy v mono až na samém konci.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Width | 0–200 % | 110 % | S, D | Šířka (100 % = beze změny, 0 % = mono). |
| Doubler | 0–100 % | 12 % | S | Jemné zdvojení. |
| Mono below | 20–300 Hz | 120 Hz | A | Pod touto frekvencí zůstává vokál v mono. |

### Tone EQ

Druhý EQ, těsně **před Delayem**. Korekční EQ hlas narovná, Tone EQ mu dá **barvu podle presetu**
(Warm, Airy, Dreamy, …). Ovládá se stejně jako EQ (až 8 pásem, typy, Dynamic, Range, Threshold),
na dlaždici je Mix. Bez presetu ho nastaví Styl a Character; křivky presetů jsou v kap. 8.
Tone EQ je za kompresorem, takže boosty barvy neovlivní, jak kompresor pracuje, a ozvěny i dozvuk
už mají stejnou barvu jako hlas.

### Mix fit

Viz kapitola 7.

| Parametr | Rozsah | Výchozí | | Popis |
|---|---|---|---|---|
| Threshold | −30 až +6 dB | −4 dB | knob, D | Od jak hlasitého zpěvu se uhýbá. 0 dB = běžná hlasitost vašeho vokálu v daném pásmu (plugin si ji průběžně měří), −4 dB = uhýbá už při normálním zpěvu, kladné hodnoty = jen při hlasitých místech. |
| Ratio | 1–10 : 1 | 2 : 1 | knob | O kolik uhne na každý dB zpěvu nad prahem (2 : 1 = o půl dB). |
| **M / S** (u každého pásma) | | vyp | graf | Poslech beatu: **M** ztlumí pásmo, **S** pustí jen sólovaná pásma. Jen pro poslech, s projektem se neukládá. |
| Attack | 5–500 ms | 80 ms | knob | Jak rychle beat uhne, když začnete zpívat. |
| Release | 30–3000 ms | 400 ms | knob | Jak rychle se beat vrátí, když přestanete. |
| Pásma | 1–8 | 4 (20–150 Hz vyp., 150 Hz–1 kHz, 1–5 kHz, 5–20 kHz) | graf | Pásma dělí celé spektrum beatu. **1 pásmo = uhýbá celý beat.** |
| Limit (u každého pásma) | 0–12 dB | 3 dB | graf | Nejvíc, o kolik smí beat v tomto pásmu uhnout (maximální GR). |
| ON / VYP (u každého pásma) | | 20–150 Hz VYP | graf | Vypnuté pásmo se nikdy neztlumí. |

### Přidané efekty

![Přidaný EQ 2 v řetězci](images/chain-cs.png)

Tlačítkem **+ Přidat efekt** (nebo **Duplikovat** v nabídce pravého tlačítka) přidáte do řetězce další
efekt. Najednou může být přidáno až **8 efektů**, libovolné typy i opakovaně (třeba dva EQ a tři
kompresory). Každý má **vlastní nastavení**, analýza ani Style/Character ho nemění. Název se čísluje
podle pořadí: první přidaný EQ za vestavěným je **EQ 2**. **Duplikovat** na vestavěném modulu vytvoří
přidaný efekt stejného typu se stejným zvukem (Stereo a Mix fit duplikovat nejde).

| Typ | Parametry | Na dlaždici |
|---|---|---|
| **EQ** | Low cut, 2 zvonová pásma (frekvence, gain ±36 dB, Q), high shelf (frekvence, gain, Q), High cut, Mix. Graf se spektrem a body **L, 1, 2, 3, H**. | Mix |
| **Gate** | Threshold (−90 = Off), Range (o kolik ztiší, 0–80 dB), Attack, Release, Gain na vstupu. | Threshold |
| **Compressor** | Threshold, Ratio 1–20 : 1, Attack 0,1–100 ms, Release, Knee, Makeup, Mix (paralelní komprese). Ukazuje GR. | Threshold |
| **De-esser** | Amount, Frequency, Range (max. ztlumení). | Amount |
| **Saturation** | Drive, Type Tube / Overdrive, Mix, Tone, Output. | Drive |
| **Delay** | Mix, Time (v tempu), Feedback, Tone, Ducking, Ping-pong. | Mix |
| **Reverb** | Mix, Size, Damping, Pre-delay, Low cut, High cut, Width. | Mix |

Přidané efekty se ukládají s projektem (typ, pořadí i hodnoty) a jdou automatizovat: v DAW se
jmenují **FX 1 P1 … FX 8 P12** a hodnoty ukazují ve skutečných jednotkách (Hz, dB, ms).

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
4. Pusťte přehrávání. Plugin si Mix fit **sám naladí** (viz níže).

#### Zapojení v Cakewalku (Cakewalk / Sonar od BandLabu)

1. **Najít plugin:** *Edit → Preferences → File → VST Settings*. V cestách musí být
   `C:\Program Files\Common Files\VST3` (instalátor ho dává tam). Klikněte **Scan**.
2. **Vokál:** u stopy s vokálem v *FX Racku* (v Inspectoru nebo v hlavičce stopy) pravým tlačítkem
   → *Insert Audio FX → VST3 → silenTone → VOCALIZER*.
3. **Beat – jedna stopa:** stejně vložte VOCALIZER do FX Racku stopy s beatem.
   **Beat z více stop:** v okně *Bus* (pravým → *Insert Stereo Bus*) vytvořte bus „Beat“, u každé stopy
   beatu přepněte **Output** na tento bus a VOCALIZER vložte do FX Racku busu. Bus pošlete na Master.
4. V okně VOCALIZERU na beatu klikněte na **Použít jako Link (stopa s beatem)**. Když se nepřevezme
   název stopy, přepište ho (např. „Beat“).
5. Ve VOCALIZERU na vokálu: modul **Mix fit** → **Source** → vyberte „Beat“. Pusťte přehrávání.

Cakewalk spouští všechny pluginy v jednom procesu, takže se obě kopie VOCALIZERU vždy najdou.
Když zmrazíte (Freeze) vokál nebo beat, plugin na zmrazené stopě neběží a Link se odpojí – zmrazte až nakonec.

### Graf pásem

Graf ukazuje pásma na frekvenční ose (20 Hz – 20 kHz). V každém pásmu je oranžově **GR** – o kolik
dB se beat v tom pásmu právě ztlumil (číslo dole) – a fialově hlasitost vokálu. Nahoře je **GR max**.

- **Limit:** oranžová čára s úchytem. Táhněte uvnitř pásma nahoru/dolů – čím níž, tím víc smí
  pásmo uhnout (0–12 dB). Hodnota je pod GR („Limit 3.0“). Víc, než je Limit, pásmo nikdy neuhne.
- **Hranice pásem:** fialové svislé čáry mezi pásmy táhněte doleva/doprava.
- **ON / VYP** nad pásmem ho zapne nebo vypne.
- **M (mute)** a **S (solo)** dole v pásmu: poslech beatu po pásmech. **S** pustí jen sólovaná pásma
  (zeleně), **M** pásmo ztlumí (oranžově). Uslyšíte, jak přesně beat v daném pásmu uhýbá, a podle
  toho nastavíte Limit a Threshold. Solo má přednost před Mute. Platí jen pro poslech – na konci
  obojí vypněte. Při přidání nebo smazání pásma se M/S vynulují.
- **×** nad pásmem ho smaže; jeho rozsah převezme sousední pásmo. Poslední pásmo smazat nejde.
- **+ Pásmo** rozdělí nejširší pásmo na dvě (max. 8 pásem).
- **1 pásmo** pokrývá celé spektrum: beat uhýbá celý, jako klasický sidechain.

### Jak ducking funguje

Mix fit je **multibandový kompresor na beatu, který řídí váš hlas**. Beat se rozdělí na pásma
výhybkami Linkwitz-Riley 24 dB/okt (dohromady dávají přesně původní zvuk). V každém zapnutém pásmu
plugin porovná hlasitost vokálu ve stejném pásmu s **Threshold**; co je nad prahem, ztlumí beat podle
**Ratio**, rychlostí **Attack** a **Release** – a nikdy víc než **Limit** pásma.

- Pásma se nepřekrývají, takže GR v grafu je přesně to, co beat v pásmu dostane.
- Krátké mezery mezi slabikami se „podrží“ a změna jde přes dva vyhlazovací stupně, takže beat
  nepumpuje.
- **Bas a sub** (20–150 Hz) jsou ve výchozím stavu **vypnuté** – kopák a basa drží groove.
- Chcete ducking jemnější? Snižte **Limit** nebo **Ratio**, nebo prodlužte **Attack**.

### Auto-ladění

Když poprvé vyberete v **Source** stopu s beatem, plugin začne sám poslouchat (tlačítko ukazuje
**Poslouchám… %**). Stačí pustit písničku – potřebuje asi **8 s**, kdy hraje vokál i beat zároveň.
Pak nastaví:

- **pásma**: rozdělí spektrum tam, kde se vokál s beatem tluče, a ta pásma zapne (bas a sub nikdy),
- **Limit** každého pásma a **Ratio** podle toho, jak moc beat vokál zakrývá (jemně – Limit max. 4 dB),
- **Release** podle tempa (asi půl doby), **Attack** 80 ms, **Threshold** −4 dB.

Výsledek se ukáže jako „✓ Naladěno automaticky“ a stane se novým automatickým nastavením
(**Vrátit na auto** se k němu vrací). Znovu naladit můžete kdykoli tlačítkem **Auto-ladění**.

Všechna nastavení Mix fit (Threshold, Ratio, Attack, Release, pásma, jejich hranice a Limity) jsou v pluginu **na vokálu**
a jdou automatizovat. Link zpět na normální VOCALIZER přepnete tlačítkem **Přepnout zpět na vokál**.

> **Důležité:** Mix fit funguje, když obě stopy běží ve **stejném procesu DAW**. To je výchozí
> stav v Abletonu i FL Studiu. Pokud DAW spouští pluginy odděleně (FL Studio s volbou „bridged“
> nebo „Make bridged“, Bitwig v režimu sandbox *Individually*), Link se v seznamu Source neobjeví –
> vypněte u obou VOCALIZERŮ oddělené spouštění (v Bitwigu zvolte *Together* nebo *Within Bitwig*).

## 8. Auto mix: Preset, Style, Auto amount a Character

### Preset

Preset je **cíl zvuku**. Vyberete ho v pravém panelu nad Stylem a pod polem se ukáže, k čemu míří.
Korekční EQ zůstává podle analýzy (narovnání hlasu); preset nastaví **Tone EQ** (barvu) a dál
saturaci, delay, reverb a stereo. Výběr presetu **přepíše moduly i ruční úpravy**
(přidané efekty ani Mix fit nemění). Character se přičítá i k presetu.

| Preset | Cíl | Křivka Tone EQ |
|---|---|---|
| **Žádný (jen styl)** | Bez presetu – rozhoduje analýza a Styl. | podle stylu |
| **Warm vocal** | Hutný, měkký a blízko. | Low shelf 220 Hz +2,5 · Bell 1 kHz +1,5 · Bell 3,5 kHz −1,5 · High shelf 8 kHz −2 |
| **Airy vocal** | Otevřený a vzdušný. | Low cut 110 Hz · 300 Hz −1,5 · 5 kHz +1 · High shelf 10 kHz +4 · 14 kHz +2 |
| **Dreamy vocal** | Vznášející se a široký. | Low cut 140 Hz · 350 Hz −2 · 3 kHz −1,5 · High shelf 9 kHz +3 · High cut 16 kHz |
| **Upfront vocal** | Přímo v obličeji. | 250 Hz −2 · 1,2 kHz +1,5 · 3 kHz +3 · High shelf 10 kHz +1,5 |
| **Intimate vocal** | Blízký a osobní, jako šepot do ucha. | Low shelf 180 Hz +1,5 · 2,5 kHz −1 · 5 kHz +1,5 · High shelf 12 kHz +1 |
| **Big pop vocal** | Vyleštěný rádiový pop. | Low cut 100 Hz · 300 Hz −1,5 · 1,5 kHz +0,8 · 4 kHz +2 · High shelf 10 kHz +3,5 |
| **Dark & moody** | Tmavý a emotivní. | Low shelf 200 Hz +2 · 800 Hz +1 · 3 kHz −2 · High shelf 6 kHz −3 · High cut 12 kHz |
| **Radio / Lo-fi** | Staré rádio nebo telefon. | Low cut 400 Hz · 800 Hz −2 · 1,5 kHz +5 · High cut 3,5 kHz |

Proč tyhle frekvence: **100–300 Hz** je tělo hlasu, **200–500 Hz** zahuhlání, **800 Hz – 1,5 kHz**
nosovost a „telefon“, **3–5 kHz** presence a srozumitelnost, **10–15 kHz** vzduch. Warm přidává
tělo a 1 kHz a tlumí výšky, Airy čistí spodek a otevírá vzduch, Upfront tlačí presence, Dark
naopak výšky stahuje a Radio nechá jen telefonní pásmo 400 Hz – 3,5 kHz s hrbolem kolem 1,5 kHz.

![Preset](images/preset-cs.png)

### Style (Styl)

Styl určuje, k jakému zvuku automatika míří – jak se vokál v daném žánru profesionálně míchá.

| Styl | Tone EQ | Compressor | Low cut | Reverb | Saturace, delay, stereo |
|---|---|---|---|---|---|
| **Pop** | 1 kHz +0,8, 4,5 kHz +1,5, shelf 9 kHz +2,5; **dynamicky** stáhne boom pod 250 Hz (až −4 dB) a ostrost kolem 7 kHz (až −3 dB) | ~4 : 1, náběh ~10 ms, návrat ~125 ms, GR do ~6 dB | ~100 Hz (proti ploskáním) | pre-delay 25 ms, low cut 400 Hz, high cut 9 kHz | Tube, delay 1/8 D, širší, zdvojení |
| **R&B** | teplo 200 Hz +1, 3 kHz −0,8, vzduch 11 kHz +2 | jemná, GR do ~5 dB | 70 Hz (tělo zůstane) | pre-delay 30 ms, high cut 8,5 kHz (tmavší ocas) | Tube, delay 1/4, nejširší |
| **Hip-hop** | váha 150 Hz +1, 350 Hz −1, kousnutí 3,5 kHz +2, vzduch | silná a rychlá, GR do ~8 dB | 70 Hz (síla basu) | pre-delay 15 ms, málo reverbu | Overdrive, krátký delay 1/8, úzký, suchý |
| **Rock** | středy 1 kHz +1,5 a 2,5 kHz +2, výšky 8 kHz +1,5 | nejsilnější, GR do ~9 dB | 110 Hz | pre-delay 20 ms | Overdrive (víc), delay 1/8 D |
| **Acoustic** | tělo 200 Hz +1, vzduch 10 kHz +1,5 | nejjemnější, GR do ~4 dB | 60 Hz | pre-delay 20 ms, přirozený prostor | Tube (málo), delay 1/4 |

GR se ještě upraví podle dynamiky vašeho zpěvu (víc dynamiky = trochu víc). Low cut nikdy nejde do
nejnižších tónů vašeho hlasu. Korekční EQ je pro všechny styly stejný (narovnání hlasu); styl určuje barvu
v Tone EQ, když není vybraný preset. Hodnoty vychází z postupů profesionálních mixážních inženýrů
(Sound On Sound, iZotope, Universal Audio a další): pop vokál ~4 : 1 s 3–6 dB GR, high-pass kolem 100 Hz,
„boost výšek a jejich hlídání“ (dynamicky), plate s pre-delay 20–30 ms; rap suchý a dopředu; R&B jemný a teplý.

### Auto amount

0–100 % (výchozí 80 %): jak moc se řetězec řídí analýzou a stylem. 0 % = neutrální,
100 % = plné korekce a plné efekty stylu. Gain a Gate se nastavují vždy naplno.

### Character

| Character | Co udělá |
|---|---|
| Natural | Méně saturace, vzduchu a efektů. |
| Warm | Víc saturace, tmavší výšky. |
| Bright | Víc Presence a Air (v Tone EQ). |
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
- Chcete slyšet, co Mix fit dělá s beatem? Dejte **S** na jedno pásmo a přepínejte vypínač Mix fit.
- Barvu měňte v **Tone EQ**, ne v korekčním EQ – ten drží hlas flat, i když přejdete na jiný preset.
- Vokál skáče hlasitostí? Zvedněte **Amount**; když kompresor ubírá moc, stáhněte **GR**.

## 11. Řešení problémů

| Problém | Řešení |
|---|---|
| Mac: „plugin je poškozený“ | `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3` a restart DAW. |
| Mac: instalátor nejde otevřít | Nastavení systému → Soukromí a zabezpečení → **Přesto otevřít** (kap. 2). |
| Tlačítko UPDATE se neukazuje | Máte nejnovější verzi, nebo nejste online. Kontrola proběhne jednou za spuštění DAW. |
| DAW plugin nevidí | Zkontrolujte složku VST3 a spusťte nové prohledání pluginů. |
| Analýza stojí na „Čekám na zvuk“ | Spusťte přehrávání; stopa musí mít signál nad −80 dBFS. |
| Link není v seznamu Source | Obě instance musí běžet ve stejném procesu DAW (kap. 7). Link musí být zapnutý (okno „VOCALIZER Link“). |
| Mix fit „pumpuje“ nebo tlumí moc | Snižte **Limit** pásma nebo **Ratio**, prodlužte **Attack**/**Release**, nebo klikněte na **Auto-ladění**. |
| Mix fit tlumí basy | Vypněte spodní pásmo (VYP nad ním) nebo posuňte jeho hranici výš. |
| Nevejdou se dlaždice | Pod dlaždicemi je posuvník; řadu jde posouvat i kolečkem myši. |
| Mix fit nic nedělá | Zkontrolujte vypínač na dlaždici Mix fit, Limit > 0, zapnutá pásma, a že hraje beat i vokál. Stav ukazuje zelený nápis nad grafem. |
| Usekává začátky/konce slov | Snižte **Gate** nebo prodlužte **Gate release**. |
| Vokál je přimáčknutý | Snižte **Amount** kompresoru nebo **Auto amount**. |
| Kompresor ubírá moc | Snižte **GR** (strop ztlumení) nebo **Amount**. |
| EQ zní moc „zplacatěle“ | Snižte **Mix** korekčního EQ nebo **Auto amount**; Tone EQ zůstane. |
| Beat je v Linku potichu / jen kus beatu | Nejsou zapnuté **M** nebo **S** u pásma Mix fit? Vypněte je. |

## 12. Technické informace

- VST3, 64bit; Mac univerzální (arm64 + x86_64), Windows x64.
- Vstup mono nebo stereo, výstup stereo.
- Latence: několik vzorků (převzorkování saturace), v režimu Link 0. DAW ji kompenzuje.
- EQ a Tone EQ: až 8 pásem (Bell, shelfy, cuty 24 dB/okt); analýza měří dlouhodobé spektrum
  zpívaných úseků v 1/12 okt., cíl = polovina profesionální vokální křivky + polovina vlastního
  trendu hlasu; dynamická pásma mají detektor v pásmu, poměr 2 : 1, náběh 8 ms, návrat 120 ms.
- Compressor: Leveler (RMS 300 ms, max. ±9 dB, adaptuje se jen při zpěvu) → kompresor → Ceiling
  (limiter na konci řetězce, okamžitý náběh, návrat 80 ms).
- Mix fit: 1–8 pásem, výhybky Linkwitz-Riley 24 dB/okt s fázovou kompenzací (plochý součet);
  kompresorová křivka s měkkým kolenem 6 dB na aktivitě vokálu vůči jeho průběžně měřené běžné úrovni
  ve stejném pásmu; Limit (max. GR) pro každé pásmo; držení až 250 ms, dvoustupňový attack/release
  s omezením rychlosti; data z vokálu se předávají každý blok. Auto-ladění měří na pevné mřížce 10 pásem.
- Přidané efekty: až 8 slotů; saturace v nich používá anti-aliasing (ADAA) bez převzorkování,
  takže latence pluginu se jejich přidáním nemění.
- Stav (parametry, analýza, preset, styl, výsledek auto-ladění Mix fit, jazyk, jednotky, pořadí řetězce, přidané efekty, režim Link a výběr Source) se ukládá s projektem.
- Postaveno na frameworku JUCE 8.

### Plánováno

- Spektrální odšumovač (Denoise).
