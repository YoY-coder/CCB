# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 (bande magnetique : saturation, wow, flutter, souffle) |
| CCB Distortion | termine, version 0.1.0 (5 modes : Soft, Tube, Diode, Fuzz, Fold) |
| CCB Comp | termine, version 0.1.0 (Opto / VCA / FET) |
| CCB Noise | termine, version 0.1.0 (couche de bruit organique qui suit ou fuit le synthe) |
| CCB Filter, CCB Reverb, CCB Delay, CCB Crush | absents de ce depot pour l'instant |
| CCB Rack | a venir (assemblera les panneaux de module tels quels) |

**Installer, recompiler et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

![CCB Tape, Distortion, Comp et Noise](docs/ccb_suite.png)

## Une interface, une philosophie

Tous les plugins partagent le meme gabarit, la meme taille par defaut (1000 x 660) et le meme ratio ;
chacun garde sa couleur neon (Tape cyan, Distortion braise, Comp ambre, Noise vert phosphore).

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
CMakeLists.txt        racine, un target par plugin
shared/dsp/           traitements, sans interface (Tape, Distortion, Comp + CompModels, Noise + noise/)
shared/ui/            direction artistique et composants communs :
                        CCBLookAndFeel, CCBComponents (potards avec reglage fin, interrupteurs...)
                        CCBModuleLayout   gabarit : en-tete, ecran, rangee de potards, tiroir, pied
                        CCBDrawer         tiroir "⋯" (pied commun Output / Bypass / RND + Amount)
                        CCBModeIcons      icones de mode reliees a un parametre ; CCBGlyphs = pictogrammes
                        CCBValueReadout   valeur neon cliquable (saisie clavier)
                        CCBKnobRow        rangee de 6 potards maximum
                        CCBInteractiveScreen  base des ecrans centraux (gestes -> parametres, Shift fin...)
                        CCBPluginEditor   editeur commun : affiche un panneau et le met a l'echelle
                        CCBVuMeter, CCBNoiseScope, CCBNoiseIcon...
shared/panels/        un "panneau de module" par brique : TapePanel, DistortionPanel, CompPanel, NoisePanel
shared/util/          Randomizer, ScopeTap (copie de la sortie pour l'affichage, sans verrou)
plugins/CCB<Nom>/     PluginProcessor + un editeur de quelques lignes qui affiche le panneau
tests/                tests DSP, rechargement d'etat, verification des interfaces (tests/states/ = etats de reference)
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

Les mesures utiles a un affichage passent par des atomiques, sans verrou avec le fil audio.
Briques qui ont besoin de l'etat de lecture de l'hote (CCB Noise) : `setTransport (Transport)`.

**Interface** : chaque brique a son panneau dans `shared/panels/`, construit uniquement a partir de
l'`AudioProcessorValueTreeState`, du module DSP (mesures) et, si besoin, d'un `ScopeTap`. Il ne depend pas du
plugin : CCB Rack pourra afficher `TapePanel`, `CompPanel`... tels quels, a la taille de base 1000 x 660,
en les mettant a l'echelle. L'editeur de chaque plugin ne fait que `CCBPluginEditor (proc, std::make_unique<TapePanel> (...))`.

Le Rack pourra empiler les briques dans n'importe quel ordre, en additionnant leurs latences.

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

## CCB Noise en bref


Deux slots de bruit proceduraux (A et B), sans aucun echantillon enregistre : Vinyl, Tape Hiss, Cassette,
Hum (50/60 Hz), Radio, Digital, White, Pink, Brown. Chaque slot : Level, Texture, Age, HP, LP, Width, Env Follow, On.
Un suiveur d'enveloppe (Detect Sum/Max, HPF, Attack, Release, Sensitivity, Threshold) module le bruit :
Env Amount +100 % = le bruit respire avec le synthe, -100 % = il remplit les silences, avec Floor et Env > Tone.
Le bruit s'eteint en fondu quand le transport est a l'arret (option). Aucune latence, moins de 1 % d'un coeur.

## Verifications automatiques

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel) et Linux, puis :

- tests DSP de chaque brique (`tests/*Tests.cpp`) ;
- rechargement d'etat : un etat sauvegarde AVANT la refonte de l'interface (`tests/states/`) se recharge
  avec exactement les memes valeurs de parametres (`CCB<Nom>StateTest`) ;
- interface (`CCB<Nom>Snapshot`) : tailles minimale / par defaut / maximale, tiroir ouvert et ferme,
  aucun chevauchement ni debordement, tous les parametres accessibles, 6 potards maximum, saisie au clavier,
  icones, gestes dans l'ecran et Shift = reglage fin, taille de fenetre retrouvee, captures PNG ;
- pluginval niveau 10 (Windows, macOS) et auval (AU, macOS) pour chaque plugin ;
- rendus WAV d'ecoute telechargeables.

En local, apres compilation :

```bash
ctest --test-dir build -C Release --output-on-failure          # tests DSP + rechargement d'etat
build/tests/CCBTests_artefacts/Release/CCBTests --render rendus # fichiers WAV d'ecoute
build/tests/CCBTapeSnapshot_artefacts/Release/CCBTapeSnapshot captures   # verif. + captures (idem Distortion, Comp, Noise)
```

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
