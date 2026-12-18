# Changelog

## 1.0.1 – 2026-12-18

- Výrobce pluginu je teď SilentOne (v DAW je vedle GUNMAN a MELODIZER). ID pluginu se nezměnilo, staré projekty fungují.
  Vendor is now SilentOne; plugin ID unchanged, existing projects keep working.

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
