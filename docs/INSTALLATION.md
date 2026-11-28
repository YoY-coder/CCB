# Installer les plugins CCB et les utiliser dans Ableton Live

Plugins de la suite : **CCB Tape** et **CCB Filter**. Ils s'installent de la même façon.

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
4. Clique sur ce qui correspond à ton ordinateur :
   - `CCB-Filter-Windows` et `CCB-Tape-Windows` sur Windows ;
   - `CCB-Filter-macOS` et `CCB-Tape-macOS` sur Mac (Intel et Apple Silicon).
5. Un fichier `.zip` se télécharge. Double-clique dessus pour le décompresser. Dedans :
   - un dossier `VST3` qui contient **`CCB Filter.vst3`** (ou `CCB Tape.vst3`) ;
   - sur Mac, en plus, un dossier `AU` qui contient **`CCB Filter.component`**.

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

3. Les plugins sont ici :
   - `Documents\CCB\build\plugins\CCBFilter\CCBFilter_artefacts\Release\VST3\CCB Filter.vst3`
   - `Documents\CCB\build\plugins\CCBTape\CCBTape_artefacts\Release\VST3\CCB Tape.vst3`

4. (Facultatif) Vérifier que tout fonctionne : lance les tests automatiques.

```bash
ctest --test-dir build -C Release --output-on-failure
```

La dernière ligne doit dire `100% tests passed`.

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

Les plugins sont ici (binaire universel Intel + Apple Silicon) :
- VST3 : `~/Documents/CCB/build/plugins/CCBFilter/CCBFilter_artefacts/Release/VST3/CCB Filter.vst3`
- AU : `~/Documents/CCB/build/plugins/CCBFilter/CCBFilter_artefacts/Release/AU/CCB Filter.component`
- (même chose pour Tape, dans `plugins/CCBTape/CCBTape_artefacts/...`)

(Facultatif) Tests automatiques :

```bash
ctest --test-dir build -C Release --output-on-failure
```

*Variante avec l'interface d'Xcode* : après `cmake -S . -B build -G Xcode`, ouvre `build/CCB.xcodeproj`, choisis la cible **CCBFilter_VST3** (ou **CCBFilter_AU**), puis menu **Product > Build For > Running**.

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
2. Copie-y le dossier **`CCB Filter.vst3`** entier (et `CCB Tape.vst3`). Windows demande une autorisation d'administrateur : accepte.

### macOS

1. Dans le Finder, menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/VST3`
   (si le dossier `VST3` n'existe pas, crée-le). Copie-y **`CCB Filter.vst3`** (et `CCB Tape.vst3`).
2. Pour l'AU (facultatif pour Ableton, nécessaire pour Logic) : **Aller > Aller au dossier…** puis
   `~/Library/Audio/Plug-Ins/Components` et copie-y **`CCB Filter.component`** (et `CCB Tape.component`).
3. **Seulement si tu les as téléchargés depuis GitHub (chemin A)** : macOS bloque les fichiers téléchargés qui ne viennent pas d'un développeur payant. Ouvre le Terminal et colle ces commandes, une par une :

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"CCB Filter.vst3"
```

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"CCB Filter.component"
```

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"CCB Tape.vst3"
```

Sans ces commandes, Ableton dira que le plugin « n'a pas pu être chargé ».

---

## Faire apparaître les plugins dans Ableton Live

1. Lance Ableton Live.
2. Ouvre les réglages :
   - Windows : **Options > Préférences** ;
   - Mac : **Live > Réglages** (ou **Préférences** selon la version).
3. Onglet **Plug-ins** (ou « Plug-Ins »).
4. Active **« Utiliser les dossiers système des plug-ins VST3 »** (Use VST3 Plug-in System Folders).
   Sur Mac, active aussi **« Utiliser les Audio Units »** si tu veux la version AU.
