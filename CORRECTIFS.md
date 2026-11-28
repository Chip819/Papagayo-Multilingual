# Correctifs – étape 1 (stabilité et pertes de données)

Base : Papagayo 2.0b1 (C++/Qt 5). Fichiers modifiés : `src/lipsyncdoc.cpp/.h`, `src/mainwindow.cpp/.h`.
Compilé et testé avec Qt 5.15 et Qt 6 (Linux), et vérifié avec un compilateur Windows (MinGW) :
624 tests automatisés, tous réussis, dont de vrais glisser-déposer à la souris et de vrais raccourcis clavier, plus un banc d'essai de 284 mots français.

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

## Pas encore traité (étapes suivantes)

- Rien en attente.
