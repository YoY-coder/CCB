# Installer les plugins CCB (Tape, Distortion) et les utiliser dans Ableton Live

Il y a deux chemins :

- **Chemin A, le plus simple** : télécharger les plugins déjà compilés par GitHub. Rien à installer à part les plugins.
- **Chemin B** : compiler toi-même sur ton ordinateur (Visual Studio 2022 sur Windows, Xcode sur Mac). Utile pour modifier le code.

Dans les deux cas, on finit par la partie « Installer » puis « Ableton ».

---

## Chemin A : télécharger les plugins compilés

1. Va sur https://github.com/YoY-coder/CCB/actions (connecte-toi à GitHub).
2. Clique sur la ligne la plus haute qui a une **coche verte** (la dernière compilation réussie).
3. Descends tout en bas de la page, rubrique **Artifacts**.
4. Clique sur :
   - `CCB-plugins-Windows` si tu es sur Windows ;
   - `CCB-plugins-macOS` si tu es sur Mac (fonctionne sur Mac Intel et Apple Silicon).
5. Un fichier `.zip` se télécharge. Double-clique dessus pour le décompresser : tu obtiens **`CCB Tape.vst3`** et **`CCB Distortion.vst3`**
   (sur Mac, en plus, les versions Audio Unit **`CCB Tape.component`** et **`CCB Distortion.component`**).

Passe ensuite à « Installer les plugins ».

---

## Chemin B : compiler soi-même

Une seule compilation fabrique **tous** les plugins de la suite.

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

3. Les plugins sont ici :
   - `Documents\CCB\build\plugins\CCBTape\CCBTape_artefacts\Release\VST3\CCB Tape.vst3`
   - `Documents\CCB\build\plugins\CCBDistortion\CCBDistortion_artefacts\Release\VST3\CCB Distortion.vst3`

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

Facultatif, vérifier que tout va bien (doit finir par `100% tests passed`) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

*Variante avec l'interface d'Xcode* : après `cmake -S . -B build -G Xcode`, ouvre `build/CCB.xcodeproj`, choisis la cible **CCBDistortion_VST3** (ou **CCBDistortion_AU**, **CCBTape_VST3**...), puis menu **Product > Build For > Running**.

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
2. Copie-y les dossiers **`CCB Tape.vst3`** et **`CCB Distortion.vst3`** entiers. Windows demande une autorisation d'administrateur : accepte.

### macOS

Ableton Live lit le VST3 **ou** l'AU : installe le VST3 (recommandé, mêmes projets que sur Windows). L'AU sert surtout à Logic et GarageBand.

1. Dans le Finder, menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/VST3`
   (si le dossier `VST3` n'existe pas, crée-le).
2. Copie-y **`CCB Tape.vst3`** et **`CCB Distortion.vst3`**.
3. Pour les versions Audio Unit : **Aller > Aller au dossier…** `~/Library/Audio/Plug-Ins/Components` et copie-y les deux fichiers **`.component`**.
   (VST3 ou AU, c'est le même son : l'un des deux suffit.)
4. **Seulement si tu les as téléchargés depuis GitHub (chemin A)** : macOS bloque les fichiers téléchargés qui ne viennent pas d'un développeur payant. Ouvre le Terminal et colle :

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CCB*.vst3 ~/Library/Audio/Plug-Ins/Components/CCB*.component
```

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"CCB Tape.component" ~/Library/Audio/Plug-Ins/Components/"CCB Noise.component"
```

(Si tu n'as installé qu'un des deux formats, le Terminal affiche « No such file » pour l'autre : ce n'est pas grave.)

Sans cette commande, Ableton dira que le plugin « n'a pas pu être chargé ».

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
6. Dans le navigateur à gauche, catégorie **Plug-ins** : ouvre le dossier **CCB**. **CCB Tape** et **CCB Distortion** sont dedans
   (sur Mac, ils apparaissent sous VST3 et sous Audio Units).
7. Glisse le plugin sur une piste de synthé (ou double-clique dessus avec la piste sélectionnée).
8. Clique sur la petite clé à molette dans la barre de l'appareil pour ouvrir la fenêtre du plugin.

Si un plugin n'apparaît pas :
- vérifie que le dossier copié s'appelle bien `CCB Tape.vst3` (ou `CCB Distortion.vst3`) et qu'il est directement dans le dossier `VST3` (pas dans un sous-dossier issu du zip) ;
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
