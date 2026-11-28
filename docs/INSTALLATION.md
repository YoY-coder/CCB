# Installer les plugins CCB et les utiliser dans Ableton Live

Il y a deux chemins :

- **Chemin A, le plus simple** : télécharger les plugins déjà compilés par GitHub. Rien à installer à part les plugins.
- **Chemin B** : compiler toi-même sur ton ordinateur (Visual Studio 2022 sur Windows, Xcode sur Mac). Utile pour modifier le code.

Dans les deux cas, on finit par « Installer » puis « Ableton ».

Formats :
- **Windows** : VST3.
- **Mac** : VST3 **et** AU (Audio Unit). Ableton Live sait lire les deux ; un seul suffit. Logic Pro et GarageBand n'utilisent que l'AU.

---

## Chemin A : télécharger les plugins compilés

**Tous les plugins sont dans un seul zip, toujours au même endroit.** Ces deux liens ne changent jamais
et donnent toujours la dernière version qui compile et passe les tests :

- Windows : https://github.com/YoY-coder/CCB/releases/download/derniere-version/CCB-Windows.zip
- Mac (Intel et Apple Silicon) : https://github.com/YoY-coder/CCB/releases/download/derniere-version/CCB-macOS.zip

(Page de la release : https://github.com/YoY-coder/CCB/releases/tag/derniere-version)

Double-clique sur le zip pour le décompresser. Tu obtiens toujours le même dossier **`CCB`** :

```
CCB/
  LISEZMOI.txt
  VST3/   CCB Tape.vst3, CCB Distortion.vst3, CCB Filter.vst3, CCB Comp.vst3,
          CCB Noise.vst3, CCB Delay.vst3, CCB Crush.vst3
  AU/     les mêmes en .component (Mac seulement)
```

Un plugin = un fichier, jamais de doublon. Pour mettre à jour, il suffit de recopier par-dessus.

*Version en cours de test (avant qu'elle arrive sur `main`)* : https://github.com/YoY-coder/CCB/actions > la ligne la plus
haute avec une **coche verte** > tout en bas, rubrique **Artifacts** > `CCB-Windows` ou `CCB-macOS`. Même dossier `CCB` à l'intérieur.

Passe ensuite à « Installer les plugins ».

---

## Chemin B : compiler soi-même

La compilation produit **tous** les plugins d'un coup.

### Windows (Visual Studio 2022)

**À installer une seule fois :**

1. **Visual Studio 2022 Community** (gratuit) : https://visualstudio.microsoft.com/fr/vs/community/
   Pendant l'installation, coche la case **« Développement Desktop en C++ »**. C'est elle qui apporte le compilateur et CMake. Laisse le reste par défaut.
2. **Git pour Windows** : https://git-scm.com/download/win (installation par défaut, « Next » partout).

**Compiler :**

1. Ouvre le menu Démarrer, tape **« Developer PowerShell for VS 2022 »** et lance-le.
2. Copie-colle ces commandes, une par une (Entrée après chacune) :

```bash
cd $HOME\Documents
```

```bash
git clone https://github.com/YoY-coder/CCB.git
```

```bash
cd CCB
```

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
```

La première fois, cette étape télécharge JUCE : compte 2 à 5 minutes.

```bash
cmake --build build --config Release
```

La compilation prend 5 à 15 minutes la première fois.

3. Les plugins sont ici (un dossier par plugin, même modèle pour les sept) :
   - `Documents\CCB\build\plugins\CCBTape\CCBTape_artefacts\Release\VST3\CCB Tape.vst3`
   - `Documents\CCB\build\plugins\CCBDistortion\CCBDistortion_artefacts\Release\VST3\CCB Distortion.vst3`
   - `Documents\CCB\build\plugins\CCBComp\CCBComp_artefacts\Release\VST3\CCB Comp.vst3`
   - `Documents\CCB\build\plugins\CCBNoise\CCBNoise_artefacts\Release\VST3\CCB Noise.vst3`
   - `Documents\CCB\build\plugins\CCBCrush\CCBCrush_artefacts\Release\VST3\CCB Crush.vst3`

4. Facultatif, vérifier que tout va bien (doit finir par `100% tests passed`) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

*Variante avec l'interface de Visual Studio* : après la commande `cmake -S . -B build ...`, double-clique sur `build\CCB.sln`. En haut, choisis **Release**, puis menu **Générer > Générer la solution**.

**Mettre à jour plus tard** (quand le code a changé sur GitHub), dans le dossier `CCB` :

```bash
git pull
```

```bash
cmake --build build --config Release
```

### macOS (Xcode)

**À installer une seule fois :**

1. **Xcode** depuis l'App Store (gratuit, gros téléchargement). Lance-le une fois et accepte la licence.
2. Ouvre l'app **Terminal** (Applications > Utilitaires) et installe les outils en ligne de commande :

```bash
xcode-select --install
```

3. **CMake** : télécharge la version « macOS 10.13 or later » (`.dmg`) sur https://cmake.org/download/, glisse CMake dans Applications, puis dans le Terminal :

```bash
sudo "/Applications/CMake.app/Contents/bin/cmake-gui" --install
```

(Il demande ton mot de passe de session Mac : c'est normal, il ajoute la commande `cmake`.)

**Compiler**, dans le Terminal :

```bash
cd ~/Documents
```

```bash
git clone https://github.com/YoY-coder/CCB.git
```

```bash
cd CCB
```

```bash
cmake -S . -B build -G Xcode
```

```bash
cmake --build build --config Release
```

Les plugins sont ici (binaire universel Intel + Apple Silicon), en VST3 et en Audio Unit (AU) :
- `~/Documents/CCB/build/plugins/CCBTape/CCBTape_artefacts/Release/VST3/CCB Tape.vst3`
- `~/Documents/CCB/build/plugins/CCBTape/CCBTape_artefacts/Release/AU/CCB Tape.component`
- `~/Documents/CCB/build/plugins/CCBDistortion/CCBDistortion_artefacts/Release/VST3/CCB Distortion.vst3`
- `~/Documents/CCB/build/plugins/CCBDistortion/CCBDistortion_artefacts/Release/AU/CCB Distortion.component`
- et de même pour `CCBComp`, `CCBNoise` et `CCBCrush`, par exemple
  `~/Documents/CCB/build/plugins/CCBCrush/CCBCrush_artefacts/Release/VST3/CCB Crush.vst3` et
  `~/Documents/CCB/build/plugins/CCBCrush/CCBCrush_artefacts/Release/AU/CCB Crush.component`

Facultatif, vérifier que tout va bien (doit finir par `100% tests passed`) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

*Variante avec l'interface d'Xcode* : après `cmake -S . -B build -G Xcode`, ouvre `build/CCB.xcodeproj`, choisis la cible **CCBCrush_VST3** (ou **CCBCrush_AU**, **CCBTape_VST3**...), puis menu **Product > Build For > Running**.

**Mettre à jour plus tard** :

```bash
git pull
```

```bash
cmake --build build --config Release
```

---

## Installer les plugins

Ferme Ableton Live avant de copier.

### Windows

1. Ouvre l'Explorateur et va dans `C:\Program Files\Common Files\VST3`
   (colle ce chemin dans la barre d'adresse de l'Explorateur).
2. Copie-y **tout le contenu** du dossier `CCB\VST3` du zip (les sept dossiers `CCB … .vst3`). Si Windows demande de remplacer, réponds **Remplacer** (c'est la mise à jour). Windows demande une autorisation d'administrateur : accepte.

### macOS

1. Dans le Finder, menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/VST3`
   (si le dossier `VST3` n'existe pas, crée-le).
2. Copie-y **tout le contenu** du dossier `CCB/VST3` du zip (les sept `CCB … .vst3`). Si le Finder demande, choisis **Remplacer**.
3. Pour les versions Audio Unit : **Aller > Aller au dossier…** `~/Library/Audio/Plug-Ins/Components` et copie-y le contenu du dossier `CCB/AU`.
   (VST3 ou AU, c'est le même son : l'un des deux suffit.)
4. **Seulement si tu les as téléchargés depuis GitHub (chemin A)** : macOS bloque les fichiers téléchargés qui ne viennent pas d'un développeur payant. Ouvre le Terminal et colle :

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CCB*.vst3 ~/Library/Audio/Plug-Ins/Components/CCB*.component
```

Sans ces commandes, Ableton dira que le plugin « n'a pas pu être chargé ».

---

## Faire apparaître les plugins CCB dans Ableton Live

1. Lance Ableton Live.
2. Ouvre les réglages :
   - Windows : **Options > Préférences** ;
   - Mac : **Live > Réglages** (ou **Préférences** selon la version).
3. Onglet **Plug-ins** (ou « Plug-Ins »).
4. Active **« Utiliser les dossiers système des plug-ins VST3 »** (Use VST3 Plug-in System Folders).
   Sur Mac, pour les versions AU, active aussi **« Utiliser les Audio Units »** (Use Audio Units).
5. Clique sur **Rescanner** (Rescan) et attends la fin du scan.
6. Dans le navigateur à gauche, catégorie **Plug-ins** : ouvre le dossier **CCB**. les sept plugins (**Tape**, **Distortion**, **Filter**, **Comp**, **Noise**, **Delay**, **Crush**) sont dedans
   (sur Mac, ils apparaissent sous VST3 et sous Audio Units).
7. Glisse le plugin sur une piste de synthé (ou double-clique dessus avec la piste sélectionnée).
8. Clique sur la petite clé à molette dans la barre de l'appareil pour ouvrir la fenêtre du plugin.

Si un plugin n'apparaît pas :
- vérifie que le dossier copié s'appelle bien `CCB Crush.vst3` (ou `CCB Tape.vst3`…) et qu'il est directement dans le dossier `VST3` (pas dans un sous-dossier `CCB` ou `VST3` issu du zip) ;
- sur Mac, relance la commande `xattr` ci-dessus, puis **Rescanner** ;
- en dernier recours, maintiens **Alt** (Windows) ou **Option** (Mac) en cliquant sur **Rescanner** : Ableton refait un scan complet.

---

## Les gestes communs à tous les plugins CCB

Tous les plugins ont la même disposition : en haut le nom, les **icônes de mode** et le bouton **...** ; au centre un **grand écran** qui se règle à la souris ; dessous les **valeurs clés en grand** et **une rangée de potards** (6 au maximum).

- **Glisser dans l'écran** règle les paramètres essentiels (l'écran rappelle lesquels en bas, et les affiche près du curseur).
- **Maj (Shift) + glisser** : réglage fin, partout (écran, potards, valeurs).
- **Double-clic** : retour à la valeur par défaut, partout.
- **Survol** d'un potard : sa valeur s'affiche. **Clic sur une valeur en néon** : la taper au clavier (Entrée pour valider, Échap pour annuler).
- **...** (en haut à droite) ouvre le **tiroir** : les réglages secondaires, et toujours **Output**, **Bypass**, **RND** et **Amount**. Il est fermé par défaut.
- **RND** est aussi en petit dans le coin de l'écran.
- La fenêtre s'agrandit par le coin en bas à droite (de 60 % à 250 %), tout grandit ensemble. Sa taille et l'ouverture du tiroir sont gardées avec le projet.

---

## Premier essai avec CCB Tape : quoi écouter

1. Mets un synthé bien propre (une nappe en dents de scie, par exemple) et ajoute CCB Tape. Lance la lecture.
2. L'écran montre une platine : les bobines tournent et ton son s'**imprime sur la bande** à la tête de lecture, puis défile vers la bobine de droite.
3. **Glisse dans l'écran** : vers la droite = plus de **Drive** (la forme d'onde rougeoie, le son s'épaissit, le volume reste à peu près le même grâce à Auto Gain) ; vers le haut = plus de **Wow** (la bande ondule, les bobines tournent de façon irrégulière). Maj = réglage fin, double-clic = valeurs par défaut.
4. Les valeurs **DRIVE** et **WOW** sont écrites en grand sous l'écran : clique dessus pour les taper.
5. Les icônes **7.5 / 15 / 30 IPS** en haut : 7.5 = sombre, grave gonflé ; 15 = neutre ; 30 = ouvert.
6. Potards : **Tone** (plus sombre / plus brillant), **Flutter** (tremblement rapide), **Hiss** (souffle, à doser très bas), **Mix**.
7. Le tiroir **...** (en haut à droite) : **Wow Rate**, **Stereo Drift**, **Auto Gain**, **Oversampling**, **Output**, **Bypass**, **RND** + **Amount**.

Bon à savoir :
- **Oversampling** 1x = aucun délai. 2x / 4x = environ 1 ms de délai, compensé automatiquement par Ableton. Change-le à l'arrêt : un petit clic est possible au moment du changement.
- La taille de la fenêtre (coin en bas à droite), l'ouverture du tiroir et tous les réglages sont enregistrés avec le projet.

---

## Premier essai avec CCB Distortion : quoi écouter

1. Mets un synthé bien propre (nappe ou basse) et ajoute CCB Distortion. Lance une boucle.
2. L'écran montre la **courbe de transfert** (comment ton son est déformé) ; en fond, l'oscilloscope de la sortie ; les deux points suivent ton signal sur la courbe.
3. **Glisse dans l'écran** : vers la droite = plus de **Drive** ; vers le haut = plus de **Character** (courbe plus franche) ; **Alt + glisser** = **Bias** (la courbe se décentre : harmoniques paires, plus de chaleur). Maj = fin, double-clic = défaut.
4. Les icônes en haut changent le **mode** : **Soft** (rond), **Tube** (chaud), **Diode** (pédale), **Fuzz** (gros grain), **Fold** (métallique). Chaque icône montre la vraie forme de sa courbe. Aucun clic au changement.
5. Potards : **Drive**, **Character**, **Tight** (vers 150 Hz sur une basse : le bas reste net), **Tone**, **Mix** (à 50 % : mélange propre).
6. Tiroir **...** : **Bias**, **Downsample** (salit le haut du spectre), **Lowpass**, **Auto Gain** (coupe-le : le volume monte avec le drive), **Oversampling**, **Output**, **Bypass**, **RND** + **Amount**.

Bon à savoir :
- Écoute à volume modéré : Fuzz et Fold poussés, Auto Gain coupé, peuvent être agressifs.
- **Oversampling** : 4x par défaut. 1x = aucun délai ; 2x à 8x = 1 à 1,5 ms de délai, compensé par Ableton. Change-le à l'arrêt.

---

## Premier essai avec CCB Comp : quoi écouter

Prends une nappe de synthé ou une boucle avec du grave et des attaques.

1. **À gauche de l'écran, le vu-mètre** : par défaut la réduction de gain (**GR**) ; les boutons **IN** / **OUT** dessous affichent les niveaux d'entrée / sortie.
2. **À droite, la courbe entrée → sortie** : le **point rond** est le seuil. Glisse-le **à gauche / à droite** = **Threshold**. Glisse **la partie de la courbe au-dessus du seuil** vers le haut / le bas = **Ratio** (en FET, il se cale sur 4 / 8 / 12 / 20). Le **point blanc** montre ton signal en direct ; en fond, l'historique de la compression défile.
3. **THRESHOLD** et **RATIO** sont aussi écrits en grand sous l'écran : clique pour les taper.
4. Les icônes en haut : **OPTO** (lent et doux, release en deux temps), **VCA** (précis, « colle » de bus), **FET** (attaque éclair, grain). En FET apparaît le bouton **ALL BUTTONS** : avec **Mix** vers 40–60 %, compression parallèle agressive.
5. Potards : **Attack**, **Release** (leurs temps changent selon le modèle), **Color** (saturation du modèle), **Makeup**, **Mix**.
6. Tiroir **...** : **Knee**, **Detect**, **Auto Release** (grisés hors VCA, ils gardent leur valeur), **SC HPF** (vers 100 Hz si la basse fait tout pomper), **Link**, **Auto Makeup**, **Output**, **Bypass**, **RND** + **Amount**.

Bon à savoir :
- CCB Comp a une latence fixe de ~1 ms (49 échantillons), compensée automatiquement par Ableton.
- Changer de modèle pendant la lecture ne fait pas de clic (fondu de 30 ms).

---

---

## Premier essai avec CCB Noise : quoi écouter

CCB Noise ajoute une couche de bruit « vivant » (vinyle, bande, secteur, radio…) qui respire avec ton synthé.

**Préparer**

1. Mets un synthé qui joue des notes courtes avec des silences (arpège, accords piqués), ajoute **CCB Noise** et **lance la lecture** : avec **Stop w/ transport** (allumé par défaut, dans le tiroir), le bruit est coupé tant qu'Ableton est à l'arrêt.
2. À gauche de l'écran, deux **cartes** : **Slot A** (Vinyl, -30 dB) et **Slot B** (coupé).

**Les cartes**

- **Glisse verticalement sur une carte** : son niveau (Maj = fin, double-clic = défaut). Le niveau est écrit en grand sur la carte (clique dessus pour le taper).
- **Flèches**, **molette** ou **clic sur l'icône** : change le type (Vinyl, Tape Hiss, Cassette, Hum, Radio, Digital, White, Pink, Brown).
- **Clic droit** : allume / coupe le slot.
- **Clic** sur la carte : ouvre ses réglages détaillés (**Texture**, **Age**, **HP**, **LP**, **Width**, **Env Follow**) dans un petit panneau. Clique à nouveau sur la carte ou sur **X** pour le fermer.

**Faire respirer le bruit avec le synthé**

À droite, l'oscilloscope : en cyan le volume de ton synthé, en vert celui du bruit, la ligne rose pointillée est le seuil (**Threshold**), à déplacer à la souris.

1. **Env Amount** (le potard mis en valeur) à **+100 %** : le bruit n'existe que quand le synthé joue. À **-100 %** : il remplit les silences et s'efface quand le synthé joue. À **0 %** : bruit constant.
2. **Floor** : pour que le bruit ne disparaisse jamais complètement. **Attack** / **Release** : vitesse de la respiration.
3. Tiroir **...** : **Det. HPF**, **Sensitivity**, **Env > Tone** (le bruit s'éclaircit quand le synthé joue), **Dry**, **Detect** (Sum / Max), **Hum** (50 / 60 Hz), **Noise Only** (bruit seul, pour régler), **Stop w/ transport**, **Output**, **Bypass**, **RND** + **Amount**.

Bon à savoir : aucun délai ajouté et très peu de calcul.

---

## Premier essai avec CCB Crush : quoi écouter

CCB Crush est un bitcrusher qui se règle presque entièrement à la souris, dans le grand écran du milieu.

**Le pad**

1. Mets un synthé bien propre (nappe, basse ou arpège) et ajoute **CCB Crush**. Lance une boucle.
2. Dans l'écran, la ligne pâle est ton son d'origine, la ligne néon blanche le son crushé.
3. Attrape le **point lumineux** :
   - vers la **gauche** = moins d'échantillons par seconde (**Rate**, de 200 Hz à la fréquence d'Ableton) : le son devient métallique, « vieux numérique » ;
   - vers le **bas** = moins de bits (**Bits**, de 24 à 1) : le son devient granuleux, puis cassé.
   La ligne néon devient un escalier, et l'écran lui-même se dégrade (gros pixels, paliers de couleur, lignes de balayage).
4. **Shift + glisser** : réglage fin. **Double-clic** dans l'écran : retour au réglage par défaut (12 bits, 22 kHz).
5. Les valeurs sont écrites en grand sous l'écran (« 12.0 BIT · 22.0 kHz »). **Clique sur une valeur** pour la taper au clavier
   (ex. `8`, ou `8k` / `8000` pour le rate), puis Entrée.

**Trois réglages types**

- **Patine vintage** : mode **SAMPLER**, ~12 bits, ~26 kHz, Alias 20 %, Drive +4 dB. Le son reste propre mais prend la couleur d'un vieux sampler.
- **Téléphone / vieux numérique** : mode **µ-LAW**, ~8 bits, ~8 kHz.
- **Destruction** : ~2 à 3 bits, ~1 kHz, Alias 100 %, Drive +12 dB, et un peu de **Gate** (dans le tiroir) pour couper le grésillement dans les silences.

**Les cinq potards**

- **Drive** : pousse l'entrée (0 à +24 dB) avec une saturation douce, pour attaquer le crush plus fort.
- **Alias** : 0 % = crush « lisse », filtré comme un vieux convertisseur ; 100 % = escaliers et repliement métallique bruts.
- **Jitter** : l'horloge devient instable, le numérique devient sale et organique. Le point tremble et l'écran « glitche ».
- **Wander** : le point dérive lentement tout seul autour de ton réglage (on voit un point fantôme relié par un fil). Le crush respire.
- **Mix** : dosage entre le son d'origine et le son crushé.

**Le tiroir « ⋯ »** (en haut à droite) : **Spread** (crush stéréo large), **Dither** (grain plus « bruit » que « distorsion »),
**Gate**, **Output**, **Bypass**, et **RND** avec son **Amount** (RND est aussi en petit dans le coin de l'écran).

**Bon à savoir**

- Le volume est compensé automatiquement : baisser les bits ou monter le Drive change le caractère, pas le niveau.
- **RND** : à Amount moyen, Bits restent entre 6 et 14 et Rate entre 4 et 22 kHz ; à Amount élevé, jusqu'à 2 bits et 500 Hz. Output, Bypass et Gate ne bougent jamais.
- Les trois modes (icônes au-dessus de l'écran) changent sans clic, en fondu. Bouger le point ou automatiser Bits / Rate ne fait pas de clic non plus.
- Le réglage en Hz et en bits donne le même son que le projet soit à 44,1, 48, 96 ou 192 kHz.
- Aucun délai ajouté, très peu de calcul. La taille de la fenêtre, l'ouverture du tiroir et tous les réglages sont enregistrés avec le projet.
- Dans l'automation d'Ableton, Rate va de 200 Hz à 192 kHz : tout ce qui dépasse la fréquence du projet revient à « pas de réduction de rate ».

---

## Premier essai avec CCB Filter : quoi écouter

Par défaut, le filtre est presque neutre (coupe-bas à 20 Hz, coupe-haut à 20 kHz, mode Ladder). Le coupe-bas (HP) et le coupe-haut (LP) se règlent **uniquement avec leurs nœuds**, dans l'écran.

1. Mets un synthé riche (dents de scie) ou une boucle de batterie, ajoute CCB Filter.
2. Attrape le nœud **LP** (rose) et glisse-le vers la gauche jusqu'à ~1 kHz : le son s'assombrit.
3. Glisse-le **vers le haut** : la résonance monte, un pic chante sur la coupure.
4. **Molette** sur le nœud : la pente change en continu (6 à 72 dB/oct). **Clic droit** : allume / éteint ce filtre.
5. La fréquence de chaque nœud est écrite en néon juste en dessous : **clique dessus pour la taper** (ex. `120`, `2k`), ou glisse dessus pour la régler.
6. Icônes en haut : **Ladder** (rond, chaud), **Diode** (acide, nasillard), **Clean** (découpe propre).
7. Potards : **Drive** (le filtre sature), **Drift** et **Spread** (élargissent et font vivre l'image stéréo), **Mix**.
8. Tiroir **...** : **Res Comp** (à 100 % le grave reste quand la résonance monte), **Auto Gain**, **Analyseur** (on/off), **Oversampling**, **Output**, **Bypass**, **RND** + **Amount**.

Bon à savoir :
- **Oversampling** 1x = aucun délai. 2x (par défaut) et 4x = environ 1 ms de délai, compensé par Ableton. Change-le plutôt à l'arrêt.
- Résonance à 100 % avec Drive au maximum : ça peut devenir fort. Un limiteur de sécurité évite les explosions, mais baisse **Output** si besoin.

---

## Premier essai avec CCB Delay : quoi écouter

![CCB Delay](ccb_delay.png)

CCB Delay est un écho « à bande » usé : chaque répétition est un peu plus sombre (ou plus fine), plus saturée, plus tremblante que la précédente. Presque tout se règle **directement sur l'écran**.

**Préparer**

1. Mets un synthé qui joue des notes courtes avec des silences (arpège, accords piqués), ajoute **CCB Delay** et lance la lecture.
2. Par défaut : temps **1/8 D** (croche pointée) synchronisé au tempo d'Ableton, Feedback 35 %, Age 25 %, Mix 25 %.

**Lire l'écran**

- La barre blanche à gauche, **DRY**, c'est ton son. Chaque barre rose à droite est une **répétition** : sa hauteur est son volume réel, et elles s'estompent vers la droite.
- Les traits fins verticaux sont la **grille de tempo** (temps et mesures d'Ableton).
- Les barres bougent avec la musique : elles pulsent quand les répétitions sonnent.

**Régler à la souris**

1. Attrape la **poignée ronde** (sur la première répétition) :
   - glisse **à gauche / à droite** : le temps change, et il **s'aimante sur la grille** (l'étiquette affiche la division, par ex. « 1/8 D », « 1/4 T ») ;
   - glisse **vers le haut / le bas** : le **feedback** (le nombre de répétitions). La ligne pointillée montre la hauteur de la répétition suivante.
   - maintiens **Maj (Shift)** en glissant pour un réglage fin ; **double-clic** sur la poignée = valeurs par défaut.
2. Clique sur l'étiquette **SYNC 1/8 D** en haut à gauche de l'écran : le temps passe en **millisecondes** (FREE), et inversement.
3. Les 6 potards du bas font la même chose que l'écran (ils restent synchronisés) : **Time**, **Feedback**, **Tone**, **Age**, **Width**, **Mix**.

**Écouter**

1. **Tone** à gauche : les répétitions deviennent de plus en plus sombres (les barres virent à l'orange). À droite : de plus en plus fines, jusqu'au son de téléphone (barres plus minces, plus pâles).
2. **Age** de 0 à 100 % : la bande s'use. Les répétitions pleurent (wow & flutter), saturent, perdent leurs aigus, un léger souffle apparaît. À l'écran, les barres deviennent floues et tremblantes.
3. **Feedback** au-delà de 100 % (« SELF-OSC » s'affiche) : l'écho s'entretient tout seul et part en auto-oscillation, mais le niveau reste toujours contenu. Redescends sous 100 % pour le laisser s'éteindre.
4. Les **trois icônes** au-dessus de l'écran choisissent le mode :
   - **STEREO** : gauche et droite répètent ensemble ;
   - **PING-PONG** : les répétitions rebondissent de gauche à droite (barres au-dessus = gauche, en dessous = droite) ;
   - **M-S** : le centre (Mid, rose) et les côtés (Side, cyan) ont leurs propres échos. Le potard **Width** devient **M/S Focus** : à -100 seuls les échos du centre, à +100 seuls ceux des côtés (très larges, ils disparaissent si on écoute en mono).
5. **Mix** : jusqu'à 50 %, le son sec reste à plein volume et on ajoute de l'écho ; au-delà, le sec baisse.

**Le tiroir « ⋯ »** (en haut à droite) contient les réglages secondaires :

- **Offset** : décale la droite par rapport à la gauche (ou le Side par rapport au Mid) pour élargir et faire swinguer les échos. Une petite poignée en losange apparaît alors sur l'écran.
- **Ducking** : les répétitions se font discrètes pendant que tu joues et remontent dans les silences. Idéal sur un lead.
- **Time change** : **Tape** (par défaut) = quand tu changes le temps, la bande glisse et le pitch varie (« piou »), comme un vrai écho à bande. **Jump** = passage propre au nouveau temps, sans effet de pitch.
- **Ping-pong start** : côté de la première répétition en Ping-Pong.
- **Output**, **Bypass**, et **RND** avec **Amount** : tirage de réglages musicaux (feedback 15–75 %, au-delà seulement avec un Amount élevé ; mix 10–40 % ; en Sync seulement des divisions musicales). Output et Bypass ne bougent jamais.

**Bon à savoir**

- Aucun délai ajouté (latence 0). Le tempo est lu dans Ableton à chaque instant : si le tempo change, l'écho suit (en glissant en mode Tape).
- Si Ableton ne transmet pas de tempo (rare), le plugin utilise 120 BPM ; le pied de page de la fenêtre indique « tempo … (hôte) » ou « (défaut) ».
- Les répétitions continuent après l'arrêt de ton son : c'est normal, Ableton laisse la « queue » de l'écho se terminer.
- La taille de la fenêtre (coin en bas à droite), l'état du tiroir et tous les réglages sont enregistrés avec le projet.
