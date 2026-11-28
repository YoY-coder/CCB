# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 (saturation et instabilites de bande) |
| CCB Distortion | termine (5 modes de saturation, courbe de transfert) |
| CCB Comp | termine (compresseur vintage Opto / VCA / FET) |
| CCB Noise | termine (couche de bruit organique qui suit le synthe) |
| CCB Crush | termine (bitcrusher graphique : pad Bits / Rate, oscilloscope) |
| CCB Filter, CCB Reverb, CCB Delay | a faire (absents du depot pour l'instant) |
| CCB Rack | a venir (assemble toutes les briques) |

**Installer et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

## Organisation

```
CMakeLists.txt         racine, un target par plugin
shared/dsp/            traitements reutilisables, sans interface
                       (DspCommon, TapeProcessor, DistortionProcessor, CompProcessor,
                        NoiseProcessor, CrushProcessor)
shared/ui/             direction artistique commune (CCBLookAndFeel, CCBComponents) et ecrans
                       propres a chaque brique (CCBTapeReels, CCBVuMeter, CCBNoiseScope, CCBCrushPad...)
shared/util/           outils communs (Randomizer)
plugins/CCB<Nom>/      PluginProcessor + PluginEditor (Tape, Distortion, Comp, Noise, Crush)
tests/                 tests DSP (un fichier <Brique>Tests.cpp par brique), captures d'interface
```

JUCE 8 (8.0.15) est telecharge automatiquement par CMake. Formats : VST3 (Windows et macOS) et Audio Unit (macOS),
binaire universel Intel + Apple Silicon sur Mac. Stereo uniquement.

### Compiler et installer (resume ; pas a pas dans [docs/INSTALLATION.md](docs/INSTALLATION.md))

| Systeme | Commandes | Plugins produits |
|---|---|---|
| Windows (Visual Studio 2022) | `cmake -S . -B build -G "Visual Studio 17 2022" -A x64` puis `cmake --build build --config Release` | `build\plugins\CCB<Nom>\CCB<Nom>_artefacts\Release\VST3\CCB <Nom>.vst3` |
| macOS (Xcode) | `cmake -S . -B build -G Xcode` puis `cmake --build build --config Release` | `build/plugins/CCB<Nom>/CCB<Nom>_artefacts/Release/VST3/CCB <Nom>.vst3` et `.../Release/AU/CCB <Nom>.component` |

- Windows : copier les `.vst3` dans `C:\Program Files\Common Files\VST3`.
- macOS : copier les `.vst3` dans `~/Library/Audio/Plug-Ins/VST3` et les `.component` dans `~/Library/Audio/Plug-Ins/Components`.
- Ableton Live : Preferences > Plug-ins > activer « dossiers systeme VST3 » (et « Audio Units » sur Mac) > **Rescanner**.
  Les plugins apparaissent dans le navigateur, categorie Plug-ins, dossier **CCB**.

## Contrat d'une brique CCB (pour le futur CCB Rack)

Chaque effet est une classe de `shared/dsp/`, sans aucune dependance a l'interface :

| Fonction | Role |
|---|---|
| `static addParameters (layout)` | declare ses parametres, IDs prefixes (`tape_`, `dist_`, `comp_`, `noise_`, `crush_`...), stables a vie |
| `static addRandomRanges (Randomizer&)` | plages musicales pour RND (jamais output / bypass) ; plages elargies a Amount eleve, echelle log possible |
| `attach (apvts)` | se branche sur les parametres de l'hote |
| `prepare (sampleRate, blockSize)`, `reset()` | allocations et remise a zero, hors fil audio |
| `process (AudioBuffer&)` | traitement temps reel : aucune allocation, aucun verrou |
| `getLatencySamples()` | latence actuelle, lisible depuis n'importe quel fil |

Le Rack pourra donc empiler les briques dans n'importe quel ordre, en additionnant leurs latences.

## Verifications automatiques

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel) et Linux,
tests DSP de toutes les briques (`tests/*Tests.cpp`), auval (AU) sur macOS, pluginval niveau 10 sur Windows et macOS, captures de l'interface
et rendus WAV d'ecoute telechargeables.
En local : `ctest --test-dir build -C Release --output-on-failure`.

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
