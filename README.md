# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 |
| CCB Comp | termine, version 0.1.0 (Opto / VCA / FET) |
| Distorsion, Filtre, Reverb, Noise, Delay, Bitcrush | a venir |
| CCB Rack | a venir (assemble toutes les briques) |

**Installer et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

## Organisation

```
CMakeLists.txt        racine, un target par plugin
shared/dsp/           traitements reutilisables, sans interface
                      (TapeProcessor, CompProcessor + CompModels : Opto/VCA/FET)
shared/ui/            direction artistique commune (CCBLookAndFeel, potards,
                      vu-metre a aiguille CCBVuMeter, historique CCBGrHistory...)
shared/util/          outils communs (Randomizer...)
plugins/CCBTape/      PluginProcessor + PluginEditor seulement
plugins/CCBComp/      PluginProcessor + PluginEditor seulement
tests/                tests DSP (TapeTests.cpp, CompTests.cpp) et captures d'interface
```

JUCE 8 (8.0.15) est telecharge automatiquement par CMake. Formats : VST3 (Windows et macOS) et AU (macOS),
binaires universels Intel + Apple Silicon sur Mac. Stereo uniquement.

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

Les mesures utiles a un affichage passent par des atomiques (ex. `CompProcessor::getGainReductionDb()`,
`getInputLevelDb()`, `getOutputLevelDb()`), sans verrou avec le fil audio.

Le Rack pourra donc empiler les briques dans n'importe quel ordre, en additionnant leurs latences.

## Verifications automatiques

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel) et Linux,
tests DSP (`tests/TapeTests.cpp`, `tests/CompTests.cpp`), pluginval niveau 10 sur Windows et macOS
pour chaque plugin, captures de l'interface et rendus WAV d'ecoute telechargeables.

## CCB Comp : choix de modelisation

| Modele | Dynamique | Couleur (dosee par Color, suréchantillonnee 2x) |
|---|---|---|
| **Opto** (esprit LA-2A) | feedback, genou 12 dB, ratio 1:1..20 ramene a ~4:1 max ; attaque ~10 ms, plus rapide sur les gros sauts ; release en deux temps (50 % de la GR en ~60 ms, le reste en 0.5 a 5 s) ; la phase lente s'allonge avec la "memoire" de la cellule (se charge en ~2.5 s de compression, oublie en ~8 s). Attack/Release = echelle x1/3 .. x3 | tube : tanh decentree (harmoniques paires), +1.8 dB vers 220 Hz, aigus legerement adoucis |
| **VCA** (esprit SSL / dbx) | feedforward, detecteur crete (retenue courte) <-> RMS 8 ms, ratio exact, genou 0-24 dB ; attaque 0.1-100 ms, release 10 ms-2 s ; Auto Release = release rapide 100 ms + enveloppe lente (0.4 s / 1.5 s) qui prend le relais sur les sons tenus | transformateur : le grave (< 120 Hz) sature d'abord, harmoniques impaires, petit relief a 70 Hz |
| **FET** (esprit 1176) | feedback, attaque 20 us-1 ms et release 50 ms-1.1 s (courbes non lineaires) ; ratios 4/8/12/20 avec genou de 6 dB (4:1) a 2 dB (20:1). All Buttons : ratio ~41:1, genou 14 dB avec "bosse" de reduction juste au-dessus du seuil, seuil abaisse, attaque un peu ralentie (le transitoire passe), surplus de reduction ~100 ms apres chaque attaque (pompage) | grain impair plus dur, qui augmente avec la reduction de gain ; +2.5 dB de presence a 2.8 kHz ; All Buttons ajoute de la distorsion |

Commun : HPF 12 dB/oct sur la detection, Stereo Link (niveaux detectes melanges vers le max des deux canaux),
makeup manuel + Auto Makeup (estimation d'apres Threshold et Ratio), Mix avec dry retarde de la latence,
fondu de 30 ms entre modeles (le nouveau moteur demarre avec la reduction de gain courante et chauffe ses
filtres ~2 ms avant d'etre entendu). En boucle de feedback, la vitesse d'attaque est limitee pour garantir la
stabilite a tous les ratios.

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
