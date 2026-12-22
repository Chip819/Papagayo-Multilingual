# Correctifs – étape 1 (stabilité et pertes de données)

Base : Papagayo 2.0b1 (C++/Qt 5). Fichiers modifiés : `src/lipsyncdoc.cpp/.h`, `src/mainwindow.cpp/.h`.
Compilé et testé avec Qt 5.15 et Qt 6 (Linux), et vérifié avec un compilateur Windows (MinGW) :
747 tests automatisés, tous réussis, dont de vrais glisser-déposer à la souris et de vrais raccourcis clavier, plus un banc d'essai de 284 mots français.

## Plantages corrigés

1. **Ligne vide ou ne contenant que des espaces dans le texte** → plantage immédiat (souvent en cours de frappe).
   Les lignes vides sont maintenant ignorées, et une phrase sans mots n'est jamais conservée.
   (`LipsyncVoice::RunBreakdown`)
2. **Ouverture d'un fichier audio invalide** → plantage (utilisation d'un document supprimé).
   Les vues sont détachées avant la suppression de l'ancien document, et un échec laisse la fenêtre vide et propre
   avec un message d'erreur. Un .pgo absent ou qui n'est pas un projet Papagayo affiche aussi un message.
   Un audio illisible pour la forme d'onde (ni WAV ni AIFF, ou endommagé) est maintenant signalé
   au lieu de donner un document vide inutilisable. (`MainWindow::OpenFile`, `LipsyncDoc::Open`)

## Pertes de données corrigées

3. **Le FPS était remis à 24 à chaque réouverture d'un .pgo** → tout le calage était décalé.
   `OpenAudio()` ne force plus 24 i/s.
4. **Modifier le texte effaçait tout le calage fait à la main.**
   La frappe ne redécoupe plus que les lignes modifiées : les lignes inchangées gardent leur calage
   (mots, phonèmes et découpages manuels). Les lignes nouvelles ou modifiées sont placées dans l'espace libre
   entre leurs voisines. Le bouton **Breakdown** refait tout depuis zéro, mais demande d'abord une confirmation.
5. **Bug d'origine découvert pendant les tests** : en glissant une phrase loin de sa position,
   ses mots pouvaient s'écraser sur une seule image. Ils sont maintenant tous calculés avant d'appliquer les contraintes.
   (`LipsyncVoice::LayoutPhrase`)

## Autres corrections

6. Variables non initialisées : `fRebuildingList` (la liste des voix pouvait ne plus se mettre à jour)
   et `numPhonemes` à la lecture d'un .pgo mal formé.
7. Export : les mots inconnus produisaient une ligne sans nom de phonème. Ils sont maintenant exportés
   avec la même bouche « au volume » que l'aperçu.
8. Encodage des .pgo : l'enregistrement se fait toujours en UTF-8. À la lecture, le fichier est lu en UTF-8,
   avec un repli automatique en Latin-1 pour les anciens fichiers. Les accents (ex. « Español ») sont donc lus pareil
   sur Windows, Mac et Linux.
9. Échec d'enregistrement ou d'export : un message s'affiche. Avant, il ne se passait rien et le document
   restait marqué « modifié ».

## Windows et Qt 6

