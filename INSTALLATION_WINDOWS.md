# Compiler Papagayo sous Windows 11

Durée : environ 30 à 60 minutes, surtout du téléchargement (Qt prend plusieurs Go).

## 1. Décompresser le projet

Décompresse `Papagayo-master-corrige.zip` dans un dossier **court, sans espaces ni accents**, par exemple :

```
C:\Dev\Papagayo-master
```

Les outils de compilation supportent mal les chemins comme `C:\Users\...\Mes Documents\Téléchargements\...`.

## 2. Installer Qt (gratuit)

1. Va sur **https://www.qt.io/download-qt-installer-oss** et télécharge le *Qt Online Installer* pour Windows.
2. Lance-le. Il te demande de **créer un compte Qt** (gratuit) ou de t'y connecter.
3. Accepte les conditions de la licence open source (LGPL/GPL). Papagayo est sous GPL, c'est compatible.
4. Choisis **Installation personnalisée** (*Custom installation*). Garde le dossier proposé (`C:\Qt`).
5. Dans la liste des composants, déplie **Qt** puis la version **Qt 6.x la plus récente** (pas de « Beta » ni « RC »), et coche :
   - **MinGW … 64-bit** (le compilateur intégré à Qt)
   - **Additional Libraries → Qt Multimedia** ⚠️ *indispensable : sans lui, le projet ne compile pas*
6. Dans **Build Tools** (Outils de compilation), vérifie que **MinGW … 64-bit** est coché (normalement fait automatiquement).
7. **Qt Creator** est installé d'office. Lance l'installation et patiente.

## 3. Ouvrir le projet

1. Lance **Qt Creator**.
2. Menu **Fichier → Ouvrir un fichier ou un projet…** (*File → Open File or Project…*) et choisis :
   `C:\Dev\Papagayo-master\Papagayo.pro`
3. Qt Creator affiche l'écran **Configurer le projet** : coche le kit
   **Desktop Qt 6.x MinGW 64-bit**, puis clique sur **Configurer le projet**.

## 4. Compiler et lancer

- **Ctrl+B** (ou le marteau en bas à gauche) : compile le projet. La première fois, ça prend 1 à 2 minutes.
- **Ctrl+R** (ou la flèche verte) : lance Papagayo.

Teste avec un exemple fourni : *File → Open* puis
`C:\Dev\Papagayo-master\installer\Papagayo\Tutorial Files\lame.pgo`.

Pour une version finale, plus rapide, choisis **Release** au lieu de **Debug** avec l'icône d'ordinateur en bas à gauche, puis recompile.

## 5. La version finale (autonome et installable)

Tout est automatique : il suffit de compiler en **Release**.

1. En bas à gauche de Qt Creator, clique sur l'icône d'ordinateur et choisis **Release** (au lieu de *Debug*).
2. **Compiler → Exécuter qmake**, puis **Ctrl+B**. La fin de la compilation prend un peu plus de temps
   (30 secondes environ) : on voit passer `=== Papagayo: final version ... ===` dans *Sortie de compilation*.
