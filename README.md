# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 |
| Distorsion, Filtre, Compression, Reverb, Noise, Delay, Bitcrush | a venir |
| CCB Rack | a venir (assemble toutes les briques) |

**Installer et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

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

## Contrat d'une brique CCB (pour le futur CCB Rack)

Chaque effet est une classe de `shared/dsp/`, sans aucune dependance a l'interface :

| Fonction | Role |
|---|---|
| `static addParameters (layout)` | declare ses parametres, IDs prefixes (`tape_...`), stables a vie |
| `static addRandomRanges (Randomizer&)` | plages musicales pour RND (jamais output / bypass) |
| `attach (apvts)` | se branche sur les parametres de l'hote |
| `prepare (sampleRate, blockSize)`, `reset()` | allocations et remise a zero, hors fil audio |
| `process (AudioBuffer&)` | traitement temps reel : aucune allocation, aucun verrou |
| `getLatencySamples()` | latence actuelle, lisible depuis n'importe quel fil |

Le Rack pourra donc empiler les briques dans n'importe quel ordre, en additionnant leurs latences.

## Verifications automatiques

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel) et Linux,
tests DSP (`tests/TapeTests.cpp`), pluginval niveau 10 sur Windows et macOS, captures de l'interface
et rendus WAV d'ecoute telechargeables.

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
