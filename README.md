# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 (saturation et instabilites de bande) |
| CCB Distortion | termine (5 modes de saturation, courbe de transfert) |
| CCB Comp | termine (compresseur vintage Opto / VCA / FET) |
| CCB Noise | termine (couche de bruit organique qui suit le synthe) |
| CCB Filter | termine (HP + LP colores, pente continue 6-72 dB/oct, resonance ladder) |
| CCB Delay | termine (echo a bande graphique : Stereo / Ping-Pong / Mid-Side) |
| CCB Crush | termine (bitcrusher graphique : pad Bits / Rate, oscilloscope) |
| CCB Reverb | a faire |
| CCB Rack | a venir (assemble toutes les briques) |

## Telecharger (tous les plugins, un seul zip, liens fixes)

- Windows : https://github.com/YoY-coder/CCB/releases/download/derniere-version/CCB-Windows.zip
- Mac : https://github.com/YoY-coder/CCB/releases/download/derniere-version/CCB-macOS.zip

Le zip contient toujours le meme dossier `CCB/` avec `VST3/` (les sept plugins) et, sur Mac, `AU/`.
Il est remplace automatiquement a chaque envoi sur `main` qui compile et passe les tests.

**Installer et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

> Regle du depot : tous les plugins vivent sur la branche `main`. Une nouvelle brique se developpe
> sur une branche, puis est fusionnee dans `main` ; on ne garde pas de branches paralleles qui
> contiennent chacune une partie de la suite (c'est ce qui donnait des zips incomplets).
> Ajouter une brique = l'ajouter dans `CMakeLists.txt` et dans la liste `CCB_PLUGINS` de
> `.github/workflows/build.yml`.

## Une interface, une philosophie

Tape, Distortion, Comp et Noise partagent le meme gabarit, la meme taille par defaut (1000 x 660) et le meme ratio ;
chacun garde sa couleur neon (Tape cyan, Distortion braise, Comp ambre, Noise vert phosphore).
Filter, Delay et Crush gardent pour l'instant leur interface d'origine (a passer sur ce gabarit).

- **Un grand ecran central (~2/3 de la fenetre) qui est aussi un controle** : on regle l'essentiel en
  glissant directement dedans (Tape : Drive / Wow ; Distortion : Drive / Character / Alt = Bias ;
  Comp : point de seuil / ratio ; Noise : cartes de slot et ligne de seuil).
- **6 potards maximum**, sur une seule rangee sous l'ecran.
- **Modes en petites icones** dans l'en-tete, pas de menus deroulants.
- **Tiroir "⋯"** (ferme par defaut) pour tout le reste, avec toujours Output, Bypass et RND + Amount.
  RND est aussi dans le coin de l'ecran.
- **Valeurs cles en grand texte neon**, cliquables pour taper une valeur au clavier.
- Partout : **Shift + glisser = reglage fin** (8x), **double-clic = valeur par defaut**, valeur au survol.
- L'ecran vit avec le son (30 a 60 images/s, s'arrete quand il n'est pas visible).

## Organisation

```
CMakeLists.txt         racine, un target par plugin
shared/dsp/            traitements reutilisables, sans interface
                       (DspCommon, TapeProcessor, DistortionProcessor, CompProcessor,
                        NoiseProcessor, FilterProcessor, DelayProcessor, CrushProcessor)
shared/ui/             direction artistique commune (CCBLookAndFeel, CCBComponents) et ecrans
                       propres a chaque brique (CCBTapeReels, CCBVuMeter, CCBNoiseScope, CCBCrushPad...)
shared/panels/         panneau complet de chaque brique sur le gabarit commun (Tape, Distortion, Comp, Noise)
shared/util/           outils communs (Randomizer, ScopeTap)
plugins/CCB<Nom>/      PluginProcessor + PluginEditor (Tape, Distortion, Filter, Comp, Noise, Delay, Crush)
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
| `static addParameters (layout)` | declare ses parametres, IDs prefixes (`tape_`, `dist_`, `comp_`, `noise_`, `filt_`, `dly_`, `crush_`...), stables a vie |
| `static addRandomRanges (Randomizer&)` | plages musicales pour RND (jamais output / bypass) ; plages elargies a Amount eleve, echelle log possible |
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

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel) et Linux,
tests DSP de toutes les briques (`tests/*Tests.cpp`), auval (AU) sur macOS, pluginval niveau 10 sur Windows et macOS, captures de l'interface
et rendus WAV d'ecoute telechargeables.
En local : `ctest --test-dir build -C Release --output-on-failure`.

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
