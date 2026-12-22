# Notes des versions de Papagayo · Release notes

Les versions publiées : https://github.com/Chip819/Papagayo-Multilingual/releases
Le détail de chaque correction est dans CORRECTIFS.md.

---

# Papagayo 3.1

**Français**
- **Ctrl** en rétrécissant une phrase par un bord : le mot du bord, à son minimum, pousse les mots suivants.
- Sans Ctrl, le mot du bord est entraîné dans le silence jusqu'au mot suivant.
- La phrase suit son premier et son dernier mot quand on les étire ou les rétrécit.
- La sélection In/Out suit la phrase sélectionnée (étirée, rétrécie ou déplacée).
- **Aimant** (touche M) : les bords se collent à In, Out et à la barre de lecture ; In et Out se collent
  aux bords des phrases. Alt pour glisser sans aimant.
- Clic droit sur une phrase → **Sélectionner cette phrase**.
- Correction : avec une sélection, la lecture part toujours du curseur, même après la sélection.

**English**
- **Ctrl** while shrinking a phrase by an edge: the word at the edge, at its smallest, pushes the next words.
- Without Ctrl, the word at the edge is carried into the silence up to the next word.
- A phrase follows its first and last word when they are stretched or shrunk.
- The In/Out selection follows the selected phrase (stretched, shrunk or moved).
- **Magnet** (M key): edges stick to In, Out and the play cursor; In and Out stick to the edges of the
  phrases. Alt to drag without it.
- Right-click on a phrase → **Select This Phrase**.
- Fix: with a selection, playback always starts at the cursor, even after the selection.

---

# Papagayo 3.0

**Français**
- **Synchronisation automatique** sur le son : toute la voix, une sélection ou une seule phrase (clic droit),
  avec isolation de la voix pour les chansons.
- **Phrases verrouillées** (cadenas, en rouge), protégées aussi dans le texte parlé (surlignées en rouge).
- Changer un mot dans le texte ne déplace plus les autres : le mot modifié est encadré de rouge.
- Étirer un mot ou une phrase garde les bouches à leur place ; les bouches collées restent ensemble.
- **Thème clair ou sombre**, nouvelles icônes, disposition des fenêtres réglable, **bouche flottante**.
- **Vos propres jeux de bouches** (Affichage → Jeux de bouches).
- Renommer une voix dans la liste (double-clic ou F2) ; Ctrl+Z dans le texte parlé remet tout le calage.
- Flèches gauche/droite image par image avec le son ; molette pour défiler.
- **Guide PDF illustré en 8 langues** (F1).
- **Recherche des nouvelles versions** au démarrage (Aide).
- Les fichiers .pgo s'ouvrent directement dans **xLights**.

**English**
- **Automatic synchronization** with the sound: whole voice, a selection or a single phrase (right-click),
  with voice isolation for songs.
- **Locked phrases** (padlock, in red), also protected in the spoken text (highlighted in red).
- Changing a word in the text no longer moves the others: the changed word is framed in red.
- Stretching a word or a phrase keeps the mouths in place; mouths stuck together stay together.
- **Light or dark theme**, new icons, adjustable layout, **floating mouth**.
- **Your own mouth sets** (View → Mouth Sets).
- Rename a voice in the list (double-click or F2); Ctrl+Z in the spoken text restores all the timing.
- Left/Right arrows step frame by frame with the sound; mouse wheel scrolls.
- **Illustrated PDF guide in 8 languages** (F1).
- **Checks for new versions** at startup (Help).
- .pgo files open directly in **xLights**.

---

# Papagayo 2.1

