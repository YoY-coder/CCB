# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 |
| CCB Distortion | termine, version 0.1.0 (5 modes, courbe en direct, RND) |
| CCB Comp | termine, version 0.1.0 (Opto / VCA / FET, vu-metre) |
| CCB Noise | termine, version 0.1.0 (2 slots de bruit qui suivent le synthe) |
| CCB Delay | termine, version 0.1.0 (echo a bande graphique, Stereo / Ping-Pong / Mid-Side) |
| CCB Filter, CCB Reverb | **absents du depot** (aucune branche ne les contient) : a (re)faire |
| Bitcrush | a venir |
| CCB Rack | a venir (assemble toutes les briques) |

**Installer et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

## Organisation

```
CMakeLists.txt        racine, un target par plugin
shared/dsp/           traitements reutilisables, sans interface
                      (DspCommon, TapeProcessor, DistortionProcessor, CompProcessor,
                      NoiseProcessor, DelayProcessor)
shared/ui/            direction artistique commune (CCBLookAndFeel, CCBComponents...)
shared/util/          outils communs (Randomizer)
plugins/CCBTape/      PluginProcessor + PluginEditor seulement
plugins/CCBDistortion/ PluginProcessor + PluginEditor + ecran de courbe de transfert
plugins/CCBComp/      PluginProcessor + PluginEditor (vu-metre partage : shared/ui/CCBVuMeter)
plugins/CCBNoise/     PluginProcessor + PluginEditor (ecran et icones : shared/ui/CCBNoise*)
plugins/CCBDelay/     PluginProcessor + PluginEditor + EchoDisplay (ecran des repetitions)
tests/                tests DSP (un fichier par brique), captures d'interface
```

JUCE 8 (8.0.15) est telecharge automatiquement par CMake. Formats : VST3 (Windows et macOS) et AU (macOS), binaire universel sur Mac.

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

Briques qui ont besoin de l'etat de lecture de l'hote (CCB Noise) : `setTransport (Transport)`.
Dans un plugin seul, le processeur le lit lui-meme a chaque bloc avec `transportFrom (getPlayHead())` ;
dans le Rack, le processeur parent le lira une fois et le transmettra a chaque brique.
Les mesures destinees a l'interface (enveloppes, niveaux) sont exposees par des atomiques.

Briques qui ont besoin du tempo de l'hote (CCB Delay) : `setTempo (bpm)`. Le plugin seul le lit a chaque bloc
avec `DelayProcessor::tempoFrom (getPlayHead())` (120 BPM si l'hote n'en donne pas) ; dans le Rack, le processeur
parent le lira une fois et le transmettra. Mesures pour l'ecran : `getInputLevel()`, `getEchoLevel()`,
`getCurrentDelayMs()` ; modele des repetitions (fonction pure) : `computeEchoes()`.

## CCB Delay en bref

![CCB Delay](docs/ccb_delay.png)

Ligne a retard stereo jusqu'a 4 s, interpolation d'Hermite (3e ordre). Temps libre 1 ms - 2 s, ou synchronise
(1/64 a 2 mesures, binaire / pointe / triolet). Changement de temps "Tape" (glissement de la bande, le pitch varie)
ou "Jump" (fondu de 60 ms, sans pitch). Dans la boucle de feedback (0 a 110 %), a chaque passage :
saturation de bande (Age), Tone bipolaire (passe-bas qui descend jusqu'a 380 Hz / passe-haut qui monte jusqu'au
telephone 1.3-3.6 kHz ; au centre, bande vintage 35 Hz - 11 kHz), perte d'aigus et souffle (Age), puis un
limiteur doux (plafond +1.6 dBFS) : l'auto-oscillation au-dela de 100 % reste bornee. Wow & flutter (Age) sur la
lecture : chaque repetition est plus usee que la precedente. Modes Stereo / Ping-Pong (entree sommee en mono,
cote de depart reglable) / Mid-Side (M/S Focus), Width 0-150 %, Offset L/R ou Side/Mid, Ducking, fondu entre modes.
Le retard de groupe des filtres de boucle est compense : les repetitions tombent sur le temps a +-1 echantillon.
Aucune latence. Ecran : barres des repetitions (niveaux calcules d'apres Feedback / Tone / Age), poignee temps +
feedback aimantee sur la grille, seconde poignee d'Offset, etiquette Sync / ms, tiroir des reglages secondaires.


## CCB Noise en bref

![CCB Noise](docs/ccb_noise.png)

Deux slots de bruit proceduraux (A et B), sans aucun echantillon enregistre : Vinyl, Tape Hiss, Cassette,
Hum (50/60 Hz), Radio, Digital, White, Pink, Brown. Chaque slot : Level, Texture, Age, HP, LP, Width, Env Follow, On.
Un suiveur d'enveloppe (Detect Sum/Max, HPF, Attack, Release, Sensitivity, Threshold) module le bruit :
Env Amount +100 % = le bruit respire avec le synthe, -100 % = il remplit les silences, avec Floor et Env > Tone.
Le bruit s'eteint en fondu quand le transport est a l'arret (option). Aucune latence, moins de 1 % d'un coeur.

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

## Verifications automatiques

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel) et Linux,
tests DSP (`tests/<Brique>Tests.cpp`, un fichier par brique, tous lances par `CCBTests`), auval (AU) sur macOS, pluginval niveau 10 sur Windows et macOS, captures de l'interface
et rendus WAV d'ecoute telechargeables.

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
