# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 |
| CCB Noise | termine, version 0.1.0 : couche de bruit organique (vinyle, bande, secteur, radio...) qui suit ou fuit le synthe |
| Distorsion, Filtre, Compression, Reverb, Delay, Bitcrush | a venir (absents de ce depot pour l'instant) |
| CCB Rack | a venir (assemble toutes les briques) |

**Installer et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

## Organisation

```
CMakeLists.txt        racine, un target par plugin
shared/dsp/           traitements reutilisables, sans interface (TapeProcessor, NoiseProcessor...)
shared/dsp/noise/     generateurs de bruit proceduraux de CCB Noise (un par type)
shared/ui/            direction artistique commune (CCBLookAndFeel, potards, selecteur,
                      bobines de CCB Tape, oscilloscope et icones de CCB Noise)
shared/util/          outils communs (Randomizer...)
plugins/CCBTape/      PluginProcessor + PluginEditor seulement
plugins/CCBNoise/     PluginProcessor + PluginEditor seulement
tests/                tests DSP (TapeTests.cpp, NoiseTests.cpp) et captures d'interface
```

JUCE 8 (8.0.15) est telecharge automatiquement par CMake. Formats : VST3 (Windows et macOS) et AU (macOS),
binaire universel Intel + Apple Silicon sur Mac. Stereo uniquement.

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

Briques qui ont besoin de l'etat de lecture de l'hote (CCB Noise) : `setTransport (Transport)`.
Dans un plugin seul, le processeur le lit lui-meme a chaque bloc avec `transportFrom (getPlayHead())` ;
dans le Rack, le processeur parent le lira une fois et le transmettra a chaque brique.
Les mesures destinees a l'interface (enveloppes, niveaux) sont exposees par des atomiques.

## CCB Noise en bref

![CCB Noise](docs/ccb_noise.png)

Deux slots de bruit proceduraux (A et B), sans aucun echantillon enregistre : Vinyl, Tape Hiss, Cassette,
Hum (50/60 Hz), Radio, Digital, White, Pink, Brown. Chaque slot : Level, Texture, Age, HP, LP, Width, Env Follow, On.
Un suiveur d'enveloppe (Detect Sum/Max, HPF, Attack, Release, Sensitivity, Threshold) module le bruit :
Env Amount +100 % = le bruit respire avec le synthe, -100 % = il remplit les silences, avec Floor et Env > Tone.
Le bruit s'eteint en fondu quand le transport est a l'arret (option). Aucune latence, moins de 1 % d'un coeur.

## Verifications automatiques

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel) et Linux,
tests DSP (`tests/TapeTests.cpp`, `tests/NoiseTests.cpp`), pluginval niveau 10 sur Windows et macOS,
auval (Audio Unit) sur macOS, captures de l'interface et rendus WAV d'ecoute telechargeables.

En local, apres compilation :

```bash
ctest --test-dir build -C Release --output-on-failure          # tous les tests
build/tests/CCBTests_artefacts/Release/CCBTests --render rendus # fichiers WAV d'ecoute
build/tests/CCBTests_artefacts/Release/CCBTests --bench         # cout CPU de CCB Noise
```

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
