# Installer les plugins CCB et les utiliser dans Ableton Live

Ce guide vaut pour tous les plugins de la suite : **CCB Tape**, **CCB Distortion**, **CCB Comp** et **CCB Noise**.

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
5. Un fichier `.zip` se télécharge. Double-clique dessus pour le décompresser. Dedans :
   - un dossier `VST3` qui contient **`CCB Tape.vst3`**, **`CCB Distortion.vst3`**, **`CCB Comp.vst3`** et **`CCB Noise.vst3`** ;
   - sur Mac, en plus, un dossier `AU` avec les mêmes plugins en **`.component`**.

Passe ensuite à « Installer les plugins ».

---

## Chemin B : compiler soi-même

### Windows (Visual Studio 2022)

**À installer une seule fois :**

1. **Visual Studio 2022 Community** (gratuit) : https://visualstudio.microsoft.com/fr/vs/community/
   Pendant l'installation, coche la case **« Développement Desktop en C++ »**. C'est elle qui apporte le compilateur et CMake. Laisse le reste par défaut.
2. **Git pour Windows** : https://git-scm.com/download/win (installation par défaut, « Next » partout).

**Compiler la première fois :**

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

La compilation prend 10 à 20 minutes la première fois. Elle construit tous les plugins d'un coup.

3. Vérifie que tout fonctionne (conseillé) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

La dernière ligne doit dire `100% tests passed`. Ces tests vérifient le son de chaque plugin, et que les réglages
des projets déjà enregistrés se rechargent à l'identique.