**Français** · [English below](#english)

Papagayo est un logiciel libre de **synchronisation labiale (lip-sync)** : on lui donne une chanson ou un
dialogue et son texte, il place les bouches (AI, O, E, U, L, WQ, MBP, FV, etc, rest) image par image.
Les résultats s'exportent vers Anime Studio / Moho, et s'utilisent très bien dans **xLights**.

Cette version 2.1, par **Stéphan Lemaire** (2026), est basée sur Papagayo 2.0b1 de Mike Clifton (Lost Marble).

## Nouveautés
- **Windows 11**, Qt 6 ; lecture des fichiers **MP3**, WAV et AIFF.
- **Interface en 8 langues** : English, Français, Español, Italiano, Deutsch, Українська, Português (Brasil), Nederlands.
- **Tutoriel intégré** avec captures d'écran, dans les 8 langues (touche **F1**).
- **Découpage français avec les liaisons** (« les amis » → le z), espagnol et italien.
- **Dictionnaire personnel** : vos propres prononciations, pour tous vos projets.
- **Ligne de temps repensée** : sélection In/Out, aperçu de toute la chanson, zoom, pause, boucle, vitesse
  ralentie, zones de prise au survol, correction d'un mot par clic droit, annuler/rétablir complet.
- **Nouveau projet** : choix des images par seconde (20 ou 40 pour xLights, 24, 25, 30…).
- **Enregistrement automatique** toutes les 5 minutes, projets récents, son déplacé retrouvé.
- De nombreuses corrections (liste complète et datée : `CORRECTIFS.md`).

## Télécharger
- **`Papagayo-2.1-installation.exe`** : l'installeur (menu Démarrer, fichiers .pgo associés). Pas besoin de droits administrateur.
- **`Papagayo-2.1-portable.zip`** : sans installation. Décompressez, puis double-cliquez sur `Papagayo.exe`.

Windows 10/11, 64 bits.

> **Note — Windows SmartScreen** : le programme n'est pas signé numériquement. Au premier lancement, Windows
> peut afficher « Windows a protégé votre ordinateur ». Cliquez sur **Informations complémentaires**, puis
> sur **Exécuter quand même**.

## Licence
GNU GPL version 3. Le code source complet est dans ce dépôt.
Papagayo © 2005-2014 Mike Clifton ; version 2.1 © 2026 Stéphan Lemaire.

---

<a name="english"></a>
# Papagayo 2.1 (English)

Papagayo is a free **lip-sync** tool: give it a song or dialogue and its text, and it places the mouth
shapes (AI, O, E, U, L, WQ, MBP, FV, etc, rest) frame by frame. Results export to Anime Studio / Moho,
and work great in **xLights**.

Version 2.1, by **Stéphan Lemaire** (2026), is based on Papagayo 2.0b1 by Mike Clifton (Lost Marble).

## What's new
- **Windows 11**, Qt 6; plays **MP3**, WAV and AIFF files.
- **Interface in 8 languages**: English, Français, Español, Italiano, Deutsch, Українська, Português (Brasil), Nederlands.
- **Built-in illustrated tutorial**, in all 8 languages (**F1** key).
- **French breakdown with liaisons**, plus Spanish and Italian.
- **Personal dictionary**: your own pronunciations, for all your projects.
- **Reworked timeline**: In/Out selection, whole-song overview, zoom, pause, loop, slow playback,
  hover grab zones, right-click word editing, full undo/redo.
- **New project**: choose the frame rate (20 or 40 for xLights, 24, 25, 30…).
- **Auto-save** every 5 minutes, recent projects, moved audio found again.
- Many fixes (full dated list, in French: `CORRECTIFS.md`).

## Download
- **`Papagayo-2.1-installation.exe`**: the installer (Start menu, .pgo files associated). No administrator rights needed.
- **`Papagayo-2.1-portable.zip`**: no installation. Unzip, then double-click `Papagayo.exe`.

Windows 10/11, 64-bit.

> **Note — Windows SmartScreen**: the program is not digitally signed. On first launch, Windows may show
> "Windows protected your PC". Click **More info**, then **Run anyway**.

## License
GNU GPL version 3. The full source code is in this repository.
Papagayo © 2005-2014 Mike Clifton; version 2.1 © 2026 Stéphan Lemaire.
