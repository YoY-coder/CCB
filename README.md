# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 |
| CCB Filter | termine, version 0.1.0 : coupe-bas + coupe-haut colores (ladder / diode / clean), pente continue 6-72 dB/oct |
| Distorsion, Compression, Reverb, Noise, Delay, Bitcrush | a venir |
| CCB Rack | a venir (assemble toutes les briques) |

**Installer et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

## Organisation

```
CMakeLists.txt        racine, un target par plugin
shared/dsp/           traitements reutilisables, sans interface (TapeProcessor, FilterProcessor)
shared/ui/            direction artistique commune (CCBLookAndFeel, composants, CCBFilterDisplay)
shared/util/          outils communs (Randomizer)
plugins/CCBTape/      PluginProcessor + PluginEditor seulement
plugins/CCBFilter/    PluginProcessor + PluginEditor seulement
tests/                tests DSP (TapeTests, FilterTests) et captures d'interface
```

JUCE 8 (8.0.15) est telecharge automatiquement par CMake. Formats : VST3 (Windows et macOS) et AU (macOS),
binaire universel Intel + Apple Silicon sur Mac. Stereo uniquement.

## Contrat d'une brique CCB (pour le futur CCB Rack)

Chaque effet est une classe de `shared/dsp/`, sans aucune dependance a l'interface :

| Fonction | Role |
|---|---|
| `static addParameters (layout)` | declare ses parametres, IDs prefixes (`tape_...`, `filt_...`), stables a vie |
| `static addRandomRanges (Randomizer&)` | plages musicales pour RND (jamais output / bypass) |
| `attach (apvts)` | se branche sur les parametres de l'hote |
| `prepare (sampleRate, blockSize)`, `reset()` | allocations et remise a zero, hors fil audio |
| `process (AudioBuffer&)` | traitement temps reel : aucune allocation, aucun verrou |
| `getLatencySamples()` | latence actuelle, lisible depuis n'importe quel fil |

Le Rack pourra donc empiler les briques dans n'importe quel ordre, en additionnant leurs latences.

## CCB Filter : comment il est construit

Chaque filtre (HP puis LP, en serie) = une **boucle ladder 4 poles** qui porte la resonance,
suivie de **6 sections du 2e ordre** (forme TPT / ZDF, Zavalishin) qui donnent la pente.

- **Pente continue 6-72 dB/oct** : aux pentes multiples de 6, les poles sont places en Butterworth
  exact (-3 dB a la coupure, pente nette des la premiere octave). Entre deux, le pole supplementaire
  arrive continument "depuis l'infini" et les autres glissent vers leur place suivante. Un seul chemin
  de signal : pas de fondu entre deux sorties, donc aucun probleme de phase ni de creux. Mesure :
  27 dB/oct demande -> 27.1 mesure ; 72 -> 72.3.
- **Resonance** : la boucle ladder (k de 0 a ~3.7, oscillation a 4) est lue sous la forme
  `sortie = entree de boucle + k x premier etage`, soit `(1 + kG) / (1 + kG^4)` : un pic a la coupure
  qui vaut 1 (0 dB) en dessous et au-dessus. Elle s'ajoute a n'importe quelle pente, y compris 6 et
  12 dB/oct, sans creuser le grave et sans changer la pente lointaine. L'accord des etages suit k
  pour que le pic tombe pile sur la frequence reglee. Res Comp 0 % reproduit la perte de grave d'un
  ladder brut.
- **Caractere** : saturation dans la boucle de reaction et dans chaque etage, ronde et symetrique
  (Ladder), plus dure et asymetrique (Diode), absente (Clean, strictement lineaire). Le passage d'un
  mode a l'autre fait fondre les courbes de saturation en 20 ms, sans dedoubler le traitement.
- **Prewarping** exact de toutes les coupures, calcul en double precision, suréchantillonnage
  1x/2x/4x avec alignement fractionnaire exact du signal traite sur le dry (mix sans effet de peigne).
- La courbe affichee est calculee avec les memes formules que le son (ecart mesure < 0.01 dB).

## Verifications automatiques

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel, VST3 + AU)
et Linux, tests DSP (`tests/TapeTests.cpp`, `tests/FilterTests.cpp`), pluginval niveau 10 sur Windows
et macOS pour chaque plugin, captures de l'interface et rendus WAV d'ecoute telechargeables.

Tests de CCB Filter : aucune valeur non finie (1440 reglages extremes x 4 frequences d'echantillonnage,
balayages d'automation rapides), pente mesuree a +/-2 dB (6, 12, 24, 30, 48, 72, 27, 41 dB/oct, HP et LP),
-3 dB a la coupure, identite filtres coupes, mix 0 % = dry, pas de DC, pas de clic en changeant
pente / frequence / resonance / mode, rendu identique quelle que soit la taille de bloc.

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
