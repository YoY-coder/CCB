# Installer les plugins CCB (Tape, Distortion, Comp, Noise, Crush) et les utiliser dans Ableton Live

Il y a deux chemins :

- **Chemin A, le plus simple** : télécharger les plugins déjà compilés par GitHub. Rien à installer à part les plugins.
- **Chemin B** : compiler toi-même sur ton ordinateur (Visual Studio 2022 sur Windows, Xcode sur Mac). Utile pour modifier le code.

Dans les deux cas, on finit par « Installer » puis « Ableton ».

Formats :
- **Windows** : VST3.
- **Mac** : VST3 **et** AU (Audio Unit). Ableton Live sait lire les deux ; un seul suffit. Logic Pro et GarageBand n'utilisent que l'AU.

---

## Chemin A : télécharger les plugins compilés

1. Va sur https://github.com/YoY-coder/CCB/actions (connecte-toi à GitHub).
2. Clique sur la ligne la plus haute qui a une **coche verte** (la dernière compilation réussie).
3. Descends tout en bas de la page, rubrique **Artifacts**.
4. Clique sur :
   - `CCB-plugins-Windows` si tu es sur Windows ;
   - `CCB-plugins-macOS` si tu es sur Mac (fonctionne sur Mac Intel et Apple Silicon).
5. Un fichier `.zip` se télécharge. Double-clique dessus pour le décompresser : tu obtiens un dossier `.vst3` par plugin
   (**`CCB Tape.vst3`**, **`CCB Distortion.vst3`**, **`CCB Comp.vst3`**, **`CCB Noise.vst3`**, **`CCB Crush.vst3`**)
   et, sur Mac, en plus, les versions Audio Unit (**`CCB Tape.component`**, … **`CCB Crush.component`**).

Passe ensuite à « Installer les plugins ».

---

## Chemin B : compiler soi-même

La compilation produit **tous** les plugins d'un coup (Tape et Filter).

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

3. Les plugins sont ici (un dossier par plugin, même modèle pour les cinq) :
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
2. Copie-y les dossiers **`CCB Tape.vst3`**, **`CCB Distortion.vst3`**, **`CCB Comp.vst3`**, **`CCB Noise.vst3`** et **`CCB Crush.vst3`** entiers. Windows demande une autorisation d'administrateur : accepte.

### macOS