5. Clique sur **Rescanner** (Rescan) et attends la fin du scan.
6. Dans le navigateur à gauche, catégorie **Plug-ins** : ouvre le dossier **CCB** (VST3) ou **Audio Units > CCB**. **CCB Filter** et **CCB Tape** sont dedans.
7. Glisse **CCB Filter** sur une piste (ou double-clique dessus avec la piste sélectionnée).
8. Clique sur la petite clé à molette dans la barre de l'appareil pour ouvrir la fenêtre du plugin.

Si un plugin n'apparaît pas :
- vérifie que le dossier copié s'appelle bien `CCB Filter.vst3` et qu'il est directement dans le dossier `VST3` (pas dans un sous-dossier `VST3` issu du zip) ;
- sur Mac, relance les commandes `xattr` ci-dessus, puis **Rescanner** ;
- en dernier recours, maintiens **Alt** (Windows) ou **Option** (Mac) en cliquant sur **Rescanner** : Ableton refait un scan complet.

---

## Premier essai de CCB Filter : quoi écouter

Par défaut, le filtre est presque neutre (coupe-bas à 20 Hz, coupe-haut à 20 kHz, mode Ladder).

1. Mets un synthé riche (dents de scie) ou une boucle de batterie, ajoute CCB Filter.
2. Dans le grand écran, attrape le nœud **LP** (rose) et glisse-le vers la gauche jusqu'à ~1 kHz : le son s'assombrit.
3. Glisse-le **vers le haut** : la résonance monte, un pic chante sur la coupure. Fais des allers-retours gauche-droite : c'est le balayage classique.
4. **Molette** sur le nœud : la pente change en continu (6 à 72 dB/oct). 6-12 = doux et musical, 48-72 = mur net.
5. **Drive** à 50 % : le filtre sature, la résonance devient plus ronde et plus vivante. Change de **Mode** : Diode = acide, nasillard ; Clean = découpe propre sans couleur.
6. **Res Comp** : à 100 %, le grave reste quand la résonance monte. Baisse-le pour le côté « ladder brut » où tout s'efface sous le pic.
7. **Spread** et **Drift** : élargissent et font vivre l'image stéréo (les courbes gauche et droite apparaissent en trait fin).
8. **RND** avec **Amount** à 30 % : petites variations. À 100 % : tirage complet (le HP peut alors monter très haut et le LP descendre très bas).

Raccourcis sur les nœuds : double-clic = valeurs par défaut, clic droit = allumer / éteindre le filtre, Maj + glisser = réglage fin. Sur chaque potard : survol = valeur affichée, double-clic = valeur par défaut. Le bouton **FFT** cache ou montre l'analyseur.

Bon à savoir :
- **Oversampling** 1x = aucun délai. 2x (par défaut) et 4x = environ 1 ms de délai, compensé automatiquement par Ableton, et une saturation plus propre dans les aigus. Change-le plutôt à l'arrêt : un petit clic est possible au moment du changement.
- Résonance à 100 % avec Drive au maximum : ça peut devenir fort. Un limiteur de sécurité évite les explosions, mais baisse **Output** si besoin.
- La taille de la fenêtre (coin en bas à droite) et tous les réglages sont enregistrés avec le projet.

## Premier essai de CCB Tape : quoi écouter

1. Mets un synthé bien propre (une nappe en dents de scie, par exemple) et ajoute CCB Tape.
2. **Drive** de 0 à 80 % : le son s'épaissit et s'arrondit, le volume reste à peu près le même grâce à **Auto Gain**.
3. **Speed** : 7.5 = sombre, grave gonflé ; 15 = neutre ; 30 = ouvert.
4. **Wow** à 40 %, **Rate** entre 0.4 et 0.8 Hz : la hauteur ondule lentement, de façon irrégulière.
5. **Drift** : l'image stéréo devient plus large et plus floue.
6. **Hiss** : souffle de bande, à doser très bas.
7. **RND** avec **Amount** à 30 % : petites variations autour du réglage. À 100 % : tirage complet.
