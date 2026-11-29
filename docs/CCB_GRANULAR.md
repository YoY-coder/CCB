# CCB Granular : cahier des charges

Statut : **brouillon validé à l'oral, pas encore de code.**
Ce document fixe ce qu'on construit avant d'écrire la première ligne.

---

## 1. En une phrase

Un **instrument MIDI polyphonique** de synthèse granulaire à **trois lanes** de samples, toujours visibles,
chacune avec sa couleur néon. Chaque grain peut passer par une "couleur" CCB, les loops se warpent comme
dans un séquenceur, et un filtre CCB avec un pad XY termine la chaîne.

Usages visés : textures, ear candy, retexturer des synthés, pads.

C'est le premier **instrument** de la suite : les autres briques CCB sont des effets.

---

## 2. Architecture du son

```
                 ┌── Lane 1 (sample + warp + moteur de grains + couleurs) ──┐
Note MIDI ──────►├── Lane 2 (idem)                                           ├──► Mixer ──► ADSR ──► Filtre CCB ──► Sortie
                 └── Lane 3 (idem)                                           ┘          (globale)   (HP + LP, pad XY)
```

- Une note jouée déclenche une **voix**. Chaque voix fait tourner un nuage de grains dans **chacune des trois lanes**.
- Polyphonie : nombre de voix réglable (valeur par défaut proposée : 8, max 16).
- Une seule enveloppe **ADSR** globale, appliquée au mix des trois lanes, par voix.
- Pas de feedback, pas de modulation (LFO, chaos), pas de Randomizer, pas d'effets embarqués autres que le filtre.
  Le reste se fera avec CCB Rack derrière.

---

## 3. Une lane (×3, réglages identiques)

### 3.1 Source

| Réglage | Détail |
|---|---|
| Chargement | Glisser-déposer d'un fichier audio (WAV, AIFF, FLAC, MP3) ou bouton "charger". Le sample est enregistré avec le preset. |
| Accordage | **Demi-tons** (-24 à +24) et **centièmes** (-100 à +100), pour remettre le sample dans la bonne tonalité. |
| Détection de note | Bonus : propose automatiquement l'accordage à partir de la note détectée dans le sample. |
| Suivi du clavier | Interrupteur **Key**. Activé par défaut : la note jouée transpose les grains. Désactivé : la lane joue à hauteur fixe (texture qui ne suit pas la mélodie), mais elle est quand même déclenchée et suit l'ADSR. |

### 3.2 Warp (loops)

Quand on importe une loop, on peut la **caler au tempo** du projet comme dans un séquenceur :

- **Bouton Warp** on / off. Off : le sample est lu tel quel.
- **Tempo d'origine** détecté automatiquement et modifiable à la main.
- **Marqueurs de warp** posés sur la forme d'onde : double-clic pour en ajouter, glisser pour déplacer, clic droit pour supprimer.
  Des marqueurs proposés automatiquement sur les transitoires servent de points d'accroche.
- **Quatre algorithmes** :