4. Les plugins sont ici (dans `Documents\CCB\`) :

| Plugin | Fichier VST3 |
|---|---|
| CCB Tape | `build\plugins\CCBTape\CCBTape_artefacts\Release\VST3\CCB Tape.vst3` |
| CCB Distortion | `build\plugins\CCBDistortion\CCBDistortion_artefacts\Release\VST3\CCB Distortion.vst3` |
| CCB Comp | `build\plugins\CCBComp\CCBComp_artefacts\Release\VST3\CCB Comp.vst3` |
| CCB Noise | `build\plugins\CCBNoise\CCBNoise_artefacts\Release\VST3\CCB Noise.vst3` |

*Variante avec l'interface de Visual Studio* : après la commande `cmake -S . -B build ...`, double-clique sur `build\CCB.sln`. En haut, choisis **Release**, puis menu **Générer > Générer la solution**.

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

**Compiler la première fois**, dans le Terminal (une commande à la fois) :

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

Vérifie que tout fonctionne (conseillé) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

Les plugins sont ici (binaires universels Intel + Apple Silicon), en deux formats, dans `~/Documents/CCB/` :

| Plugin | VST3 | AU (Audio Unit) |
|---|---|---|
| CCB Tape | `build/plugins/CCBTape/CCBTape_artefacts/Release/VST3/CCB Tape.vst3` | `.../Release/AU/CCB Tape.component` |
| CCB Distortion | `build/plugins/CCBDistortion/CCBDistortion_artefacts/Release/VST3/CCB Distortion.vst3` | `.../Release/AU/CCB Distortion.component` |
| CCB Comp | `build/plugins/CCBComp/CCBComp_artefacts/Release/VST3/CCB Comp.vst3` | `.../Release/AU/CCB Comp.component` |
| CCB Noise | `build/plugins/CCBNoise/CCBNoise_artefacts/Release/VST3/CCB Noise.vst3` | `.../Release/AU/CCB Noise.component` |

Ableton accepte les deux formats sur Mac. Installer l'un des deux suffit ; si tu installes les deux, Ableton affichera chaque plugin deux fois (une fois dans « VST3 », une fois dans « Audio Units »).

*Variante avec l'interface d'Xcode* : après `cmake -S . -B build -G Xcode`, ouvre `build/CCB.xcodeproj`, choisis la cible voulue (**CCBNoise_VST3**, **CCBComp_AU**...), puis menu **Product > Build For > Running**.

### Recompiler après une mise à jour (Windows et Mac)

Quand le code a changé sur GitHub (par exemple après une refonte de l'interface), dans le dossier `CCB` :

1. **Ferme Ableton** (sinon Windows refuse de remplacer les plugins).
2. Récupère le nouveau code :

```bash
git pull
```

3. Recompile (bien plus rapide que la première fois) :

```bash
cmake --build build --config Release
```

4. Vérifie :

```bash
ctest --test-dir build -C Release --output-on-failure
```

5. **Recopie les plugins** dans les dossiers d'installation (voir ci-dessous), en remplaçant les anciens.

---

## Installer les plugins

Ferme Ableton Live avant de copier.

### Windows

1. Ouvre l'Explorateur et va dans `C:\Program Files\Common Files\VST3`
   (colle ce chemin dans la barre d'adresse de l'Explorateur).
2. Copie-y les dossiers `.vst3` entiers (**CCB Tape**, **CCB Distortion**, **CCB Comp**, **CCB Noise**). Windows demande une autorisation d'administrateur : accepte. S'il demande s'il faut remplacer : **oui**.

### macOS

**Format VST3**

1. Dans le Finder, menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/VST3`
   (si le dossier `VST3` n'existe pas, crée-le).
2. Copie-y les quatre `.vst3`.

**Format AU (Audio Unit)**, si tu préfères ce format (ou en plus) :

1. Menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/Components`
   (crée le dossier `Components` s'il n'existe pas).
2. Copie-y les quatre `.component`.

**Seulement si tu les as téléchargés depuis GitHub (chemin A)** : macOS bloque les fichiers téléchargés qui ne viennent pas d'un développeur payant. Ouvre le Terminal et colle ces deux commandes (une par une) :

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CCB*.vst3
```

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/CCB*.component
```

(Si tu n'as installé qu'un des deux formats, le Terminal affiche « No such file » pour l'autre : ce n'est pas grave.)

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
6. Dans le navigateur à gauche, catégorie **Plug-ins** : ouvre le dossier **CCB** (dans « VST3 » ou « Audio Units »). Les quatre plugins sont dedans.
7. Glisse un plugin sur une piste de synthé (ou double-clique dessus avec la piste sélectionnée).
8. Clique sur la petite clé à molette dans la barre de l'appareil pour ouvrir la fenêtre du plugin.

Si un plugin n'apparaît pas :
- vérifie que le dossier copié s'appelle bien `CCB Noise.vst3` (ou `.component` pour l'AU) et qu'il est directement dans le dossier `VST3` / `Components` (pas dans un sous-dossier issu du zip) ;
- sur Mac, relance les commandes `xattr` ci-dessus, puis **Rescanner** ;
- en dernier recours, maintiens **Alt** (Windows) ou **Option** (Mac) en cliquant sur **Rescanner** : Ableton refait un scan complet.

---

## La nouvelle interface : comment s'en servir (tous les plugins)

Les quatre plugins ont exactement la même organisation :

```
 CCB // NOM    [icônes de mode]                                  [ ⋯ ]
 ┌────────────────────────────────────────────────────────── [RND] ┐
 │                    GRAND ÉCRAN (on règle dedans)                 │
 └──────────────────────────────────────────────────────────────────┘
      ( )      ( )      ( )      ( )      ( )      ( )    ← 6 potards max
```

- **L'écran se règle à la souris** : glisse dedans (le bas de l'écran affiche ce que tu règles et la valeur).
- **Shift + glisser** : réglage fin (8 fois plus précis). Marche sur l'écran ET sur les potards.
- **Double-clic** : retour à la valeur par défaut (potard, valeur, ou zone de l'écran).
- **Les grandes valeurs néon** (ex. « DRIVE 35 % ») : **clique dessus et tape** une valeur au clavier, puis Entrée (Échap pour annuler).
- **Les petites icônes en haut** remplacent les menus : un clic pour changer de mode.
- **« ⋯ » en haut à droite** ouvre le **tiroir** avec tous les autres réglages, et toujours **Output**, **Bypass**, **RND + Amount**. Clique à côté (ou sur ×) pour le refermer.
- **RND** est aussi en petit dans le coin de l'écran.
- La fenêtre s'agrandit par le coin en bas à droite ; la taille et tous les réglages sont enregistrés avec le projet.

Tes anciens projets se rechargent avec exactement les mêmes réglages : seule l'apparence a changé, le son est identique.

---

## Vérifier dans Ableton après la refonte (5 minutes)

Pour chaque plugin, sur une piste avec un synthé qui joue :

1. **Ancien projet** : ouvre un projet où tu avais déjà utilisé le plugin. Le son doit être exactement le même qu'avant, et les potards aux mêmes valeurs (le tiroir « ⋯ » contient ceux qui ne sont plus en façade).
2. **Taille** : agrandis puis rétrécis la fenêtre par le coin : tout grandit ensemble, rien ne se chevauche.
3. **Écran** : glisse dans l'écran, regarde la valeur changer en bas ; refais-le avec **Shift** enfoncé (plus lent).
4. **Valeur néon** : clique sur une grande valeur, tape un nombre, Entrée.
5. **Tiroir** : « ⋯ », change **Output**, ferme.
6. **Automation** : dans Ableton, clique sur « Configurer » (Configure) en haut du plugin, bouge un réglage : il apparaît dans la liste des paramètres automatisables, comme avant.

---

## Premier essai de CCB Tape : quoi écouter

1. Mets un synthé bien propre (une nappe en dents de scie, par exemple) et ajoute CCB Tape.
2. **Dans l'écran** (les bobines) : glisse **vers la droite** = plus de **Drive** (la bande et la tête rougeoient), **vers le haut** = plus de **Wow** (la forme d'onde imprimée sur la bande ondule).
3. **Icônes 7.5 / 15 / 30** en haut : vitesse de bande. 7.5 = sombre, grave gonflé ; 15 = neutre ; 30 = ouvert. Les bobines tournent plus ou moins vite.
4. Potards : **Tone**, **Flutter** (tremblement rapide), **Hiss** (souffle, très bas), **Mix**.
5. Tiroir « ⋯ » : **Wow Rate**, **Drift** (élargit et floute), **Auto Gain** (garde le volume quand on monte le Drive), **Oversampling** (1x = aucun délai ; 2x/4x = ~1 ms compensé par Ableton, change-le à l'arrêt).
6. **RND** avec **Amount** à 30 % : petites variations ; à 100 % : tirage complet.

## Premier essai de CCB Distortion : quoi écouter

1. Mets un synthé bien propre (nappe ou basse) et ajoute CCB Distortion. Lance une boucle.
2. **Dans l'écran** (la courbe) : glisse **vers la droite** = **Drive**, **vers le haut** = **Character** (courbe plus franche). Avec **Alt** enfoncé, glisse horizontalement = **Bias** : la courbe se décentre (chaleur, harmoniques paires). Les deux points blancs suivent ton signal sur la courbe ; en fond, l'oscilloscope montre la sortie.
3. **Icônes** : **Soft** (rond), **Tube** (chaud), **Diode** (pédale d'overdrive), **Fuzz** (gros grain), **Fold** (métallique). Aucun clic au changement.
4. Potards : **Tight** vers 150 Hz sur une basse (le bas reste net), **Tone**, **Mix** à 50 % (mélange propre).
5. Tiroir « ⋯ » : **Bias**, **Downsample** (grain numérique), **Lowpass**, **Auto Gain** (le son gagne du grain sans devenir plus fort), **Oversampling** (4x par défaut).
6. Écoute à volume modéré : Fuzz et Fold poussés, Auto Gain coupé, peuvent être agressifs.

## Premier essai de CCB Comp : quoi écouter

Prends une nappe de synthé ou une boucle avec du grave et des attaques.

1. **À gauche de l'écran, le vu-mètre** : par défaut la réduction de gain (**GR**) ; **IN** / **OUT** affichent les niveaux d'entrée / sortie.
2. **À droite, la courbe entrée → sortie** :
   - attrape le **point rose** (le seuil) et glisse-le **à gauche** : **Threshold** baisse, la compression commence plus tôt ;
   - glisse **vers le haut ou le bas à droite du point** : **Ratio** (la partie au-dessus du seuil s'aplatit) ;
   - le **point blanc** montre ton niveau actuel sur la courbe ; en fond rose, la réduction de gain des dernières secondes.
   Vise 3 à 6 dB de réduction. Les valeurs THRESHOLD et RATIO en haut sont cliquables pour les taper.
3. **Icônes Opto / VCA / FET** : VCA = précis (la « colle » de bus) ; Opto = lent et doux ; FET = rapide et nerveux, ratio cranté 4 / 8 / 12 / 20 (le glisser saute de cran en cran). En FET apparaît l'icône **All Btn** (« tous les boutons ») : avec **Mix** vers 40–60 %, compression parallèle agressive.
4. Potards : **Attack**, **Release** (les temps affichés dépendent du modèle), **Color** (saturation du modèle), **Makeup**, **Mix**.
5. Tiroir « ⋯ » : **Knee**, **Detect**, **SC HPF** (vers 100 Hz si la basse fait tout pomper), **Link**, **Auto Rel**, **Auto Makeup**. Knee, Detect et Auto Rel sont grisés hors VCA (ils gardent leur valeur).
6. Latence fixe d'environ 1 ms, compensée automatiquement par Ableton. Changer de modèle pendant la lecture ne fait pas de clic.

## Premier essai de CCB Noise : quoi écouter

CCB Noise ajoute une couche de bruit « vivant » (vinyle, bande, secteur, radio…) qui respire avec ton synthé.

1. Mets un synthé bien propre qui joue des notes courtes avec des silences, ajoute **CCB Noise**, et **lance la lecture** : avec **Stop w/ Transport** (dans le tiroir, allumé par défaut), le bruit est coupé tant qu'Ableton est à l'arrêt. L'écran l'indique en rose.
2. **En haut de l'écran**, l'oscilloscope : en cyan le volume de ton synthé, en vert celui du bruit, la ligne rose pointillée = le seuil (**Threshold**) : glisse-la à la souris.
3. **En bas de l'écran, les deux cartes de slot (A et B)** :
   - **glisse verticalement sur une carte** = niveau du bruit (de « grain à peine perceptible » à « texture bien présente ») ; la valeur LEVEL est aussi cliquable ;
   - **les petites icônes** sur la carte = type de bruit (Vinyl, Tape, Cassette, Hum, Radio, Digital, White, Pink, Brown) ; un clic sur la **grande icône animée** passe au type suivant ;
   - **clic droit** sur la carte = allume / éteint le slot (le slot B est éteint au départ) ;
   - **un simple clic** sur la carte ouvre ses **réglages détaillés** : Texture, Age, HP, LP, Width, Env Follow.
4. Potards : **Env Amount** (mis en valeur) : **+100 %** le bruit n'existe que quand le synthé joue ; **-100 %** il remplit les silences ; **0 %** bruit constant. **Attack**, **Release** (temps de retombée du bruit), **Floor** (pour qu'il ne disparaisse jamais complètement), **Mix**.
5. Tiroir « ⋯ » : **Detect** (Sum / Max), **Hum 50 / 60 Hz**, **Det. HPF**, **Sensitivity**, **Env > Tone** (le bruit s'éclaircit quand le synthé joue), **Dry**, **Noise Only** (écouter le bruit seul), **Stop w/ Transport**.
6. Essai : slot A en Vinyl, Env Amount à -100 % : le crépitement remplit les silences, comme un vieux disque entre deux notes. Puis allume le slot B en **Hum** à -40 dB, coupe son **Env Follow** dans ses réglages détaillés : le ronflement reste constant.
