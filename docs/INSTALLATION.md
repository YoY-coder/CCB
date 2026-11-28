# Installer les plugins CCB et les utiliser dans Ableton Live

Plugins disponibles : **CCB Tape** (bande magnétique) et **CCB Comp** (compresseur vintage).
Formats : **VST3** sur Windows et Mac, plus **AU** (Audio Unit) sur Mac.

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
   - `CCB-Comp-Windows` et/ou `CCB-Tape-Windows` si tu es sur Windows ;
   - `CCB-Comp-macOS` et/ou `CCB-Tape-macOS` si tu es sur Mac (fonctionne sur Mac Intel et Apple Silicon).
5. Un fichier `.zip` se télécharge. Double-clique dessus pour le décompresser. Dedans :
   - un dossier `VST3` qui contient **`CCB Comp.vst3`** (ou `CCB Tape.vst3`) ;
   - sur Mac seulement, un dossier `AU` qui contient **`CCB Comp.component`**.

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

3. Vérifie que tout fonctionne (facultatif, 1 minute) :

```bash
ctest --test-dir build -C Release
```

Tu dois lire `100% tests passed`.

4. Les plugins sont ici :
   - `Documents\CCB\build\plugins\CCBComp\CCBComp_artefacts\Release\VST3\CCB Comp.vst3`
   - `Documents\CCB\build\plugins\CCBTape\CCBTape_artefacts\Release\VST3\CCB Tape.vst3`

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

Vérification facultative :

```bash
ctest --test-dir build -C Release
```

Les plugins sont ici (binaires universels Intel + Apple Silicon) :
- VST3 : `~/Documents/CCB/build/plugins/CCBComp/CCBComp_artefacts/Release/VST3/CCB Comp.vst3`
- AU : `~/Documents/CCB/build/plugins/CCBComp/CCBComp_artefacts/Release/AU/CCB Comp.component`
- (même chose avec `CCBTape` / `CCB Tape` pour la bande)

*Variante avec l'interface d'Xcode* : après `cmake -S . -B build -G Xcode`, ouvre `build/CCB.xcodeproj`, choisis la cible **CCBComp_VST3** (ou **CCBComp_AU**), puis menu **Product > Build For > Running**.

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
2. Copie-y le dossier **`CCB Comp.vst3`** entier (et `CCB Tape.vst3` si tu le veux aussi). Windows demande une autorisation d'administrateur : accepte.

### macOS

Ableton Live lit le VST3 **ou** l'AU : installe le VST3 (recommandé, mêmes projets que sur Windows). L'AU sert surtout à Logic et GarageBand.

1. Dans le Finder, menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/VST3`
   (si le dossier `VST3` n'existe pas, crée-le). Copie-y **`CCB Comp.vst3`**.
2. Pour l'AU (facultatif) : **Aller > Aller au dossier…** `~/Library/Audio/Plug-Ins/Components` et copie-y **`CCB Comp.component`**.
3. **Seulement si tu les as téléchargés depuis GitHub (chemin A)** : macOS bloque les fichiers téléchargés qui ne viennent pas d'un développeur payant. Ouvre le Terminal et colle ces commandes (une par plugin installé) :

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"CCB Comp.vst3"
```

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"CCB Comp.component"
```

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"CCB Tape.vst3"
```

Sans cette commande, Ableton dira que le plugin « n'a pas pu être chargé ».

---

## Faire apparaître les plugins dans Ableton Live

1. Lance Ableton Live.
2. Ouvre les réglages :
   - Windows : **Options > Préférences** ;
   - Mac : **Live > Réglages** (ou **Préférences** selon la version).
3. Onglet **Plug-ins** (ou « Plug-Ins »).
4. Active **« Utiliser les dossiers système des plug-ins VST3 »** (Use VST3 Plug-in System Folders). Sur Mac, active aussi **« Utiliser les Audio Units »** si tu as installé l'AU.
5. Clique sur **Rescanner** (Rescan) et attends la fin du scan.
6. Dans le navigateur à gauche, catégorie **Plug-ins** : ouvre le dossier **CCB**. **CCB Comp** et **CCB Tape** sont dedans.
7. Glisse **CCB Comp** sur une piste de synthé (ou double-clique dessus avec la piste sélectionnée).
8. Clique sur la petite clé à molette dans la barre de l'appareil pour ouvrir la fenêtre du plugin.

Si un plugin n'apparaît pas :
- vérifie que le dossier copié s'appelle bien `CCB Comp.vst3` et qu'il est directement dans le dossier `VST3` (pas dans un sous-dossier issu du zip) ;
- sur Mac, relance la commande `xattr` ci-dessus, puis **Rescanner** ;
- en dernier recours, maintiens **Alt** (Windows) ou **Option** (Mac) en cliquant sur **Rescanner** : Ableton refait un scan complet.

---

## Premier essai de CCB Comp : quoi écouter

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

## Premier essai de CCB Tape : quoi écouter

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