| Mode | Pour quoi | Principe |
|---|---|---|
| **Beats** | Batteries, loops rythmiques | Découpe aux transitoires, chaque tranche est replacée sur la grille sans être étirée |
| **Tones** | Sons mélodiques monophoniques (voix, basse, lead) | Étirement synchronisé sur la période (garde le timbre et la hauteur nets) |
| **Texture** | Nappes, sons bruités, sons sans hauteur nette | Étirement granulaire, avec un réglage de "flou" (aléa des grains d'étirement) |
| **Complex** | Morceaux complets, mixes, sons riches | Vocodeur de phase, le plus fidèle et le plus gourmand |

**Choix technique proposé** : le warp est **calculé en arrière-plan** (pas dans le temps réel audio). Dès qu'on bouge un
marqueur, qu'on change d'algorithme ou que le tempo de l'hôte change, la lane recalcule une version "warpée" de la loop ;
le moteur de grains lit ensuite cette version. Avantages : le warp ne coûte rien pendant le jeu, et les quatre algorithmes
peuvent être aussi lourds que nécessaire. Inconvénient : un court délai (fraction de seconde) après chaque changement,
pendant lequel on garde l'ancienne version.

Conséquence intéressante : une loop warpée + **Scan synchronisé** (voir 3.3) fait défiler la loop en rythme avec le projet,
tout en restant granulée.

### 3.3 Granulation

| Réglage | Plage | Détail |
|---|---|---|
| **Position** | 0 à 100 % | Où les grains sont pris dans le sample |
| **Scan** | -400 % à +400 % de la vitesse normale | Défilement automatique de la position ; 0 = figé, négatif = à l'envers. **Sync** : en mesures / temps quand le warp est actif |
| **Spray** | 0 à 100 % | Aléa sur la position de chaque grain |
| **Taille** | 1 ms à 2 s | Durée d'un grain. **Sync** : en divisions de temps (1/64 à 1 mesure, pointé, triolet) |
| **Densité** | 0,5 à 200 grains / s | **Sync** : en divisions de temps |
| **Mode de densité** | Synchrone / Nuage | Synchrone : grains réguliers (son plus tonal). Nuage : grains à des instants aléatoires |
| **Pitch** | -24 à +24 demi-tons | Transposition des grains (en plus de l'accordage et du clavier) |
| **Aléa de pitch** | 0 à 24 demi-tons | Avec option **quantifier** sur une gamme (chromatique, majeure, mineure, pentatonique, octaves / quintes) |
| **Reverse** | 0 à 100 % | Probabilité qu'un grain soit lu à l'envers |
| **Fenêtre** | Hann, Gauss, Triangle, Trapèze, Percussive | Forme du grain, plus un réglage continu de **forme** (douceur / attaque) |
| **Spread** | 0 à 100 % | Panoramique aléatoire de chaque grain |
| **Freeze** | on / off | Fige la position : nappe infinie à partir de l'endroit courant |

### 3.4 Grains colorés

Chaque grain peut, au hasard, passer par une couleur CCB avant d'être mélangé.

| Réglage | Détail |
|---|---|
| **Dose** | 0 à 100 % : probabilité qu'un grain soit coloré |
| **Couleurs actives** | Cases à cocher : **Tape** (saturation douce + pleurage), **Crush** (bits / fréquence d'échantillonnage), **Drive** (saturation), **Filter** (filtre résonant aléatoire) |
| **Intensité** | 0 à 100 % : force de l'effet sur les grains colorés |

Les traitements par grain sont des **versions allégées** des briques existantes (`shared/dsp`) : un traitement par grain
coûte cher quand il y a des centaines de grains par seconde.

### 3.5 Écran interactif

- Forme d'onde en grand, sur toute la largeur de la lane.
- Les grains apparaissent en **lueurs néon vaporeuses** à l'endroit où ils sont lus : taille de la lueur = taille du grain,
  intensité = volume, teinte légèrement décalée pour les grains colorés, trainée inversée pour les grains à l'envers.
- **Zone de grains dessinable** : on trace à la souris la région où les grains ont le droit de tomber (une ou plusieurs plages).
  La Position et le Spray travaillent à l'intérieur de cette zone.
- Les marqueurs de warp et la grille de temps s'affichent sur la même forme d'onde quand le warp est actif.
- Curseur de Position déplaçable directement à la souris.

### 3.6 Mixage de la lane

Volume, pan, **mute**, **solo**.

---

## 4. Section globale

| Élément | Détail |
|---|---|
| **ADSR** | Attaque, Decay, Sustain, Release, sur le mix des lanes |
| **Polyphonie** | Nombre de voix, plus un mode mono / legato |
| **Mixer** | Trois sliders verticaux, un par lane, aux couleurs des lanes |
| **Filtre CCB** | Repris de `FilterProcessor` (HP + LP colorés, pente, résonance), commandé par un **pad XY** (X = coupure, Y = résonance) dans un coin de l'interface |
| **Master** | Volume de sortie |

---

## 5. Interface

- Direction artistique CCB (polices, `CCBLookAndFeel`), poussée vers le **liminal / vaporwave** : fond sombre,
  lueurs néon, légère brume.
- **Trois bandes empilées**, toujours visibles. Dans chaque bande : la forme d'onde en grand, puis une rangée de **potards**
  en dessous. Interrupteurs (Key, Warp, Freeze, Sync, mode de densité) en petits boutons lumineux.
- Couleurs des lanes : **1 cyan**, **2 rose / magenta**, **3 violet ou ambre** (à choisir sur la maquette).
- Colonne ou bandeau global : ADSR, polyphonie, mixer, pad XY du filtre, master.
- Taille de fenêtre de l'ordre de **1400 × 950**, redimensionnable.
- Les réglages de warp et les couleurs de grain (moins utilisés) peuvent s'ouvrir dans un tiroir (`CCBDrawer`) par lane
  pour ne pas surcharger la rangée de potards.

**Étape suivante avant le code : une maquette visuelle** pour valider la disposition et le rendu néon.

---

## 6. Découpage en versions

### v1 : l'instrument jouable
- Trois lanes : chargement, accordage, Key, mixage
- Moteur de grains complet (3.3), polyphonie, ADSR
- Écran : forme d'onde et grains néon, curseur de Position
- Filtre global et pad XY
- Sauvegarde des presets avec les samples

### v2 : la signature
- Grains colorés
- Zone de grains dessinable
- Synchro au tempo (Scan, Taille, Densité)

### v3 : le warp
- Marqueurs, détection du tempo et des transitoires
- Beats et Texture d'abord, puis Tones et Complex (les plus durs à bien faire)

### Plus tard (si besoin)
- Détection automatique de la note pour l'accordage
- Séquenceur de probabilité pour des grains rythmiques

---

## 7. Hors périmètre (décidé)

Grains guidés par l'analyse, feedback, LFO / modulation, Randomizer et Mutate, effets embarqués autres que le filtre
(reverb, delay : ce sera CCB Rack).

---

## 8. Points ouverts

1. Couleur de la lane 3 : violet ou ambre ?
2. Le mode **Key désactivé** : la lane est-elle déclenchée à chaque note (et donc empilée en polyphonie), ou joue-t-elle
   une seule fois tant qu'au moins une touche est tenue ? La seconde option évite qu'un accord de 4 notes multiplie
   la texture par 4.
3. Faut-il pouvoir **lire la loop warpée normalement** (comme un lecteur de loops, sans grains audibles) ? C'est un cas
   particulier du moteur (Scan synchronisé à 100 %, grains longs qui se recouvrent), on peut l'offrir comme un preset
   ou un bouton "Play".
4. Formats de fichiers : MP3 nécessaire ou WAV / AIFF / FLAC suffisent ?
