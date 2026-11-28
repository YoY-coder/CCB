# Installer les plugins CCB et les utiliser dans Ableton Live

Ce guide vaut pour tous les plugins de la suite : **CCB Tape** et **CCB Noise** (les suivants s'ajouteront de la même façon).

Il y a deux chemins :

- **Chemin A, le plus simple** : télécharger le plugin déjà compilé par GitHub. Rien à installer à part le plugin.
- **Chemin B** : compiler toi-même sur ton ordinateur (Visual Studio 2022 sur Windows, Xcode sur Mac). Utile pour modifier le code.

Dans les deux cas, on finit par la partie « Installer » puis « Ableton ».

---

## Chemin A : télécharger le plugin compilé

1. Va sur https://github.com/YoY-coder/CCB/actions (connecte-toi à GitHub).
2. Clique sur la ligne la plus haute qui a une **coche verte** (la dernière compilation réussie).
3. Descends tout en bas de la page, rubrique **Artifacts**.
4. Clique sur :
   - `CCB-plugins-Windows` si tu es sur Windows ;
   - `CCB-plugins-macOS` si tu es sur Mac (fonctionne sur Mac Intel et Apple Silicon).
5. Un fichier `.zip` se télécharge. Double-clique dessus pour le décompresser. Dedans :
   - un dossier `VST3` qui contient **`CCB Tape.vst3`** et **`CCB Noise.vst3`** ;
   - sur Mac, en plus, un dossier `AU` qui contient **`CCB Tape.component`** et **`CCB Noise.component`**.

Passe ensuite à « Installer le plugin ».

---

## Chemin B : compiler soi-même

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

La compilation prend 5 à 10 minutes la première fois. Elle construit tous les plugins d'un coup.

3. Vérifie que tout fonctionne (facultatif mais conseillé) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

La dernière ligne doit dire `100% tests passed`.

4. Les plugins sont ici :
   - `Documents\CCB\build\plugins\CCBTape\CCBTape_artefacts\Release\VST3\CCB Tape.vst3`
   - `Documents\CCB\build\plugins\CCBNoise\CCBNoise_artefacts\Release\VST3\CCB Noise.vst3`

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

Vérifie que tout fonctionne (facultatif mais conseillé) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

Les plugins sont ici (binaire universel Intel + Apple Silicon), en deux formats :

| Plugin | VST3 | AU (Audio Unit) |
|---|---|---|
| CCB Tape | `build/plugins/CCBTape/CCBTape_artefacts/Release/VST3/CCB Tape.vst3` | `build/plugins/CCBTape/CCBTape_artefacts/Release/AU/CCB Tape.component` |
| CCB Noise | `build/plugins/CCBNoise/CCBNoise_artefacts/Release/VST3/CCB Noise.vst3` | `build/plugins/CCBNoise/CCBNoise_artefacts/Release/AU/CCB Noise.component` |

(Ces chemins partent du dossier `~/Documents/CCB`.)

Ableton accepte les deux formats sur Mac. Installer l'un des deux suffit ; si tu installes les deux, Ableton affichera le plugin deux fois (une fois dans « VST3 », une fois dans « Audio Units »).

*Variante avec l'interface d'Xcode* : après `cmake -S . -B build -G Xcode`, ouvre `build/CCB.xcodeproj`, choisis la cible **CCBNoise_VST3** (ou **CCBNoise_AU**, **CCBTape_VST3**...), puis menu **Product > Build For > Running**.

**Mettre à jour plus tard** :

```bash
git pull
```

```bash
cmake --build build --config Release
```

---

## Installer le plugin

Ferme Ableton Live avant de copier.

### Windows

1. Ouvre l'Explorateur et va dans `C:\Program Files\Common Files\VST3`
   (colle ce chemin dans la barre d'adresse de l'Explorateur).
2. Copie-y les dossiers **`CCB Tape.vst3`** et **`CCB Noise.vst3`** entiers. Windows demande une autorisation d'administrateur : accepte.

### macOS

**Format VST3**

1. Dans le Finder, menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/VST3`
   (si le dossier `VST3` n'existe pas, crée-le).
2. Copie-y **`CCB Tape.vst3`** et **`CCB Noise.vst3`**.

**Format AU (Audio Unit)**, si tu préfères ce format (ou en plus) :

1. Menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/Components`
   (crée le dossier `Components` s'il n'existe pas).
2. Copie-y **`CCB Tape.component`** et **`CCB Noise.component`**.

**Seulement si tu les as téléchargés depuis GitHub (chemin A)** : macOS bloque les fichiers téléchargés qui ne viennent pas d'un développeur payant. Ouvre le Terminal et colle ces commandes (une par une) :

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"CCB Tape.vst3" ~/Library/Audio/Plug-Ins/VST3/"CCB Noise.vst3"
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
   Sur Mac, si tu as installé le format AU, active aussi **« Utiliser les Audio Units »** (Use Audio Units).
5. Clique sur **Rescanner** (Rescan) et attends la fin du scan.
6. Dans le navigateur à gauche, catégorie **Plug-ins** : ouvre le dossier **CCB** (dans « VST3 » ou « Audio Units »). **CCB Tape** et **CCB Noise** sont dedans.
7. Glisse le plugin sur une piste de synthé (ou double-clique dessus avec la piste sélectionnée).
8. Clique sur la petite clé à molette dans la barre de l'appareil pour ouvrir la fenêtre du plugin.

Si un plugin n'apparaît pas :
- vérifie que le dossier copié s'appelle bien `CCB Noise.vst3` (ou `CCB Tape.vst3`, ou `.component` pour l'AU) et qu'il est directement dans le dossier `VST3` / `Components` (pas dans un sous-dossier issu du zip) ;
- sur Mac, relance la commande `xattr` ci-dessus, puis **Rescanner** ;
- en dernier recours, maintiens **Alt** (Windows) ou **Option** (Mac) en cliquant sur **Rescanner** : Ableton refait un scan complet.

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

---

## Premier essai de CCB Noise : quoi écouter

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

