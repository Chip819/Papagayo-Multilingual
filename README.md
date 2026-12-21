Papagayo 3.0
============

Lipsync tool for animators — version 3.0 by **Stéphan Lemaire** (2026), based on Papagayo 2.0b1 by Mike Clifton (Lost Marble).

**Français** — Cette version 3.0, par Stéphan Lemaire (2026), est une version modifiée de Papagayo 2.0b1 de Mike Clifton, distribuée sous la même
licence GNU GPL version 3 (fichier `LICENSE`). Principales nouveautés :

- compatible Windows 11, Qt 6 (et Qt 5.15) ; lecture des fichiers MP3 ;
- interface en 8 langues (English, Français, Español, Italiano, Deutsch, Українська, Português (Brasil),
  Nederlands) et guide utilisateur PDF illustré intégré, ouvert dans le navigateur (touche F1) ;
- découpage phonétique français (avec liaisons), espagnol et italien ; dictionnaire personnel ;
- nouvelle ligne de temps : sélection In/Out, aperçu de toute la chanson, zoom, pause, boucle, vitesse,
  zones de prise au survol, correction d'un mot par clic droit, annuler/rétablir complet ;
- synchronisation automatique sur le son (toute la voix, une sélection ou une seule phrase), phrases verrouillées ;
- thème clair ou sombre, disposition des fenêtres réglable, bouche flottante, vos propres jeux de bouches ;
- recherche d'une nouvelle version au démarrage (menu Aide) ;
- enregistrement automatique, projets récents, son déplacé retrouvé, et de nombreuses corrections.

Téléchargement des versions : https://github.com/Chip819/Papagayo-Multilingual/releases

La liste détaillée et datée de toutes les modifications est dans **`CORRECTIFS.md`**.
Compiler sous Windows : voir **`INSTALLATION_WINDOWS.md`** (Qt 6, MinGW 64 bits, Qt Creator).
Une compilation *Release* crée la version finale autonome dans `Version-finale` (section 5).

**English** — Version 3.0, by Stéphan Lemaire (2026), is a modified version of Papagayo 2.0b1 by Mike Clifton, released under the same GNU GPL
version 3 license (`LICENSE` file). It adds Windows 11 / Qt 6 support, MP3 files, an interface in
8 languages with a built-in illustrated PDF user guide (F1, opened in the browser), French (with liaisons), Spanish and Italian
breakdown, a personal dictionary, a reworked timeline (In/Out selection, song overview, zoom, pause,
loop, speed, right-click word editing, full undo), automatic synchronization with the sound, locked phrases,
light and dark themes, a floating mouth, your own mouth sets, a check for new versions at startup, auto-save, and many fixes. Every change is listed,
step by step, in `CORRECTIFS.md` (in French). To build on Windows, see `INSTALLATION_WINDOWS.md`.

The original notice by Mike Clifton follows, unchanged.

------------------------------------------------------------

Papagayo
========

Lipsync tool for animators




Papagayo 2.0b1
------------------------------------------------------------

This is a beta release of Papagayo - please excuse the lack of documentation.
(Documentation is provided for using the application, but not much about building it.)

Papagayo is a lip-sync application for animators. Please see the manual inside the
installer folder.

What you've downloaded here is the source code to Papagayo. You can modify and build it
as you wish, as long as you follow the terms in the License.txt file.

Papagayo is currently built as a Qt application. To build it you need Qt 5.2.1 installed.
I have built Papagayo for Windows and MacOS X, but I expect it will build for Linux as
well. If anyone wants to try out a Linux build, go for it.

To build Papagayo, open up the file Papagayo.pro in Qt Creator and press the Build
Project button.

Papagayo is currently in active development, so please check back for newer versions.

The current version of Papagayo can always be found here:

http://www.lostmarble.com/papagayo/index.shtml





Mike Clifton
July 8, 2014
