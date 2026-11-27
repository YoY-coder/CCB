# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | son + interface (etape 3), version 0.1.0 |
| Distorsion, Filtre, Compression, Reverb, Noise, Delay, Bitcrush | a venir |
| CCB Rack | a venir (assemble toutes les briques) |

## Organisation

```
CMakeLists.txt        racine, un target par plugin
shared/dsp/           traitements reutilisables, sans interface (TapeProcessor...)
shared/ui/            direction artistique commune (CCBLookAndFeel...)
shared/util/          outils communs (Randomizer...)
plugins/CCBTape/      PluginProcessor + PluginEditor seulement
tests/                tests DSP
```

JUCE 8 (8.0.15) est telecharge automatiquement par CMake. Format : VST3 (Windows et macOS, binaire universel sur Mac).

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