1. Dans le Finder, menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/VST3`
   (si le dossier `VST3` n'existe pas, crée-le).
2. Copie-y les cinq dossiers **`CCB … .vst3`** (Tape, Distortion, Comp, Noise, Crush).
3. Pour les versions Audio Unit : **Aller > Aller au dossier…** `~/Library/Audio/Plug-Ins/Components` et copie-y les fichiers **`.component`**.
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
6. Dans le navigateur à gauche, catégorie **Plug-ins** : ouvre le dossier **CCB**. **CCB Tape**, **CCB Distortion**, **CCB Comp**, **CCB Noise** et **CCB Crush** sont dedans
   (sur Mac, ils apparaissent sous VST3 et sous Audio Units).
7. Glisse le plugin sur une piste de synthé (ou double-clique dessus avec la piste sélectionnée).
8. Clique sur la petite clé à molette dans la barre de l'appareil pour ouvrir la fenêtre du plugin.

Si un plugin n'apparaît pas :
- vérifie que le dossier copié s'appelle bien `CCB Crush.vst3` (ou `CCB Tape.vst3`…) et qu'il est directement dans le dossier `VST3` (pas dans un sous-dossier issu du zip) ;
- sur Mac, relance la commande `xattr` ci-dessus, puis **Rescanner** ;
- en dernier recours, maintiens **Alt** (Windows) ou **Option** (Mac) en cliquant sur **Rescanner** : Ableton refait un scan complet.

---

## Premier essai avec CCB Tape : quoi écouter

1. Mets un synthé bien propre (une nappe en dents de scie, par exemple) et ajoute CCB Tape.
2. **Drive** de 0 à 80 % : le son s'épaissit et s'arrondit, le volume reste à peu près le même grâce à **Auto Gain**.
3. **Speed** : 7.5 = sombre, grave gonflé ; 15 = neutre ; 30 = ouvert.
4. **Wow** à 40 %, **Rate** entre 0.4 et 0.8 Hz : la hauteur ondule lentement, de façon irrégulière.
5. **Drift** : l'image stéréo devient plus large et plus floue.
6. **Hiss** : souffle de bande, à doser très bas.
7. **RND** avec **Amount** à 30 % : petites variations autour du réglage. À 100 % : tirage complet.

Bon à savoir :
- **Oversampling** 1x = aucun délai. 2x / 4x = environ 1 ms de délai, compensé automatiquement par Ableton, et une saturation plus propre dans les aigus. Change-le à l'arrêt : un petit clic est possible au moment du changement.
- La taille de la fenêtre (coin en bas à droite) et tous les réglages sont enregistrés avec le projet.

---

## Premier essai avec CCB Distortion : quoi écouter

1. Mets un synthé bien propre (nappe ou basse) et ajoute CCB Distortion. Lance une boucle.
2. **Drive** de 0 à 60 % : le son gagne du grain sans devenir plus fort (**Auto Gain**). Coupe **AUTO GAIN** : là, le volume monte avec le drive.
3. Change de **Mode** pendant la lecture : **Soft** (rond), **Tube** (chaud), **Diode** (pédale d'overdrive), **Fuzz** (gros grain), **Fold** (métallique). Aucun clic. L'écran au centre montre la forme de la courbe ; les deux points suivent ton signal.
4. **Character** : à gauche la courbe est plus ronde, à droite plus franche.
5. **Tight** vers 150 Hz sur une basse : le bas reste net, seul le médium sature.
6. **Bias** vers +50 en mode Soft : plus de chaleur (harmoniques paires).
7. **Mix** à 50 % : mélange propre, sans son « creux ».
8. **Downsample** vers 40 % : le haut du spectre se salit. **Tone** et **Lowpass** pour adoucir.
9. **RND** avec **Amount** à 30 %, puis à 100 % (à 100 %, le drive peut aller à fond).
10. Automatise **Drive** dans Ableton : aucun clic.

Bon à savoir :
- Écoute à volume modéré : Fuzz et Fold poussés, Auto Gain coupé, peuvent être agressifs.
- **Oversampling** : 4x par défaut. 1x = aucun délai ; 2x à 8x = 1 à 1,5 ms de délai, compensé par Ableton. Change-le à l'arrêt.
- La taille de la fenêtre et tous les réglages sont enregistrés avec le projet.

---

## Premier essai avec CCB Comp : quoi écouter

Prends une nappe de synthé ou une boucle avec du grave et des attaques.

1. **Le vu-mètre** (au centre) montre par défaut la réduction de gain (**GR**) : au repos l'aiguille est sur 0, plus elle part à gauche, plus ça compresse. Les boutons **IN** / **OUT** affichent les niveaux d'entrée / sortie. À droite, l'**historique** montre la compression « respirer » sur ~4 secondes.
2. **VCA** (par défaut) : baisse **Threshold** jusqu'à voir 3 à 6 dB de réduction. **Ratio** 2:1 à 4:1, **Attack** ~10 ms, **Release** ~100–300 ms ou **AUTO REL** : c'est la « colle » de bus. Monte **SC HPF** vers 100 Hz si la basse fait tout pomper.
3. **OPTO** : même réglage de Threshold. Le son devient plus lent et plus doux ; après une longue phrase très compressée, remarque que l'aiguille revient en deux temps (vite, puis lentement).
4. **FET** : choisis le ratio avec les boutons **4 / 8 / 12 / 20**. Attack très rapide : le grain et la présence arrivent. Essaie **ALL BUTTONS** avec **Mix** vers 40–60 % : compression parallèle agressive, pompage et distorsion.
5. **Color** : la saturation propre à chaque modèle (tube pour Opto, transformateur pour VCA, grain impair pour FET). 0 = presque propre.
6. **AUTO MAKEUP** : compense le volume perdu (estimation). Compare avec **BYPASS** pour juger à volume égal ; ajuste avec **Makeup** ou **Output**.
7. **RND** avec **Amount** à 30 % : petites variations. À 100 % : tirage complet, le modèle peut changer. All Buttons ne peut s'allumer qu'au-delà de 70 %.

Bon à savoir :
- Survole un potard pour voir sa valeur ; double-clic = valeur par défaut. Les temps d'Attack / Release s'affichent en ms selon le modèle choisi.
- Les réglages grisés ne servent pas dans le modèle actuel, mais gardent leur valeur pour quand tu reviens.
- CCB Comp a une latence fixe de ~1 ms (49 échantillons), compensée automatiquement par Ableton.
- Changer de modèle pendant la lecture ne fait pas de clic (fondu de 30 ms).
- La taille de la fenêtre (coin en bas à droite) et tous les réglages sont enregistrés avec le projet.

---

---

## Premier essai avec CCB Noise : quoi écouter

CCB Noise ajoute une couche de bruit « vivant » (vinyle, bande, secteur, radio…) qui respire avec ton synthé.

**Préparer**

1. Mets un synthé bien propre qui joue des notes courtes avec des silences entre elles (un arpège ou des accords piqués).
2. Ajoute **CCB Noise** sur la piste et ouvre sa fenêtre. Par défaut : slot A en **Vinyl** à -30 dB, slot B coupé.
3. **Lance la lecture dans Ableton** (barre d'espace). Important : avec le réglage par défaut **STOP W/ TRANSPORT** allumé, le bruit est coupé tant qu'Ableton est à l'arrêt. C'est voulu : pas de crépitement permanent quand tu ne joues pas. L'écran l'indique en rose (« transport à l'arrêt »).

**Écouter**

1. **NOISE ONLY** (allumé) : tu n'entends que le bruit, pour bien le régler. Rééteins-le ensuite.
2. Slot A, **Level** : de -45 dB (grain à peine perceptible) à -20 dB (texture bien présente).
3. **Texture** : plus de crackles. **Age** : disque plus usé (plus sombre, plus de pops).
4. Change le **Type** avec les flèches (ou clique sur le nom pour la liste) : Tape Hiss, Cassette, Hum, Radio, Digital, White, Pink, Brown. Le changement se fait sans clic.

**Faire respirer le bruit avec le synthé** (section Follower)

Regarde l'écran du haut : la courbe cyan est le volume de ton synthé, la courbe verte celle du bruit, la ligne rose pointillée le seuil (**Threshold**).

1. **Env Amount à +100 %** : le bruit n'existe que quand le synthé joue, il « respire » avec lui. Dans les silences, il disparaît.
2. **Env Amount à -100 %** : l'inverse. Le bruit remplit les silences (comme un vieux disque entre deux morceaux) et s'efface quand le synthé joue.
3. **Env Amount à 0 %** : bruit constant.
4. **Floor** : remonte-le (par exemple -20 dB) pour que le bruit ne disparaisse jamais complètement.
5. Si le bruit ne réagit pas assez, descends la ligne rose du seuil avec la souris (ou monte **Sensitivity**). S'il réagit trop, monte-la.
6. **Release** : temps que met le bruit à retomber (ou à revenir) après une note. 300 ms = naturel, 1 à 3 s = très lent.
7. **Env > Tone** à +60 % : le bruit s'éclaircit quand le synthé joue et s'assombrit dans les silences.

**Superposer deux bruits**

Allume le slot B (bouton **ON**), choisis **Hum** à -40 dB et éteins son **ENV FOLLOW** : le ronflement reste constant pendant que le vinyle du slot A suit le synthé.

**Bon à savoir**

- **Mix** : quantité de bruit ajoutée. Le son d'origine garde toujours son niveau. **Dry** permet de baisser le son d'origine.
- **Hum 50 Hz / 60 Hz** : 50 Hz pour un secteur européen, 60 Hz pour un son « américain » ou japonais.
- **RND** avec **Amount** à 30 % : petites variations autour du réglage. Au-delà de 70 %, les niveaux peuvent devenir plus extrêmes. Output, Dry, Bypass, Noise Only et Stop w/ Transport ne bougent jamais.
- Survole un potard pour voir sa valeur, double-clique pour revenir à la valeur par défaut. Le coin en bas à droite agrandit la fenêtre ; la taille et tous les réglages sont enregistrés avec le projet.
- Aucun délai ajouté, et très peu de calcul (moins de 1 % d'un cœur de processeur).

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