10. **Compatible Qt 6** (la version installée par défaut aujourd'hui), tout en restant compatible avec Qt 5.15.
    Le lecteur audio a été adapté à l'API Qt 6 : sortie audio explicite, `setSource`, `playbackState`.
11. **Fichier projet Windows** (`Papagayo.pro`) : le chemin `C:\Users\mclifton\...` de l'auteur d'origine a été remplacé
    par des chemins relatifs. La version 32 ou 64 bits de libsndfile est choisie automatiquement,
    et `libsndfile-1.dll` est copiée à côté de `Papagayo.exe` après chaque compilation.
12. **Chemins avec accents sous Windows** (ex. `C:\Users\Hélène\...`) : l'audio ne s'ouvrait pas.
    Il est maintenant ouvert avec le nom de fichier Unicode (`sf_wchar_open`).
13. **Ponctuation** : l'ancienne expression `[.,!?;-/()¿]` était lue comme une *plage* de caractères.
    Elle retirait les chiffres et le « : » mais pas le tiret. Désormais, les tirets, chiffres et apostrophes
    sont gardés, ce qui permet de trouver WELL-KNOWN, 3-D ou DON'T dans le dictionnaire. Les guillemets, « : » et « ¡ » sont retirés.
    Un mot composé absent du dictionnaire est découpé en ses parties (SUPER-TALL → SUPER + TALL).
14. Fichier audio vide : refusé proprement. Le fichier de ressources Windows (`papagayo.rc`), qui contenait un « © » mal encodé, a été nettoyé.

## Retours de test sous Windows (26 nov.)

15. **Mots et phrases écrasés quand on les déplace trop loin** (bug d'origine). Une phrase ou un mot poussé
    dans son voisin était écrasé sur 2 images, et tous ses phonèmes s'empilaient au même endroit.
    Désormais, un élément déplacé par le milieu glisse **en bloc** et s'arrête contre son voisin, contre le début
    ou contre la fin de l'audio. Son calage interne (mots, phonèmes) est conservé tel quel, alors qu'avant il était redistribué.
    Quand on étire ou raccourcit un bord, l'élément garde au moins une image par phonème.
16. **Carrés à la place des accents** avec les versions récentes de Qt 6. La détection d'encodage reposait sur
    une fonction de Qt dont le comportement varie selon les versions. Elle est remplacée par une vérification UTF-8
    indépendante de Qt. Le repli se fait maintenant en **Windows-1252** (l'encodage de l'ancien Papagayo sous Windows) :
    il gère aussi ’ « » … et €.

## Annuler / Rétablir (étape 2)

17. **Historique complet du document** : menu *Edit → Undo / Redo*, avec **Ctrl+Z** pour annuler,
    **Ctrl+Y** ou **Ctrl+Maj+Z** pour rétablir, et jusqu'à 200 étapes. Sont annulables :
    - les modifications à la souris dans la forme d'onde (déplacer, étirer ou raccourcir une phrase, un mot ou un phonème) ;
    - la prononciation saisie à la main (clic droit sur un mot) ;
    - le bouton **Breakdown** ;
    - les modifications du texte (une frappe continue compte pour une seule étape) ;
    - l'ajout, la suppression et le renommage d'une voix ;
    - le changement de FPS.
    Le menu indique ce qui sera annulé, par exemple « Undo Adjust Timing ».
    Dans la zone de texte, Ctrl+Z annule la frappe comme dans tout éditeur, et le document suit.
    L'historique est vidé à l'ouverture d'un autre fichier.
18. **Indicateur de modification** : une `*` apparaît dans le titre de la fenêtre tant qu'il reste des modifications
    non enregistrées. Revenir avec Ctrl+Z à l'état enregistré la fait disparaître, et l'application
    ne demande alors plus d'enregistrer en quittant.
19. **Couper / Copier / Coller** du menu *Edit* fonctionnent maintenant dans les champs de texte. Ils étaient inactifs.

## Découpage phonétique en français (étape 3)

20. **Nouvelle langue : français.** Avant, seul l'anglais était programmé : le menu de langue existait mais était toujours grisé.
    Le français utilise des **règles de prononciation** (fichier `src/frenchbreakdown.cpp`) plutôt qu'un dictionnaire :
    - graphies : eau, ch, gn, oi, ou, ill, tion… ;
    - nasales : an, on, in, un, ien ;
    - lettres muettes : -ent des verbes, s et x du pluriel, e final, consonnes finales ;
    - -er/-ez/-et ; c et g doux ; s entre deux voyelles ; élisions (l', qu', c'est) ;
    - une liste d'exceptions courantes (femme, monsieur, oignon, six, ville…).
    Le mot est d'abord converti en sons français, puis chaque son est associé à l'une des 10 bouches de Preston Blair.
    **Précision mesurée** : 199/200 mots sur le banc principal, et 84/84 sur un test à l'aveugle de mots non vus pendant la mise au point.
    Les liaisons (« peut-être ») ne sont pas gérées. Un mot mal lu se corrige au clic droit.
21. **Une langue par voix** : la liste *English / Français* sous « Phonetic breakdown » est active.
    Changer la langue redécoupe les mots de la voix **en gardant leur calage**, et c'est annulable avec Ctrl+Z.
    Les nouvelles voix et les nouveaux documents prennent la dernière langue choisie, retenue d'une session à l'autre.
22. **Fichier .pgo** : la langue de chaque voix est enregistrée **après** toutes les voix (section `voice_languages`).
    Un ancien Papagayo ouvre toujours ces fichiers, en ignorant cette section. Les anciens fichiers s'ouvrent en anglais.
23. **Ponctuation isolée** : un « ? », « ! » ou « : » séparé par une espace (typographie française : « Ça va ? »)
    n'est plus compté comme un mot inconnu rouge.
24. **Apostrophe typographique** (’) : elle est reconnue comme une apostrophe en français comme en anglais (« don’t »).
    Les guillemets « », les points de suspension … et les tirets – — sont retirés comme ponctuation.

## Outils d'écoute (étape 4)

25. **Timeline In / Out** : la règle graduée en haut de la forme d'onde sert à poser les points de lecture.
    - **Clic** : pose le point **In** (départ de la lecture).
    - **Cliquer-glisser** : sélectionne une région (In à gauche, Out à droite), affichée en bleu.
    - **Maj+clic** : pose le point **Out**.
    - **Glisser un marqueur** le déplace : il se cale sur le bord d'image le plus proche, et In ne peut pas dépasser Out.
    - **Clic droit** : poser In ou Out ici, supprimer In, supprimer Out, effacer la sélection.
    - Les points In/Out sont **enregistrés dans le .pgo** (section `play_region`), sans faire partie de l'historique Ctrl+Z.
26. **Lecteur** :
    - **Lecture** part de In (ou du début) et s'arrête à Out (ou à la fin), en laissant le curseur visible.
    - **Pause** garde le curseur en place, et Lecture reprend à cet endroit.
    - **Barre d'espace** : arrête la lecture en cours (le curseur reste là), ou relance depuis In.
      Elle reste un simple espace quand on écrit dans un champ de texte.
    - **Boucle** (bouton à bascule, touche L) : rejoue la région en continu.
    - **Vitesse** : 1×, ¾×, ½×, ¼×. Avec Qt 6.10 ou plus récent, la **hauteur du son est conservée** au ralenti
      quand la plateforme le permet. Avec une version plus ancienne, le son descend dans les graves.
    - **Début / Fin** : boutons, et touches Origine / Fin du clavier.
    - Cliquer dans l'onde pendant la lecture l'arrête, pour revenir à l'écoute image par image.
    - Nouveaux menus **Playback** et **View**, qui reprennent toutes ces commandes et leurs raccourcis.
27. **Zoom** :
    - Nouveau bouton **Vue totale**, qui fait tenir toute l'onde dans la fenêtre et suit le redimensionnement.
    - Le zoom arrière va maintenant jusqu'à la vue totale. Avant, on restait toujours en vue partielle.
    - Le bouton « 1 » remet le zoom normal, **Ctrl+molette** zoome autour de la souris, et Ctrl+/Ctrl− font zoom avant et arrière.
    - La graduation s'adapte au zoom : images, puis secondes.
    - Seule la partie visible est dessinée, ce qui est plus rapide sur les longues chansons.
28. **Icônes** : nouvelles icônes Début, Pause, Fin, Boucle et Vue totale, dans le style des icônes existantes.
    L'icône Enregistrer est remplacée par la disquette standard.

## Export Moho / Anime Studio (étape 5)

29. **Décalage de 2 images et lignes dans le désordre** (bug de la version 2.0b1 d'origine).
    L'export écrivait chaque phonème à l'image `f − 1`, alors que Moho numérote à partir de 1 : il faut `f + 1`,
    comme dans le Papagayo Python d'origine et dans Papagayo-NG. Résultat de l'ancien code :
    - une première ligne à l'image `-1` ;
    - toute l'animation 2 images trop tôt ;
    - le « rest » de fin de pause écrit *après* le phonème suivant (ex. `19 rest` puis `18 WQ`).
    Le « rest » initial manquait aussi quand la première phrase commençait à l'image 2.
    **Vérification** : la lecture de Moho a été simulée (un calque switch garde chaque bouche jusqu'à la clé suivante)
    et comparée image par image à ce qu'affiche Papagayo, sur les 6 voix des fichiers d'exemple :
    - **avant** : 27 % à 67 % des images avaient la mauvaise bouche ;
    - **après** : 0 différence sur 781 images.
    Les numéros d'image du .dat correspondent maintenant à ceux de la timeline de Papagayo.

## Changement de FPS et xLights (étape 6)

30. **Conversion du calage quand on change le FPS.** Avant, changer le FPS gardait les numéros d'image : tout glissait dans le temps.
    - Le FPS est appliqué à la **validation** du champ (Entrée, ou en quittant le champ), plus à chaque touche :
      taper « 40 » ne passe plus par 4 FPS.
    - Si le projet contient du calage, Papagayo demande : **Convert the Timing** (recommandé : tout reste au même moment
      de l'audio), **Keep Frame Numbers** (ancien comportement) ou **Cancel**. C'est annulable avec Ctrl+Z, et les points In/Out suivent.
    - En **augmentant** le FPS, tout reste à moins d'une demi-image de son moment d'origine (24 → 40 : 8 ms d'écart maximal),
      et un aller-retour 24 → 40 → 24 redonne exactement le fichier de départ.
    - En **réduisant** le FPS, deux sons peuvent tomber sur la même image. Ils sont alors replacés au plus près
      (régression isotone), avec au moins une image chacun. Mesure sur un fichier très dense, de 24 à 20 FPS :
      144/157 éléments à moins d'une demi-image, écart maximal de 33 ms (moins d'une image).
    - Si une phrase a plus de sons que d'images au nouveau FPS (réduction trop forte), ses mots sont répartis
      uniformément et **un message le signale**.
31. **Conseil xLights** : xLights lit directement le `.pgo` et calcule la durée d'une image avec une division entière (`1000 / fps`).
    À 24 FPS, il compte 41 ms au lieu de 41,67 ms, et la synchro prend de l'avance : environ 1 seconde par minute.
    **Règle Papagayo sur la cadence de ta séquence xLights** : 20 FPS pour 50 ms, 40 FPS pour 25 ms. Il n'y a alors plus de dérive.
    Les sections ajoutées en fin de `.pgo` (langues, In/Out) ont été vérifiées avec le code de lecture de xLights :
    elles sont ignorées sans erreur.

## Défilement, zoom sur la sélection, MP3 (étape 7)

32. **Défilement automatique pendant un glisser.** Quand la souris arrive près du bord de la zone de l'onde (ou le dépasse)
    pendant qu'on glisse, l'onde défile seule, d'autant plus vite que la souris est loin, et le glisser continue
    même si la souris ne bouge plus. Ça vaut pour la sélection In/Out, les marqueurs, les phrases, les mots, les phonèmes
    et l'écoute image par image, à droite comme à gauche.
33. **Zoom sur la sélection** (nouveau bouton, menu View, touche **Z**) : la région In → Out remplit la fenêtre,
    avec 24 px de marge de chaque côté. S'il n'y a qu'un In, la zone va de In à la fin ; sans sélection, c'est la vue totale.
34. **Fichiers MP3** : la forme d'onde est calculée avec **minimp3**, un décodeur libre (CC0, domaine public) inclus dans
    `src/minimp3/`, et la lecture passe par Qt. Testé : même durée que le WAV d'origine,
    forme d'onde identique (corrélation 1,0000), noms de fichiers accentués, faux fichiers .mp3 refusés proprement.
    Les boîtes d'ouverture et le glisser-déposer acceptent maintenant les .mp3. La coquille « Papgayo » est aussi corrigée.

35. **Avertissement du compilateur supprimé** (`comparison of unsigned expression in '< 0'`, pg_config.h:173).
    Il signalait un vrai défaut d'origine dans `AudioExtractor::TimeToSample` : un temps négatif « faisait le tour
    du compteur » et pointait vers la fin du son au lieu du début. Le calcul est maintenant fait en entier signé.

## Dictionnaire personnel (étape 8)

36. **Dictionnaire personnel**, commun à tous les projets et consulté **avant** le dictionnaire anglais ou les règles françaises.
    - Chaque entrée est liée à une langue : « table » peut avoir une prononciation anglaise et une française.
    - La recherche ignore les majuscules et la ponctuation, et accepte l'apostrophe typographique.
    - **Clic droit sur un mot** : la case « Remember in my personal dictionary… » mémorise la prononciation saisie
      et l'applique aussitôt à **toutes les occurrences** du mot dans le projet, en gardant leur calage.
      La case est cochée d'office si le mot est déjà dans le dictionnaire. Les noms de bouches sont vérifiés.
    - **Edit → Personal Dictionary…** : tableau Langue / Mot / Bouches, avec recherche, ajout, suppression et vérification.
      Les mots ajoutés ou modifiés peuvent être appliqués au projet ouvert.
    - Ctrl+Z annule les changements faits au projet. Le dictionnaire, partagé par tous les projets, garde ses mots.
    - **Fichier** : texte UTF-8, une ligne par mot (`langue <tab> mot <tab> bouches`), facile à sauvegarder ou à modifier à la main.
      Emplacement sous Windows : `%APPDATA%\Lost Marble\Papagayo\personal_dictionary.txt`.
      Il est écrit de façon sûre (fichier temporaire, puis remplacement).

## Menu Fichier et aller au In / Out (étape 9)

37. **File → Close** (Ctrl+W) ferme le projet en cours. S'il y a des changements non enregistrés, la question
    habituelle Enregistrer / Ne pas enregistrer / Annuler est posée. La lecture s'arrête et l'historique Ctrl+Z est vidé.
38. **File → Open Recent** : les 10 derniers projets ouverts ou enregistrés, le plus récent en premier
    (menu ouvert, taper 1 à 9 pour choisir). Un projet introuvable est grisé avec la mention « (missing) ».
    **Clear List** vide la liste. La liste est gardée d'une session à l'autre.
39. **Deux nouveaux boutons** de chaque côté de « Zoom to Selection » :
    - à gauche, **Go to In** (Maj+I) : place le curseur sur le point In ;
    - à droite, **Go to Out** (Maj+O) : place le curseur sur le point Out.
    Ils sont grisés tant que le point correspondant n'existe pas. Si la lecture est en cours, Go to In
    reprend la lecture depuis le In ; Go to Out arrête la lecture sur le Out. Aussi dans le menu Playback.

## Fichier audio déplacé (étape 10)

40. **Un projet dont le son a été déplacé ou renommé s'ouvre quand même.** Avant, Papagayo refusait le projet
    avec « Error opening audio file ».
    - Papagayo cherche d'abord un fichier du **même nom** (majuscules ignorées) dans le dossier du projet,
      dans ses sous-dossiers et dans le dossier au-dessus. S'il le trouve, il affiche l'ancien et le nouvel emplacement
      et propose **Use This File**, **Locate Another…** ou **Cancel**.
    - Sinon, il propose **Locate…** : une fenêtre de choix s'ouvre dans le dossier du projet (WAV, AIFF, MP3).
      Le fichier peut avoir un autre nom.
    - Si le son choisi n'a **pas la même durée** que l'original, un avertissement le signale (le calage risque
      de ne plus correspondre) ; « No » permet d'en choisir un autre.
    - Un fichier qui n'est pas un son donne un message d'erreur, puis on peut réessayer.
    - **Cancel** : rien n'est ouvert, sans message d'erreur supplémentaire.
    - Le calage et le texte sont conservés. Le projet est marqué modifié (*) : il suffit d'**enregistrer** pour que
      le `.pgo` garde le nouvel emplacement (juste le nom du fichier si le son est à côté du projet).

## Présentation (étape 11)

41. **Message « Drop a WAV, AIFF or MP3 audio file here »** : il est maintenant **centré** dans toute la zone
    (avant, il était centré sur une bande de 400 pixels à gauche), **plus grand** (×1,5), en **demi-gras** et en gris foncé.
    Il reste centré quand on redimensionne la fenêtre ou après la fermeture d'un projet zoomé.

42. **Icônes en couleur**, une couleur par groupe : Ouvrir (dossier jaune), Enregistrer (disquette bleue),
    Play vert, Stop noir, Pause orange, Début/Fin bleu foncé, Boucle violette, loupes et « onde entière » orange,
    Go to In / Zoom to Selection / Go to Out bleu foncé.
43. **Boucle** : l'icône devient **verte** avec un cadre vert pâle quand la boucle est activée (violette quand elle est arrêtée).
    Tous les boutons gardent la même taille, activés ou non : rien ne se décale quand on active la boucle.
44. **Lignes verticales** bien visibles entre les groupes de la barre d'outils : Fichier | Lecture | Zoom | Sélection
    (la ligne entre Zoom et Sélection manquait, et les autres étaient presque invisibles sous Windows 11).
    La barre d'outils est **verrouillée** : le clic droit ne propose plus de la cacher (on ne savait plus comment
    la faire revenir) et la poignée qui permettait de la détacher de la fenêtre a été retirée.

## Liaisons en français (étape 13)

45. **Liaisons** : la consonne muette d'un mot est prononcée quand le mot suivant commence par une voyelle
    ou un h muet. Papagayo ajoute alors la bouche correspondante **à la fin du premier mot** :
    « les‿amis » → `les` = L E **etc** ; « trop‿aimé » → `trop` = … **MBP**.
    - Liaisons appliquées (celles qu'on fait toujours) : les, des, ces, mes, aux, quelques, plusieurs… ;
      un, on, en, mon, bien, rien… ; nous, vous, ils, elles ; est, sont ; dans, chez, sans, sous, très, plus ;
      petit, grand, tout, quand, premier, dernier ; deux, trois, six, dix, vingt, cent ; trop, beaucoup ;
      adjectifs au pluriel devant le nom (petits, grands, bons, vieux…).
    - Pas de liaison : après une ponctuation (« les, amis »), avec « et », devant un h aspiré (les héros,
      les haricots), devant onze, oui, yaourt…, après un pronom inversé (allons-nous à…).
    - Les apostrophes et guillemets français sont gérés (c'est‿un, c’est‿un, « les‿amis »).
    - Un mot du **dictionnaire personnel** est utilisé exactement comme écrit, sans liaison ajoutée.
    - La liaison est recalculée quand on change la langue d'une voix.
    - Pour retirer ou ajouter une liaison sur un mot précis : clic droit sur le mot, comme d'habitude.

## Caractère « | » dans le texte (étape 15)

46. Dans le `.pgo`, « | » sert à noter les retours à la ligne du texte. Un « | » **tapé dans le texte** coupait donc
    la phrase en deux à la réouverture. Il est maintenant enregistré sous la forme « ∣ » (un caractère qui lui
    ressemble), puis redevient « | » à l'ouverture : le texte revient exactement comme tapé.
    xLights et l'ancien Papagayo affichent simplement « ∣ ». Les anciens fichiers s'ouvrent comme avant.
    Le « | » est aussi ignoré comme une ponctuation lors du découpage en bouches.

## Espagnol et italien (étape 16)

47. **Deux nouvelles langues de découpage : Español et Italiano** (liste des langues sous le texte, une langue par voix).
    Ces langues s'écrivent presque comme elles se prononcent : Papagayo lit chaque mot avec des règles d'orthographe.
    - **Espagnol** : h muet ; ch, ll, ñ ; que/qui et gue/gui (u muet), güe/güi ; c et g devant e/i ; j ; b et v
      se prononcent pareil (lèvres fermées : MBP) ; rr ; x ; y (yo, muy, hoy) ; i et u collés à une autre voyelle
      (bueno, bien) sauf s'ils portent un accent (día, país, Raúl).
    - **Italien** : h muet ; ce/ci, ge/gi (et le i muet de ciao, giorno) ; che/chi, ghe/ghi ; gli, gn ; sce/sci ;
      qu ; z ; consonnes doubles (mamma, tutto : une seule bouche) ; i et u collés à une autre voyelle (piede, buono).
    - Les accents (città, perché, más, jamón) et la ponctuation (¿Qué? ¡Hola!) sont gérés.
    - Le **dictionnaire personnel** accepte aussi l'espagnol et l'italien (chaque mot y est lié à sa langue).
    - Pas de liaisons dans ces langues (elles sont propres au français).
    - Banc d'essai : 55 mots courants, tous corrects.

## Survol des phrases et des mots (étape 17)

48. **La partie qu'on s'apprête à déplacer est montrée** : en passant la souris sur une phrase (vert) ou un mot
    (orangé), la zone qu'un clic attraperait prend la même teinte **en plus foncé** :
    le **début** (on étire le début), la **fin** (on étire la fin) ou le **centre** (on déplace le tout).
    - Le curseur change aussi : double flèche ↔ sur les bouts, main ouverte au centre (main fermée pendant le déplacement).
    - La zone reste foncée pendant le glisser, et disparaît quand la souris quitte la phrase ou le mot.
    - Les zones sont exactement celles qu'utilise le clic (le bout ou le centre le plus proche de la souris).
49. **Question avant de déplacer une phrase** : après avoir déplacé ou raccourci/allongé une phrase (verte),
    Papagayo demande « Moving or resizing this phrase also moves its words and phonemes. Do you agree? ».
    - **Yes** : le changement est gardé (et annulable avec Ctrl+Z).
    - **No** : la phrase, ses mots et ses phonèmes reviennent exactement où ils étaient ; rien n'est ajouté à Annuler.
    - Pas de question pour un simple clic sans déplacement, ni pour les mots et les phonèmes.
    - Case **Don't ask again** pour ne plus être dérangé ; on la réactive dans **Edit → Ask Before Moving a Phrase**
      (cochée par défaut, réglage gardé d'une session à l'autre).
50. **Cadres bleu acier** autour de l'onde, de la zone des bouches, de « Current Voice » et de « Voice List »
    (les cadres gris d'origine se voyaient à peine), coins légèrement arrondis, titres en bleu plus foncé.
51. **Zoom et position gardés pour chaque chanson** : à la réouverture d'un projet, l'onde revient au même zoom
    et au même endroit qu'à la dernière fermeture (y compris après avoir quitté et relancé Papagayo).
    - Une chanson **jamais ouverte** s'affiche en **onde entière** (Whole Waveform).
    - Si la dernière vue était « Whole Waveform », c'est elle qui revient (et elle suit la largeur de la fenêtre).
    - Le zoom et la position sont gardés en secondes : un changement de FPS garde le même passage de la chanson à l'écran
      (avant, il remettait le zoom à 100 %).
    - Mémorisé dans les réglages de Papagayo (pas dans le `.pgo`, qui n'est donc pas marqué modifié),
      pour les 100 dernières chansons.
52. **Double-clic sur une phrase, un mot ou un phonème** : la lecture passe maintenant par les commandes normales.
    - Pause et Stop sont actifs pendant la lecture ; Pause, Stop ou la barre d'espace marchent **du premier coup**
      (avant, il fallait appuyer deux fois sur Espace, et Pause restait grisé).
    - Le curseur avance pendant la lecture ; Pause le garde où il est, Play reprend à cet endroit.
    - À la fin du mot ou de la phrase (ou après Stop / Espace), **le curseur revient au début** du mot ou de la phrase.
    - La boucle ne s'applique pas à cette lecture ; un Play normal ensuite n'est plus limité au mot.
53. **Bouton Pause à bascule** : en pause, le bouton **reste actif et enfoncé** (cadre orange) ;
    un nouveau clic **reprend la lecture à l'endroit de la pause**. Même chose avec Playback → Pause.
    Stop remet le bouton en gris. Go to In / Go to Out placent seulement le curseur : Pause reste gris.
54. **Mini-écran de la chanson entière** (à droite de « Voice name », champ raccourci à 170 pixels) :
    - l'onde de toute la chanson (agrandie pour remplir la hauteur, même pour un enregistrement faible) ;
    - une **échelle en secondes** au-dessus (demi-secondes, secondes ou minutes:secondes selon la longueur) ;
    - le **curseur en rouge**, la **sélection In/Out** en bleu pâle ;
    - un cadre bleu acier qui montre la partie affichée dans le grand écran (caché en « Whole Waveform ») ;
    - tout suit le grand écran **en temps réel** : lecture, zoom, défilement, In/Out, changement de chanson.
    - **Le cadre de la partie visible se glisse à la souris** (main ouverte au survol, main fermée en glissant) :
      le grand écran suit en direct, de la première à la dernière image de la chanson. Ailleurs, un clic ne fait rien.
55. **Zoom to Selection** est grisé quand il n'y a pas de sélection (ou après l'avoir supprimée) et ne fait
    plus rien dans ce cas (avant, il affichait l'onde entière comme « Whole Waveform »). Un point In seul suffit
    (zoom du In jusqu'à la fin).
    **Clic droit sur le bouton** : Remove In Point / Remove Out Point / Clear Selection, comme dans la timeline.
56. **Bouton « Open Project Folder »** (dossier jaune avec une flèche bleue), juste à droite d'Enregistrer, et
    dans le menu File : ouvre le dossier du projet dans l'explorateur de fichiers, avec le fichier `.pgo`
    sélectionné (Windows). Pour un projet jamais enregistré : le dossier du son.
    (Correctif : sous Windows, le bouton ouvrait « Documents » quand le chemin contenait des espaces —
    l'argument `/select,"…"` est maintenant transmis tel quel à l'Explorateur.)
57. **Corriger un mot directement dans l'onde** (clic droit sur un mot) : la fenêtre a maintenant un champ **Word**.
    - En tapant le mot corrigé, ses bouches sont **recalculées aussitôt** dans la même fenêtre (avec la langue de la
      voix, le dictionnaire personnel et la liaison avec le mot suivant) ; on peut encore les retoucher.
    - OK : le mot change dans l'onde, dans la **phrase verte** et dans **Spoken text** ; **rien ne se décale**
      (le mot garde sa place et sa durée, les autres mots ne bougent pas). Une étape « Edit Word » dans Annuler.
    - En français, la liaison du mot précédent suit (« les amis » → « les copains » : le z disparaît),
      sauf si ce mot avait été retouché à la main.
    - Un seul mot à la fois (pour ajouter ou couper des mots, on passe par Spoken text).
    - Mot effacé : la ligne des bouches se vide aussi, OK et « Remember » sont grisés jusqu'à ce qu'on retape un mot.
58. **Ctrl+Z pour les points In/Out** : poser, glisser, supprimer ou effacer la sélection crée maintenant une étape
    dans Annuler (« Set In/Out Points », « Clear Selection », « Remove In Point », « Remove Out Point »), qu'on le
    fasse dans la timeline, avec le clic droit sur Zoom to Selection ou avec le menu. Tout un glisser = une seule étape.
    Ctrl+Y refait. (Avant, les points In/Out n'étaient pas dans l'historique.)

## Interface multilingue (étape 29)

59. **L'interface est traduite en 8 langues** : English, Français, Español, Italiano, Deutsch, Українська,
    Português (Brasil), Nederlands (menus, boutons, bulles d'aide, messages, fenêtres du dictionnaire et du mot inconnu).
    - **Au premier lancement**, Papagayo prend la langue de Windows (français canadien → français,
      portugais du Portugal → portugais du Brésil ; une langue non traduite → anglais).
    - **Affichage → Langue de l'interface** : « Automatique » ou une des 8 langues (chacune écrite dans sa langue).
      Le changement est **immédiat**, sans redémarrer, et gardé pour la prochaine fois.
    - **Au survol** d'une langue du menu, une bulle donne son nom dans la langue actuelle de l'interface
      (« Українська » → « Ukrainien » en français, « Ukrainian » en anglais).
    - Les boutons standards (Oui / Non / Annuler, fenêtres Ouvrir / Enregistrer) sont traduits par Qt.
    - Les noms des bouches (AI, O, E, MBP...), les raccourcis et les noms des langues des voix ne changent pas.
    - C'est indépendant de la langue de découpage d'une voix (une voix française dans une interface allemande, par exemple).
    - Les traductions sont dans `translations/` : les fichiers `.ts` s'ouvrent avec **Qt Linguist** (fourni avec Qt)
      pour corriger un mot ; *Fichier → Publier* refait le `.qm`, puis qmake et Ctrl+B l'intègrent au programme.
    - Pour une langue de plus : l'ajouter dans `Papagayo.pro` (TRANSLATIONS), dans `src/uilanguage.cpp` et dans
      `rsrc/papagayo.qrc`.

## Tutoriel intégré (étape 30)

60. **Help → Tutorial (touche F1)** : un tutoriel complet dans une fenêtre d'aide, avec la liste des chapitres à gauche.
    - 12 chapitres : la fenêtre, ouvrir, le texte et le découpage, le calage, corriger un mot, le dictionnaire
      personnel, écouter, la sélection In/Out, zoom et aperçu, plusieurs voix, IPS et export (conseils xLights),
      annuler / langue / raccourcis clavier.
    - **22 captures d'écran par langue**, prises dans la langue de l'interface (le tutoriel allemand montre les
      menus en allemand), avec des numéros sur la fenêtre principale.
    - **En 8 langues** : le tutoriel suit la langue de l'interface, et change avec elle.
    - Les noms de menus et de boutons cités dans le texte sont exactement ceux de l'interface traduite.
    - Tout est intégré au programme (dossier `rsrc/help`, environ 2 Mo pour les 8 langues).
    - Les outils qui fabriquent le tutoriel sont dans `tools/help` (pas nécessaires pour compiler).

## Enregistrement automatique (étape 31)

61. **Fichier → Enregistrement automatique (toutes les 5 minutes)**, coché par défaut (le choix est mémorisé).
    - Toutes les 5 minutes, un projet qui a des changements non enregistrés s'enregistre tout seul ; un court
      message l'indique dans la barre d'état. Sans changement, le fichier n'est pas réécrit.
    - Rien n'est fait pendant un glisser à la souris ou quand une fenêtre de dialogue est ouverte : nouvel essai
      15 secondes plus tard.
    - Un nouveau projet jamais enregistré n'est pas touché (pas de fenêtre « Enregistrer sous » surprise).
    - Si l'enregistrement échoue, un message dans la barre d'état, sans fenêtre bloquante.
    - Ctrl+Z continue de marcher après un enregistrement automatique.
    - Traduit dans les 8 langues ; le tutoriel (chapitre 12 et capture du menu Fichier) est mis à jour.

## Nouveau projet : images par seconde (étape 32)

62. **Ouvrir une chanson demande les images par seconde** du nouveau projet, au lieu de reprendre
    silencieusement la dernière valeur (par exemple 50).
    - Choix proposés : 20 et 40 (xLights, minutage de 50 ms et 25 ms), 24 (cinéma), 25 (vidéo PAL),
      30 (vidéo NTSC), 50 et 60, ou **Autre** (1 à 120). Le dernier choix est coché d'avance.
    - **Annuler** n'ouvre rien, sans message d'erreur.
    - Ensuite, la fenêtre **Enregistrer le nouveau projet** s'ouvre, avec le nom de la chanson et son dossier
      proposés (chanson.mp3 → chanson.pgo). Si on annule, le projet reste ouvert, non enregistré.
    - « Enregistrer sous » propose aussi ce nom pour un projet jamais enregistré.
    - Ouvrir un projet .pgo ne pose aucune question.
    - Traduit dans les 8 langues ; le tutoriel (chapitre 2) montre la nouvelle question.

## Le curseur reste au clic (étape 33)

63. **Un clic dans l'onde** (en dehors des phrases, mots et bouches) **place le curseur à cet endroit**, et il y reste.
    Avant, le curseur revenait à son ancienne place dès qu'on relâchait.
    - **Cliquer et glisser** fait toujours entendre le son sous la souris ; en relâchant, le curseur revient
      à l'endroit du clic.
    - **Lecture** (bouton ou barre d'espace) repart de l'endroit du clic.
    - Un clic pendant la lecture l'arrête et place le curseur au clic.
    - Déplacer une phrase, un mot ou une bouche ne touche pas au curseur.
    - Le tutoriel (chapitre 7) l'explique, dans les 8 langues.

## La barre d'espace fait pause (étape 34)

64. **La barre d'espace agit comme le bouton Pause** : pendant la lecture, elle met en pause (le bouton Pause
    devient orangé) ; appuyée de nouveau, la lecture repart là où le curseur s'est arrêté.
    Avant, elle arrêtait et repartait toujours du point In.
    - Après un clic dans l'onde, elle part de l'endroit cliqué ; après **Stop**, du point In (ou du début).
    - Pendant la lecture d'une phrase ou d'un mot (double-clic), elle fait aussi pause ; **Stop** remet le
      curseur au début de la phrase ou du mot.
    - Le menu Lecture affiche « Lecture / Pause (Espace) » ; tutoriel mis à jour dans les 8 langues.

## Boutons de bouches : au curseur, et dans le dictionnaire (étape 35)

65. **Les boutons de bouches ajoutent la bouche à l'endroit du curseur**, et non plus toujours à la fin
    (fenêtre du mot, clic droit). Une bouche sélectionnée est remplacée ; une bouche n'est jamais coupée en deux.
    Les boutons ne prennent plus le focus : le curseur reste dans le champ et les bouches s'enchaînent.
66. **Dictionnaire personnel : les mêmes boutons de bouches** sous la liste. Un clic ajoute la bouche dans la
    case Bouches du mot choisi, à l'endroit du curseur (la case s'ouvre au besoin ; sans mot choisi, une
    nouvelle ligne est ajoutée). Un nouveau mot tapé reçoit ses bouches proposées, comme dans la fenêtre du mot.
    La fenêtre est un peu plus grande. Tutoriel (chapitres 5 et 6) mis à jour dans les 8 langues.

## Dictionnaire : corrections (étape 36)

67. **Dictionnaire personnel** : en cliquant sur OK (ou Annuler) pendant qu'une case est encore ouverte, ce
    qui venait d'être tapé ou ajouté avec les boutons de bouches est maintenant gardé, et la case est fermée
    proprement avant la fermeture de la fenêtre (piste d'un plantage signalé sous Windows).
    - Un bouton de bouche dans une case qui vient de s'ouvrir (tout le texte sélectionné) ajoute la bouche
      à la fin au lieu de tout remplacer.
    - La colonne **Langue** est assez large pour le nom complet de chaque langue (Español, Italiano…).

## Version finale 2.1 (étape 38)

68. **Version finale automatique** : chaque compilation **Release** sous Windows crée le dossier
    `Version-finale\Papagayo` (programme autonome avec toutes ses DLL, grâce à windeployqt), le zip portable
    `Papagayo-2.1-portable.zip`, et, si Inno Setup 6 est installé, l'installeur `Papagayo-2.1-installation.exe`
    (menu Démarrer, icône de bureau au choix, fichiers .pgo associés, désinstallation, en 8 langues).
    - Les exemples (lame, scared, vista, échantillons espagnols) sont inclus dans `Exemples`.
    - Numéro de version **2.1** dans « À propos » et dans les propriétés du fichier .exe ; il se règle
      au début de `Papagayo.pro`.
    - Voir `INSTALLATION_WINDOWS.md`, section 5.
    - Inno Setup est trouvé dans son dossier par défaut, version 6 ou 7, installé pour l'utilisateur
      (`AppData\Local\Programs`) ou pour tous (`Program Files`).

## Auteur de la version 2.1 (étape 39)

69. **Stéphan Lemaire** est indiqué comme auteur de la version 2.1 : dans le `README.md` (nouvelle section en
    tête, en français et en anglais), la fenêtre « À propos » (« Version 2.1 : Stéphan Lemaire © 2026 », traduit
    dans les 8 langues), les propriétés du fichier `Papagayo.exe`, l'installeur (Éditeur) et le `LISEZMOI.txt`
    de la version finale. Le copyright d'origine de Mike Clifton est gardé partout (licence GPL v3).

## Synchronisation automatique sur le son (étape 43)

70. **Nouveau bouton « ♪ Synchroniser sur le son… »** (à côté de **Découper**, aussi dans le menu **Édition**) :
    Papagayo écoute la chanson et place tout seul les phrases, les mots et les bouches là où on les entend.
    - Reconnaissance vocale libre **Vosk** (Apache 2.0), sans Internet une fois le modèle installé ;
      anglais, français, espagnol et italien (la langue de la voix).
    - **On ne fait écouter à Vosk que les mots du texte** (de toutes les voix du projet) : sur les
      exemples, 14 mots sur 14 retrouvés, à 0,4 image près du calage fait à la main ; exemple à
      2 voix : écart moyen 1,7 image.
    - Les mots reconnus sont appariés au texte dans l'ordre ; un mot apparié loin des autres mots de sa
      phrase (une autre voix qui dit le même mot) est écarté.
    - Les mots non reconnus sont placés entre leurs voisins (début de phrase collé au mot suivant, fin de
      phrase après le mot précédent, là où il y a du son) et **entourés de rouge** jusqu'à ce qu'on les
      déplace ou les corrige.
    - Avec une **sélection In/Out** : seules les phrases de la sélection, et seulement ce morceau du son.
    - Le texte est découpé d'abord s'il ne l'était pas ; **Ctrl+Z** annule toute la synchronisation.
    - **Modèles** (≈ 40 Mo par langue) : téléchargés une seule fois, sur demande, dans le dossier des
      réglages (`%APPDATA%\Lost Marble\Papagayo\vosk-models`) ; ou installés depuis un .zip déjà
      téléchargé (« J'ai déjà le fichier .zip… »).
    - L'écoute se fait dans un **petit programme séparé**, `vosk\papagayo-vosk.exe` (source :
      `vosk/papagayo-vosk.c`, compilé automatiquement par `Papagayo.pro`), avec `libvosk.dll` et ses propres
      DLL (`vosk/win64`) : elles diffèrent de celles de Qt et ne peuvent pas être chargées dans Papagayo.
      Si l'écoute échoue, Papagayo reste ouvert. Le dossier `vosk` est copié dans la version finale.
    - Barre de progression avec **Annuler** ; messages clairs (modèle absent, programme absent, aucun mot
      reconnu : vérifier la langue, ou utiliser une piste de la voix seule).
    - Traduit dans les 8 langues ; tutoriel : chapitre 4, avec 3 nouvelles captures (réelles).

## Synchronisation : débuts de phrase, avertissement ; Nouveau projet (étape 44)

71. **Débuts de phrase mieux placés** par la synchronisation automatique (signalé : en français comme en
    anglais, les débuts de phrase ne tombaient pas sur les paroles). Les mots non reconnus sont maintenant
    placés selon les **vraies phrases de Papagayo** (les lignes du texte), et plus selon la ponctuation :
    - début de ligne non entendu : collé juste avant le premier mot entendu de **sa** ligne (avant, une
      virgule comme dans « Chris, » le faisait partir au début du silence, voire de l'intro musicale) ;
    - mot du milieu non entendu : il remplit l'espace entre ses voisins (un mot chanté dure plus longtemps) ;
    - ligne entière non entendue : là où le son reprend après une respiration, en évitant les moments où
      une autre voix parle (Vosk entend aussi les mots des autres voix).
    Sur l'exemple à 2 voix : tous les débuts de phrase à 5 images près au pire (avant : jusqu'à 28),
    écart moyen des mots 1,1 à 1,3 image. Vérifié aussi : MP3 et WAV donnent le même résultat.
72. **Avertissement avant de synchroniser** : « La synchronisation automatique va replacer toutes les
    phrases de la voix … (ou : les phrases de la sélection In/Out). Le calage déjà fait sera remplacé.
    Ctrl+Z pourra l'annuler ensuite. Continuer ? » avec **Synchroniser / Annuler** et une case
    « Ne plus demander » ; réglable dans le menu **Édition → Demander avant de synchroniser**.
    Pas de question si rien n'est encore placé (texte jamais découpé).
73. **Fichier → Nouveau projet…** (Ctrl+N), en tête du menu Fichier : on choisit une chanson (fichiers audio
    seulement), puis viennent la question des images par seconde et l'enregistrement du projet.
    - Traduit dans les 8 langues ; tutoriel : chapitre 2 (nouveau projet), chapitre 4 (avertissement, avec
      sa capture), tableau des raccourcis (Ctrl+N).

## Synchronisation : chansons avec musique (étape 45)

74. **La synchronisation ne décroche plus après un passage instrumental** (signalé sur « It's Beginning To
    Look A Lot Like Christmas » : à partir de « And Mom and Dad… », plus rien ne suivait la musique).
    - Cause : dans la musique, la reconnaissance entend parfois de faux mots courts (« it's », « a »,
      « christmas »…). Ils accrochaient le 3ᵉ refrain au début du couplet suivant ; 16 mots étaient
      alors écrasés en quelques images et tout le reste était décalé.
    - Nouvelle règle : entre deux mots reconnus de phrases différentes, il doit rester assez de temps
      pour dire les mots entre eux (environ 0,12 s par mot). Sinon, le côté le moins fiable est
      rejeté : les mots courts ou qui reviennent souvent dans le texte (le refrain) comptent moins que
      les mots longs et rares (« grand », « sturdy »).
    - À nombre de mots égal, le même critère départage les groupes de mots d'une phrase.
    - Sur la chanson : « There's a tree in the Grand Hotel » et la suite tombent sur les mots entendus.
      Les exemples de test ne changent pas (écart moyen : 0,4 à 1,3 image par mot).

## Synchronisation : piste de voix seule (étape 46)

75. **Meilleure écoute** : le son est maintenant converti en 16 kHz avec un vrai filtre (sinus cardinal
    fenêtré, comme les convertisseurs audio). Avant, une simple moyenne laissait les aigus se replier
    dans la voix. Sur la piste de voix de « It's Beginning To Look A Lot Like Christmas », le 4ᵉ refrain
    (« beginning » vers l'image 2098) est maintenant reconnu.
76. **Les mots chantés suivent la voix** : sans musique, les pauses de la voix (0,3 s ou plus) sont
    nettes. La fin d'une phrase s'étire jusqu'à la pause, et le début de la phrase suivante part là où
    la voix reprend (au plus 4 fois la durée habituelle des mots). Sur la chanson, le 4ᵉ refrain part à
    2087 au lieu de 2191, et « Soon the bells » à 2198 au lieu de 2244.
    - Les exemples de test ne changent pas ; avec la musique, rien ne se dégrade.
    - Tutoriel (8 langues) : la méthode avec une piste de voix seule (Ultimate Vocal Remover, même
      durée, puis exporter comme d'habitude).

## Isolation de la voix intégrée (étape 47)

77. **« Isoler la voix d'abord »** : une case dans l'avertissement avant de synchroniser (au-dessus de
    « Ne plus demander »), aussi dans le menu **Édition** (« Isoler la voix avant de synchroniser »).
    Papagayo s'en souvient.
    - La musique est retirée par le modèle gratuit **Kim_Vocal_2** d'Ultimate Vocal Remover (MDX-Net,
      64 Mo), téléchargé une seule fois dans le dossier des réglages (ou « J'ai déjà le fichier
      .onnx… »). Le calcul se fait dans un petit programme à part, `vocals/papagayo-vocals.exe` (C), avec
      **ONNX Runtime** de Microsoft (`onnxruntime.dll`, licence MIT, 16 Mo). Il donne le même résultat
      que le traitement d'UVR (vérifié contre un prototype : écart −76 dB).
    - Durée : 2 à 4 minutes pour une chanson, avec une fenêtre de progression et Annuler. La voix est
      ensuite gardée à côté de la chanson, « chanson (voix).wav » (c'est un vrai fichier son qu'on peut
      écouter), et relue les fois suivantes (moins d'une seconde) tant que la chanson n'a pas changé.
    - Le projet garde la vraie chanson : on entend toujours la musique, la voix ne sert qu'à l'écoute.
    - Si le runtime Visual C++ de Microsoft manque sous Windows, Papagayo l'explique et donne le lien
      de téléchargement gratuit.
78. **Placement des phrases non entendues, amélioré avec une piste de voix** : chaque phrase démarre sur
    la reprise de la voix la plus proche de sa place attendue (au lieu d'être répartie à intervalles
    réguliers) ; un ou deux petits mots fréquents (« to », « a ») ne suffisent plus à placer une
    longue phrase. Sur « It's Beginning To Look A Lot Like Christmas », la voix d'UVR et celle de
    Papagayo donnent les mêmes débuts de phrase (4ᵉ refrain à 2087, « Soon the bells » à 2198,
    « Everywhere you go » à 1802, « There's a tree » à 1880).
79. Tutoriel (8 langues) : la case et le menu, la capture de l'avertissement refaite ; 18 nouveaux textes
    traduits. Nouveau banc d'essai t50 (16 vérifications).

## Glisser, cadenas, paroles, sélection (étape 48)

80. **La barre reste à sa place pendant qu'on glisse ou étire** une phrase, un mot ou une bouche, et sans
    son : on place d'abord la barre au bon endroit, puis on amène le mot contre elle. (Glisser dans
    l'onde elle-même fait toujours entendre le son sous la souris.)
81. **La moitié du haut d'un mot le déplace toujours en entier** (curseur en main), même un mot court de
    deux images qu'il fallait étirer avant de pouvoir le déplacer ; la moitié du bas étire ses bords.
82. **Cadenas sur les phrases** : clic droit sur une phrase → « Verrouiller cette phrase », ou
    Édition → « Verrouiller les phrases de la sélection » (Ctrl+L) pour la sélection In/Out ;
    « Déverrouiller toutes les phrases ». Un cadenas s'affiche au bout de la phrase, et ni elle, ni ses
    mots, ni ses bouches ne bougent plus (un clic dessus place juste la barre).
    - Possible seulement après « Synchroniser sur le son » ; tant qu'un cadenas est posé, la
      synchronisation n'est plus possible (bouton grisé, l'info-bulle explique pourquoi) ;
      **Découper** retire les cadenas (sa question le dit).
    - Enregistré dans le .pgo (section « phrase_locks » à la fin, ignorée par l'ancien Papagayo) et
      dans l'historique d'annulation. Modifier le texte garde le cadenas des phrases inchangées.
83. **Nouveau projet : « Ouvrir un fichier de paroles (.txt) ? »** après la fenêtre d'enregistrement.
    Oui → le fichier choisi remplit la voix (UTF-8 ou ancien encodage, fins de ligne Windows) et les
    phrases sont découpées.
84. **La sélection suit le mot étiré** : si le point In est pile sur le début du premier mot (ou le
    point Out pile sur la fin du dernier), étirer ce bord emmène la sélection avec lui.
85. Traduit dans les 8 langues ; tutoriel : section « Les cadenas », glisser par le haut, barre
    immobile, sélection qui suit, fichier de paroles ; capture du menu Édition refaite. Banc d'essai t51
    (25 vérifications) ; t42 vérifie la question des paroles.

## Isolation sur la carte graphique, cadenas sans synchro (étape 49)

86. **L'isolation de la voix utilise la carte graphique** : ONNX Runtime en version **DirectML**
    (`onnxruntime.dll` 1.24.4 + `DirectML.dll`, paquet officiel de Microsoft, licence MIT). Toute carte
    DirectX 12 (NVIDIA, AMD, Intel) ; s'il y en a plusieurs, celle qui a le plus de mémoire vidéo (sur un
    portable, la RTX plutôt que la puce intégrée). Si la carte n'est pas utilisable : le processeur,
    tout seul.
    - Avant, tout se faisait sur le processeur (près de 10 minutes signalées pour une chanson).
    - Les deux canaux stéréo passent maintenant ensemble dans chaque FFT : la part du calcul faite par
      Papagayo est deux fois plus rapide, pour un résultat identique (écart −134 dB).
87. **Le temps restant est mesuré** au lieu d'un « 2 à 4 minutes » fixe : la fenêtre indique où se fait le
    calcul (« Sur la carte graphique : NVIDIA GeForce RTX… » ou « Sur le processeur ») et le temps
    restant, recalculé en cours de route.
88. **Cadenas possibles sans synchroniser** (mots placés à la main) ; la synchro reste bloquée tant qu'un
    cadenas est posé, et Découper les retire.
89. **« Déverrouiller les phrases de la sélection »** dans le menu du clic droit et dans le menu Édition
    (Ctrl+Maj+L).
90. Traduit dans les 8 langues ; tutoriel mis à jour. t50 et t51 : 5 vérifications de plus.

## Texte d'une nouvelle voix (étape 50)

91. **Nouvelle voix : Papagayo demande son texte**, juste après l'ajout (bouton Nouveau de la liste des
    voix) :
    - « Ouvrir un fichier de paroles (.txt)... » (comme pour un nouveau projet) ;
    - « Copier le texte de la voix : » une autre voix qui a déjà du texte (liste déroulante), avec sa
      langue ; grisé si aucune voix n'a encore de texte ;
    - « Laisser vide (le taper plus tard) ». Annuler laisse aussi la voix vide.
    Le texte est découpé en phrases tout de suite ; Ctrl+Z annule le texte, puis la voix.
    Traduit dans les 8 langues ; tutoriel mis à jour. Banc d'essai t52 (7 vérifications).

## Règle In/Out au clic, voix : affichage, Cloner, confirmation (étape 51)

92. **Règle (timeline) au clic** : sans sélection, un clic pose le point In (la sélection va jusqu'à la
    fin, comme avant) ; un clic **à droite du In** pose le point Out à cet endroit ; une fois In et Out
    posés, les autres clics dans la règle ne changent plus rien (une info-bulle explique : glisser les
    repères, ou clic droit → Effacer la sélection). Glisser les repères et Maj+clic marchent toujours.
93. **Nouvelle voix affichée** à la fermeture de sa fenêtre : sélectionnée dans la liste, son nom, son
    texte, sa langue, et l'onde redessinée (avant, l'onde montrait encore la voix précédente quand la
    nouvelle était vide).
94. **Bouton « Cloner »** entre Nouvelle et Supprimer : une copie de la voix sélectionnée — texte,
    phrases, mots, bouches, positions, langue, cadenas — nommée « … (copie) », placée juste après elle
    et affichée ; une étape d'annulation.
95. **Supprimer une voix demande confirmation** (avec son nom ; Non par défaut ; Ctrl+Z la ramène).
96. Traduit dans les 8 langues ; tutoriel et captures mis à jour. Banc d'essai t53 (16 vérifications) ; t12 vérifie la nouvelle règle des clics.

## Double-clic = zoom sur la sélection, touches 1 2 3 4 (étape 52)

97. **Double-clic dans la sélection In/Out** (dans la règle, ou dans l'onde entre les boîtes) : zoom sur
    la sélection (comme le bouton « Zoom sur la sélection »). Hors de la sélection, rien ; sur une phrase,
    un mot ou une bouche, le double-clic garde son rôle (jouer). Rien n'entre dans l'annulation.
98. **Touches 1, 2, 3, 4 : vitesses de lecture** 1×, ¾×, ½×, ¼× ; aussi dans le menu Lecture (cochée =
    vitesse actuelle), et rappelées dans l'info-bulle de la liste des vitesses. Dans un champ de texte,
    les touches tapent leur chiffre.
99. Traduit dans les 8 langues ; tutoriel (règle, tableau des raccourcis) et capture du menu Lecture
    mis à jour. Banc d'essai t54 (11 vérifications).

## Lignes guides d'une phrase (étape 53)

100. **Quand on tient une phrase** (bouton gauche, pour la déplacer ou l'étirer), une fine ligne vert
     foncé part de chaque bout de sa boîte et descend jusqu'aux 7/8 de l'onde, sans toucher les
     bouches ; les lignes suivent la boîte et disparaissent au relâchement. Tutoriel (8 langues) ;
     t51 : 3 vérifications de plus (pixels des lignes avant, pendant, après).
     - (étape 54) Correctif : les lignes n'apparaissaient qu'au premier mouvement de la souris ; la
       vue est maintenant redessinée dès l'appui. Le test lit désormais l'écran réel (la capture
       d'avant redessinait la vue et cachait le défaut).

## Règle en minutes:secondes (étape 55)

101. **Affichage → « Règle en minutes:secondes »** (case à cocher, retenue) : la règle affiche des temps
     au lieu des numéros d'images — 0:05, 1:30, ou 0:01.25 quand on zoome (repères tous les 0,1, 0,2,
     0,25 ou 0,5 s quand cela tombe sur des images entières, sinon toutes les 1, 2, 5… secondes) ;
     au-delà d'une heure, 1:02:03. Le temps est celui du début de l'image. Décochée : les numéros
     d'images, comme avant. Traduit dans les 8 langues ; tutoriel (la règle) et capture du menu
     Affichage mis à jour. t54 : 4 vérifications de plus.

## Guide ukrainien relu, capture « modèle de langue » (étape 56)

102. **Texte ukrainien du guide relu par une locutrice** : « форми рота » au lieu de « роти » pour les bouches,
     « аудіофайл / аудіодоріжка » pour le fichier son, style plus soutenu, chapitres 1 à 12.
103. **Capture « autosync_model » corrigée dans les 8 langues** : elle montrait l'avertissement de remplacement
     au lieu de la fenêtre de téléchargement du modèle de langue (la question « Demander avant » est
     désactivée le temps de la capture).
104. **Interface ukrainienne alignée sur le guide** : « форми рота » partout (case « Форми рота », messages,
     avertissement de synchronisation, clonage, suppression d'une voix, dictionnaire).

## Guide PDF mis en page, 8 langues, ouvert par F1 (étapes 58 et 59)

105. **Nouveau guide utilisateur en PDF** (A4, 15 pages) dans les 8 langues, d'après la maquette française :
     couverture, sommaire cliquable, « premier projet en 5 étapes », encadrés Conseil / Attention, tableaux de
     touches. Les noms de menus et de boutons viennent des traductions de l'interface. Source : `tools/guide/`.
106. **F1 ouvre le guide PDF** (Aide → Guide utilisateur (PDF)) de la langue de l'interface, dans le navigateur
     par défaut de Windows (sinon le lecteur PDF par défaut). Les 8 PDF sont intégrés au programme (`rsrc/guide`);
     celui de la langue est copié dans `%APPDATA%\Lost Marble\Papagayo\guide` et recopié s'il change. Il
     remplace l'ancienne fenêtre de tutoriel.

## Mode clair / mode sombre (étape 60)

107. **Affichage → Thème** : Automatique (comme Windows, par défaut ; suit aussi un changement de Windows pendant
     que Papagayo est ouvert), Clair ou Sombre. Le choix est gardé. En sombre : fenêtres, ligne de temps (onde,
     phrases, mots, bouches, règle, lignes guides, cadenas), aperçu de la chanson, cadres, barre d'outils et
     bouton Arrêt adaptés ; le cadre de la bouche reste blanc (dessins en traits noirs). Sur l'ancien style
     Windows (sans thème sombre), le style Fusion est utilisé en sombre.

## Jeux de bouches personnels (étape 61)

108. **Affichage → Jeux de bouches** (aussi par clic droit sur la bouche) : *Ajouter un jeu de bouches…* (un dossier
     avec une image par forme de bouche : AI, E, O, U, L, WQ, MBP, FV, etc, rest ; PNG, JPG, BMP, GIF, TIFF ; un dossier
     incomplet est refusé avec la liste des images manquantes), *Retirer le jeu de bouches* (seulement les siens),
     *Créer un modèle de jeu de bouches…* (les 10 images de Bouche 1 et un LISEZMOI traduit). Les jeux ajoutés sont
     gardés ; un dossier introuvable au démarrage est caché puis revient. L'image est montrée entière, centrée, sur
     fond blanc. Le jeu de bouches choisi est maintenant mémorisé (avant : toujours Bouche 1).
109. **Guide PDF** : chapitre 13 « Vos propres bouches » et ligne sur le thème au chapitre 12, dans les 8 langues ;
     captures d'écran refaites (nouveaux menus).

## Flèches du clavier, clic droit sur un mot verrouillé (étape 62)

110. **Flèches gauche / droite** : le curseur recule / avance d'une image et le son de cette image seulement est
     joué, le curseur restant sur l'image pendant le son (en appuyant vite, on entend la chanson image par image) ; **Maj + flèche** : une seconde. Pendant la lecture, une
     flèche met en pause puis avance. Dans un champ de texte, les flèches gardent leur rôle habituel. Aussi dans
     le menu Lecture (Image précédente / suivante, Reculer / Avancer d'une seconde). Guide : ligne dans les raccourcis.
111. **Clic droit sur un mot d'une phrase verrouillée** : plus de fenêtre de correction du mot ; le menu de la
     phrase s'ouvre (Déverrouiller cette phrase / toutes les phrases).

## Nouvelle disposition, zones redimensionnables (étape 66)

112. **Onde sur toute la largeur** ; en dessous, côte à côte : Voix actuelle, Liste des voix, Bouche (maintenant dans
     un cadre titré). IPS et le jeu de bouches sont fixes à droite de la barre d'outils. Des **barres à glisser**
     règlent la hauteur de l'onde et les largeurs des trois zones ; la disposition est mémorisée, *Affichage →
     Réinitialiser la disposition* la remet. La bouche grandit avec sa zone en gardant ses proportions.
113. **Guide** : captures refaites avec la nouvelle disposition ; phrase sur les barres au chapitre 1.

## Jeu de bouches dans la Liste des voix (étape 67)

114. Le choix du jeu de bouches est en haut de la zone *Liste des voix* (« Jeu de bouches : »), IPS reste seul à droite
     de la barre d'outils. Les boutons Nouvelle / Cloner / Supprimer ne sont plus coupés quand la zone est étroite
     (la zone ne descend plus sous leur largeur), et la liste occupe toute la largeur de sa zone.

## Bouche flottante (étape 68)

115. **La bouche peut flotter** dans sa propre petite fenêtre (toujours au-dessus de Papagayo, redimensionnable, la
     bouche grandit avec elle) : bouton en haut à droite du cadre Bouche, double-clic sur son titre, ou en tirant
     son titre. **Retour à sa place** en la ramenant dessus (la place devient bleue, on relâche), par un double-clic
     sur son titre ou son bouton ; elle retrouve sa largeur. L'état et la position sont gardés ; *Réinitialiser la
     disposition* la rattache. Guide : phrase au chapitre 1.

## Main pour déplacer la bouche (étape 69)

116. Le **curseur de déplacement** (4 flèches) apparaît sur le titre « Bouche » du cadre (là où on l'attrape pour la
     détacher), sur la barre de titre de la fenêtre flottante, et pendant qu'on la déplace (étape 70 ; étape 69 :
     une main).

## Lecture bloquée après les flèches (étape 71)

117. **Bug** : après une flèche, si on mettait en pause (Espace) pendant le son de l'image puis qu'on relançait la
     lecture, le curseur ne bougeait plus et la bouche restait figée (le son jouait). L'indicateur « curseur immobile
     pendant le son d'une image » restait actif. Il est maintenant effacé à la pause, à la fin du son de l'image et à
     la reprise, et ne s'applique plus qu'au son d'une image. Test ajouté (reproduit le bug avant correction).

## Molette : défilement de la ligne de temps (étape 72)

118. La **molette seule** sur l'onde fait défiler la ligne de temps vers la droite (molette vers soi) ou vers la gauche
     (vers l'avant), d'un huitième de la largeur visible par cran ; le curseur reste sur son image. Molette
     horizontale et pavé tactile aussi. **Ctrl + molette** zoome toujours. Guide : chapitre 9.

## Proposer le dernier projet au démarrage (étape 73)

119. **Au démarrage** (sans fichier donné), Papagayo demande « Ouvrir le dernier projet ? » avec le nom et le chemin du
     plus récent projet .pgo encore présent (Oui par défaut). Case « Ne plus demander » ; réglage dans *Fichier →
     Proposer le dernier projet au démarrage*. Pas de question s'il n'y a aucun projet récent. Guide : chapitre 2.

## Phrase verrouillée en rouge (étape 74)

120. Une **phrase verrouillée est rouge** (fond et contour, en clair comme en sombre) au lieu de verte ; elle redevient
     verte quand on la déverrouille. Guide : chapitre 4.

## Nouvelles icônes de la barre d'outils (étape 75)

121. **Icônes redessinées**, plates et colorées : fichiers (dossier vert, disquette bleue, dossier orange), lecture en
     tuiles (début/fin sarcelle, lecture verte, pause orange, arrêt rouge, boucle bleue puis verte), zoom en tuiles
     violettes, sélection In/Out en tuiles bleu ardoise. Sources vectorielles dans `tools/icons/` ; PNG en 32 et 64 px
     (@2x, pris automatiquement sur les écrans haute résolution). L'ancien éclaircissement du bouton Arrêt en mode
     sombre est retiré.

## Guide PDF en vectoriel (étape 76)

122. **Les captures du guide sont des dessins vectoriels** (SVG dessiné par Papagayo lui-même) au lieu de photos d'écran :
     texte, cadres, boutons et onde restent nets à tout zoom et à l'impression ; le texte des captures est
     sélectionnable. Les repères numérotés sont aussi vectoriels. Les PDF ne grossissent pas (environ 0,7 Mo chacun).
     Seule la liste des langues reste une image. Nouvelles icônes visibles dans les captures.
123. **Renommer une voix dans la Liste des voix** (étape 77) : double-clic sur la voix, touche F2,
     ou clic droit → Renommer (le menu propose aussi Cloner et Supprimer). Entrée valide, Échap annule.
     Un nom vide est refusé (l'ancien revient). Le champ « Nom de la voix » suit, Ctrl+Z annule.
124. **Une phrase verrouillée ne peut plus être effacée ni modifiée dans le texte parlé** (étape 78).
     Effacer sa ligne, changer un de ses mots, tout sélectionner puis effacer, couper ou coller par-dessus :
     le texte revient tel quel, avec un bip, une bulle sous le curseur et un message dans la barre d'état.
     Les phrases non verrouillées restent modifiables normalement. Ouvrir des paroles (.txt) qui
     feraient disparaître une phrase verrouillée est aussi refusé, avec un message.
125. **Texte parlé : les phrases verrouillées sont surlignées en rouge** (étape 79), dans le même rouge
     que dans la ligne de temps (clair ou sombre selon le thème). Le rouge part dès qu'on déverrouille.
126. **Pas de nouvelle ligne sans place dans la ligne de temps** (étape 79). Une fois la voix synchronisée,
     une ligne ajoutée (ou modifiée) doit tenir dans l'espace libre entre les phrases qui restent :
     au moins une image par mot et deux par phrase. Sinon le texte revient tel quel, avec un bip et le
     message « Pas de place dans la ligne de temps pour cette phrase ». Une ligne vide reste permise.
     Avant la synchronisation, rien ne change (les phrases sont seulement réparties sur le son).
127. **Petites lignes orange quand on tient un mot avec la souris** (étape 79), comme les lignes vertes
     d'une phrase : une à chaque bout du mot, plus longues, jusque juste au-dessus des phonèmes.
128. **Synchroniser une seule phrase sur le son** (étape 80) : clic droit sur une phrase →
     « Synchroniser cette phrase sur le son ». Seul le son entre la phrase d'avant et celle d'après est
     écouté, et seule cette phrase (ses mots, ses bouches) est replacée ; les autres ne bougent pas.
     Ça fonctionne même si d'autres phrases sont verrouillées (la phrase choisie doit être déverrouillée).
     Question avant (avec « Isoler la voix »), message de résultat, une étape Ctrl+Z.
     S'il n'y a pas assez de place entre les voisines : refusé, avec un message.
129. **Lire en boucle avec une sélection** (étape 81) : activer le bouton Boucle (ou la touche L, ou le menu)
     quand une sélection In/Out existe lance tout de suite la lecture de la sélection, depuis In, en boucle.
     Si la lecture est déjà en cours dans la sélection, elle continue sans revenir au début.
     Sans sélection, le bouton s'active seulement, comme avant.
130. **Ctrl+Z après avoir effacé une phrase ou un mot dans le texte parlé** (étape 82) : tout revient
     exactement (calage de la phrase, ses mots et ses bouches). Avant, Ctrl+Z dans la zone de texte
     utilisait l'annulation propre de la zone, qui ne remettait que le texte : la phrase était refaite
     comme une nouvelle, sans son calage. Ctrl+Z / Ctrl+Y dans le texte utilisent maintenant
     l'historique du projet. Effacer une phrase est une étape à part (la frappe autour reste groupée).
131. **Étirer une phrase par un bout** (étape 82) : seul le premier mot (début) ou le dernier mot (fin)
     s'étire ou raccourcit avec elle ; les mots du milieu ne bougent pas. On s'arrête contre la phrase
     voisine et au minimum du mot. Plus de question « déplacer ses mots ? » dans ce cas (elle reste
     quand on déplace la phrase entière).
132. **Changer un mot dans le texte parlé ne touche plus aux autres mots** (étape 83). Seuls les mots
     changés sont remplacés : le nouveau mot prend exactement le temps de l'ancien, avec ses nouvelles
     bouches, et il est encadré de rouge. Un mot effacé laisse un trou, les autres ne bougent pas.
     Un mot ajouté prend l'espace libre entre ses voisins ; s'il n'y en a pas, le mot d'avant (puis
     celui d'après) lui prête du temps et est encadré de rouge lui aussi. Le cadre rouge part dès qu'on
     déplace une de ses bouches (ou qu'on corrige sa prononciation). Il est gardé par Ctrl+Z / Ctrl+Y
     et enregistré dans le .pgo (section edited_words). Une ligne réécrite en entier (aucun mot en
     commun) est refaite comme avant.
133. **Espaces ajoutés ou enlevés entre deux mots du texte parlé : aucun changement** (étape 83).
134. **Étirer ou rétrécir un mot garde ses bouches à leur place** (étape 84). En tirant le début, seule
     la première bouche suit le début ; en tirant la fin, aucune ne bouge. Une bouche sur le chemin est
     poussée (une image chacune) et retrouve sa place si on revient en arrière dans le même glisser.
     Avant, toutes les bouches du mot étaient réparties de nouveau à chaque mouvement.
135. **En tirant la fin d'un mot, la dernière bouche suit la fin** (étape 85) : elle se déplace d'autant
     que la fin, sans dépasser la bouche d'avant (sauf si la fin la pousse) ; les autres ne bougent pas.
136. **Le haut d'un mot ne le déplace que pour les mots de deux images** (étape 86). Un mot plus long
     se déplace par son milieu et s'étire par ses bords, sur toute sa hauteur, comme une phrase.
     Guide PDF mis à jour dans les 8 langues.
137. **Bouches collées : elles restent collées en suivant le bord** (étape 86). Quand on étire ou
     rétrécit un mot, les bouches collées à la première (même image ou images voisines) suivent le
     début ensemble ; celles collées à la dernière suivent la fin ensemble. Les autres restent en place.
138. **Le milieu d'un mot ou d'une phrase est maintenant bien centré** (étape 87). Avant, le calcul
     arrondissait vers le début : dans un mot de 4 images, seule la 2ᵉ était le milieu et la 3ᵉ tirait
     la fin. Maintenant : 1 début, 2 et 3 milieu, 4 fin (5 images : 2 début, 1 milieu, 2 fin ;
     6 images : 2, 2, 2). Pareil pour les phrases.
139. **Bouches toutes collées au début d'un mot : tirer la fin ne les fait plus suivre** (étape 88).
     Si les bouches collées au début vont jusqu'à la dernière (ex. « J'ai » : etc E), elles
     appartiennent au début : tirer la fin ne les sépare pas et ne les déplace pas (elles ne sont
     poussées que si la fin revient par-dessus). Tirer le début les fait suivre ensemble.
140. **La fenêtre Bouche n'est jamais plus étroite que la Liste des voix au minimum** (étape 89),
     à sa place comme en fenêtre flottante, pour que l'image de la bouche reste lisible. La limite suit
     la langue de l'interface et le jeu de bouches (les textes changent la largeur de la liste).
141. **Version 3.0, et recherche d'une nouvelle version sur GitHub** (étape 90). Le numéro passe à 3.0
     (Papagayo.pro, À propos, installateur, zip portable, README). Papagayo interroge les Releases du
     projet `Chip819/Papagayo-Multilingual` : au démarrage (une fois par jour, en arrière-plan, rien
     n'est affiché s'il est à jour ou hors ligne) et par **Aide → Rechercher une mise à jour...**.
     Si une version plus récente existe : message avec les nouveautés écrites sur GitHub, boutons
     Télécharger (ouvre la page dans le navigateur), Plus tard, Ignorer cette version, et une case pour
     la vérification au démarrage (aussi dans le menu Aide). Traduit dans les 8 langues ; guide PDF
     (chapitre 12) mis à jour. Rien n'est installé automatiquement. Marche à suivre pour publier une
     version : INSTALLATION_WINDOWS.md, section 5.
142. **Stop après une pause pendant la lecture d'une phrase double-cliquée** (étape 90) : le curseur
     revient de nouveau au début de la phrase (cassé par l'étape 71 : la reprise oubliait la phrase).
143. **À propos de Papagayo mentionne xLights** (étape 91) : « … pour Anime Studio Pro (anciennement
     Lost Marble's Moho) et pour xLights, qui ouvre directement ses fichiers .pgo », avec le lien
     xlights.org. Traduit dans les 8 langues.
144. **À propos : mentions mises à jour** (étape 92). Retiré : « Code de prononciation espagnole fourni
     par Myles Strous » (l'espagnol est maintenant fait par les règles écrites pour cette version,
     romancebreakdown.cpp) et « Certaines icônes fournies par GLYPHICONS.com » (toutes les icônes
     de la barre d'outils ont été redessinées à l'étape 75). Précisé : le dictionnaire de Carnegie
     Mellon sert à l'anglais. Ajouté : Vosk (Alpha Cephei) pour la synchronisation automatique, le
     modèle Kim Vocal 2 (Ultimate Vocal Remover) et ONNX Runtime pour l'isolation de la voix.
145. **Ctrl pour rétrécir une phrase au-delà du minimum de son mot du bord** (étape 93). En tirant un bord
     vers l'intérieur avec Ctrl, le mot du bord, à son minimum, pousse les mots suivants : les silences se
     ferment, puis les mots rétrécissent à leur tour (bouches selon les règles des étapes 84-88), jusqu'au
     minimum de la phrase. Les mots poussés sont encadrés de rouge. Revenir en arrière dans le même glisser
     remet tout en place. Sans Ctrl, rien ne change. En passant : étirer une phrase par un bord garde
     maintenant les bouches du mot du bord à leur place, comme pour un mot (avant, elles étaient réparties).
146. **Aimant** (étape 93) : bouton dans la barre d'outils, Affichage → Aimant, touche M (retenu). Les bords
     étirés ou déplacés (phrases, mots, bouches) se collent au point In, au point Out et à la barre de
     lecture, à moins de 8 pixels ; la ligne visée s'allume en rose. Alt tenu : pas d'aimant.
     Guide PDF mis à jour dans les 8 langues.
147. **Clic droit sur une phrase → « Sélectionner cette phrase »** (étapes 94-95) : la phrase devient la
     sélection In/Out (elle remplace celle qui existait ; grisé si c'est déjà la sélection). Ctrl+Z
     remet l'ancienne sélection. (À l'étape 94, le clic droit sélectionnait tout seul : remplacé par ce
     choix dans le menu à l'étape 95.)
148. **Raccourcir le premier ou le dernier mot par son bord extérieur : la phrase suit** (étape 94).
     Le début (ou la fin) de la phrase reste collé au mot ; en revenant dans le même glisser, la phrase
     revient aussi. Un mot du milieu ne change pas la phrase. Depuis l'étape 96, vers l'extérieur aussi :
     la phrase s'allonge avec son premier ou son dernier mot, jusqu'à la phrase voisine (ou la fin du son).
149. **Lecture avec une sélection : toujours à partir du curseur** (étape 97). Avant, un curseur placé
     après la sélection faisait rejouer la sélection, alors qu'avant elle la lecture partait du curseur.
     Maintenant, après la sélection, la lecture part du curseur et va jusqu'à la fin du son. Avant ou dans
     la sélection : du curseur jusqu'au point Out, comme avant. Avec la boucle en marche, la sélection
     est jouée comme avant.
150. **Rétrécir une phrase sans Ctrl : le mot du bord est entraîné dans le silence** (étape 98). Quand le
     premier (ou le dernier) mot est à son minimum, la phrase continue de rétrécir en l'entraînant, avec
     ses bouches, dans le silence qui le sépare du mot suivant ; elle s'arrête quand il le touche (les
     autres mots ne bougent pas). Le mot entraîné est encadré de rouge. Ctrl permet ensuite de pousser
     les mots suivants (étape 93).
151. **La sélection suit la phrase sélectionnée** (étape 99). La sélection In/Out posée sur une phrase
     suit déjà son bord étiré ou rétréci ; maintenant aussi quand on tire son premier ou son dernier
     mot (la phrase suit le mot, la sélection suit la phrase), et quand on déplace la phrase en entier
     (la sélection exactement sur la phrase se déplace avec elle). Une autre sélection ne bouge pas.
152. **Aimant pour les points In et Out** (étape 100). Quand on tire le point In ou le point Out sur la
     ligne de temps, il se colle au début ou à la fin d'une phrase (de la voix en cours) à moins de
     8 pixels ; la ligne visée s'allume en rose. Alt tenu : pas d'aimant. Bulle d'aide du bouton et
     guide PDF mis à jour dans les 8 langues.
153. **Version 3.1** (étapes 101-102 ; 3.0.1 puis 3.1) : numéro dans Papagayo.pro, l'installeur et le README.
154. **NOTES_VERSIONS.md** (étape 103) remplace NOTES_VERSION_2.1.md : les notes de la 3.1 et de la 3.0
     en haut (français et anglais), celles de la 2.1 gardées en dessous.

## Pas encore traité (étapes suivantes)

- Rien en attente.