3. Dans le dossier du projet apparaît **`Version-finale`** :
   - `Version-finale\Papagayo\` : le programme complet (Papagayo.exe, les DLL de Qt et de MinGW,
     libsndfile, les dossiers `vosk` et `vocals` de la synchronisation automatique, les exemples, la licence et un
     `LISEZMOI.txt`). Ce dossier se copie tel quel sur
     n'importe quel PC Windows 10/11 64 bits, sans rien installer.
   - `Version-finale\Papagayo-2.1-portable.zip` : le même dossier, compressé, prêt à partager.
   - `Version-finale\Papagayo-2.1-installation.exe` : l'installeur, **seulement si Inno Setup est installé**
     (version 6 ou 7, gratuit : https://jrsoftware.org/isdl.php, garder le dossier proposé, par exemple
     `C:\Users\<vous>\AppData\Local\Programs\Inno Setup 6`). L'installeur crée le raccourci
     du menu Démarrer, propose une icône sur le bureau, fait ouvrir les fichiers `.pgo` par Papagayo
     (double-clic) et s'enlève par *Paramètres → Applications*. Il ne demande pas de droits administrateur.

Chaque compilation Release refait ce dossier : ne range rien d'autre dedans.
Le numéro de version (3.0) se change au début de `Papagayo.pro` (`PAPAGAYO_VERSION`).

### Publier une nouvelle version sur GitHub

Papagayo cherche les nouvelles versions dans les **Releases** de
https://github.com/Chip819/Papagayo-Multilingual (au démarrage, et par *Aide → Rechercher une mise à jour...*).
Pour qu'une nouvelle version soit proposée aux utilisateurs :

1. Augmente `PAPAGAYO_VERSION` au début de `Papagayo.pro` (par exemple `3.1`), puis compile en **Release**.
2. Sur la page GitHub du projet : **Releases** → **Draft a new release**.
3. **Choose a tag** : tape `v3.1.0` (le même numéro, précédé de `v`) puis **Create new tag**.
4. Titre : `Papagayo 3.1`. Dans la description, écris les nouveautés : elles sont affichées dans
   le message de mise à jour (bouton *Afficher les détails*).
5. Glisse dans la zone des fichiers le zip portable et l'installeur de `Version-finale`, puis **Publish release**.

La comparaison se fait sur les nombres : `v3.1.0` est plus récent que `3.0`. Une Release marquée
*pre-release* ou un brouillon (*draft*) n'est pas proposée.

Pour vérifier que la version finale ne dépend pas de Qt : copie `Version-finale\Papagayo` sur un autre PC
(ou ferme Qt Creator et renomme temporairement `C:\Qt`), puis double-clique sur `Papagayo.exe`.

## En cas de problème

| Message | Cause probable |
|---|---|
| `Unknown module(s) in QT: multimedia` | Qt Multimedia n'est pas installé : relance *Qt Maintenance Tool* (dans `C:\Qt`) et coche-le (étape 2.5). |
| Aucun kit proposé à l'étape 3 | Le compilateur MinGW n'a pas été coché (étape 2.5/2.6). |
| Le programme ne démarre pas : `libsndfile-1.dll` introuvable | Copie `libsndfile_1.0.25\x64\bin\libsndfile-1.dll` à côté de `Papagayo.exe`. |
| Pas de son | Vérifie la sortie audio de Windows ; le fichier doit être un WAV ou AIFF. |

En cas d'erreur, copie le texte de l'onglet **Problèmes** ou **Sortie de compilation** de Qt Creator et envoie-le-moi.

## Synchronisation automatique (dossier `vosk`)

À chaque compilation (Debug ou Release), `Papagayo.pro` crée le dossier `vosk` à côté de `Papagayo.exe` :
il compile le petit programme d'écoute `papagayo-vosk.exe` (fichier `vosk\papagayo-vosk.c`, avec le même
compilateur MinGW) et y copie `libvosk.dll` et ses DLL (`vosk\win64`). Rien à installer de plus.
Les modèles de reconnaissance (un par langue, ≈ 40 Mo) se téléchargent depuis Papagayo, à la première
utilisation du bouton « Synchroniser sur le son… ».

## Isolation de la voix (dossier `vocals`)

De la même façon, `Papagayo.pro` crée le dossier `vocals` à côté de `Papagayo.exe` : il compile
`papagayo-vocals.exe` (fichier `vocals\papagayo-vocals.c`) et y copie `onnxruntime.dll` et `DirectML.dll`
(ONNX Runtime de Microsoft en version DirectML, licence MIT, `vocals\win64`). Le calcul se fait sur la
carte graphique (toute carte DirectX 12 : NVIDIA, AMD, Intel ; celle qui a le plus de mémoire vidéo), sinon
sur le processeur. Le modèle d'isolation (`Kim_Vocal_2.onnx` d'Ultimate Vocal Remover,
≈ 64 Mo) se télécharge depuis Papagayo la première fois qu'on coche « Isoler la voix d'abord ».

`onnxruntime.dll` a besoin du *Microsoft Visual C++ Redistributable (x64)*, déjà présent sur la plupart des
PC Windows 10/11. S'il manque, Papagayo l'indique avec le lien de téléchargement gratuit de Microsoft :
https://aka.ms/vs/17/release/vc_redist.x64.exe
