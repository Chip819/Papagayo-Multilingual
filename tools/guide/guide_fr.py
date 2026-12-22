from gen import *

STRINGS = dict(
    language="Français", guide="Guide utilisateur", contents="Sommaire", practical="Guide pratique",
    cover_title="Guide utilisateur",
    cover_sub="Synchronisation des mouvements des lèvres avec la voix et export des animations",
    cover_text="Du fichier audio et du texte au calage précis des formes de bouche (visèmes) sur la ligne de temps.",
    toc_sub="Cliquez sur un chapitre pour y accéder.",
    toc=[("01", "La fenêtre de Papagayo"), ("02", "Ouvrir un son ou un projet"), ("03", "Le texte et le découpage"),
         ("04", "Ajuster le calage"), ("05", "Corriger un mot"), ("06", "Le dictionnaire personnel"),
         ("07", "Écouter"), ("08", "La sélection In / Out"), ("09", "Zoom et déplacement"),
         ("10", "Plusieurs voix"), ("11", "Images par seconde et export"),
         ("12", "Annuler, enregistrer, langue et raccourcis"),
         ("13", 'Vos propres bouches')],
    quick_title="Votre premier projet en 5 étapes",
    quick=[("Ouvrir le son", "Ctrl+O"), ("Saisir le texte", "Une phrase par ligne"),
           ("Choisir la langue", "Découpage phonétique"), ("Synchroniser", "Vérifier les mots"),
           ("Exporter", "Format sous le texte")],
    quick_after="Après la synchronisation automatique, vérifiez les mots non reconnus et ajustez-les à la main au besoin.",
)

PAGES = [
("01", "La fenêtre de Papagayo", "Les principaux éléments de l’interface avec un projet ouvert.", [
    Fig("main_numbered", "Fenêtre principale avec les éléments numérotés de 1 à 12."),
    Legend(("Menus", "Fichier, Édition, Affichage, Lecture, Aide."),
           ("Barre d’outils", "Fichier, lecture, zoom et sélection."),
           ("Ligne de temps", "Onde sonore, règle en images, phrases (vert), mots (orangé), bouches (rose)."),
           ("Forme de bouche", "Correspond à l’image où se trouve le curseur."),
           ("Jeu de bouches", "Utilisé pour l’aperçu."),
           ("Nom de la voix", "Nom de la voix active."),
           ("Aperçu de la chanson", "Onde sonore, curseur rouge et sélection."),
           ("Texte parlé", "Texte de la voix active."),
           ("Découpage phonétique", "Langue de découpage et bouton « Découper »."),
           ("Export", "Format et bouton « Exporter… »."),
           ("Liste des voix", "Toutes les voix du projet."),
           ("Images par seconde", "Fréquence du projet (IPS / FPS).")),
    P('<b>Glissez les barres</b> entre l’onde et les zones du bas, et entre les zones, pour changer leurs tailles. La disposition est mémorisée ; <b>Affichage → Réinitialiser la disposition</b> la remet comme à l’origine. La bouche peut flotter dans sa propre fenêtre : son bouton en haut à droite, ou tirez son titre ; ramenez-la sur sa place (elle devient bleue) ou double-cliquez son titre.'),
]),
("02", "Ouvrir un son ou un projet", "Commencez à partir d’un fichier audio ou d’un projet enregistré.", [
    P("Utilisez <b>Fichier → Ouvrir</b> (Ctrl+O) ou glissez un fichier dans la fenêtre. Papagayo prend en charge "
      "les fichiers audio <b>WAV, AIFF et MP3</b>, ainsi que ses projets <b>.pgo</b>. À l’ouverture d’une chanson "
      "(et non d’un .pgo), il demande aussi la fréquence d’images et propose d’enregistrer le nouveau projet."),
    H3("Créer un nouveau projet"),
    Side([Steps("Choisissez <b>Fichier → Nouveau projet…</b> (Ctrl+N), puis la chanson.",
                "Indiquez le <b>nombre d’images par seconde</b>. Le dernier choix est proposé par défaut.",
                "Enregistrez le projet. Papagayo propose de le placer à côté de la chanson, avec le même nom.",
                "Si vous le souhaitez, ouvrez un <b>fichier de paroles</b> (.txt, une phrase par ligne). "
                "Le texte est ajouté directement à la voix.")],
         Fig("new_fps", "Boîte de dialogue : images par seconde."), 54),
    Tip("Conseil : choisir la fréquence",
        "Pour xLights, <b>20 IPS</b> correspondent à un minutage de 50 ms, <b>40 IPS</b> à 25 ms. "
        "Pour le cinéma, choisissez 24 IPS ; pour la vidéo, 25 ou 30 IPS."),
    Warn("Annulation", "À l’ouverture d’une chanson, si vous cliquez sur <b>Annuler</b> dans la première boîte "
         "de dialogue, aucun fichier ne s’ouvre."),
]),
("02", "Gérer les fichiers du projet", "Projets récents et récupération d’un fichier audio déplacé.", [
    Fig("menu_file", "Menu « Fichier » et liste des projets récents.", 74),
    Bullets("<b>Ouvrir un projet récent</b> : les 10 derniers projets. Un projet introuvable est grisé ; "
            "« Vider la liste » efface les entrées.",
            "<b>Ouvrir le dossier du projet</b> : ouvre l’Explorateur, avec le fichier .pgo sélectionné. Le même "
            "bouton se trouve à droite d’« Enregistrer » dans la barre d’outils.",
            "<b>Fermer (Ctrl+W)</b> : ferme le projet. S’il y a des changements, Papagayo propose de les enregistrer.",
            '<b>Au démarrage</b>, Papagayo propose d’ouvrir le dernier projet enregistré. Pour ne plus le proposer : « Ne plus demander », ou <b>Fichier → Proposer le dernier projet au démarrage</b>.'),
    H3("Un fichier audio déplacé ou renommé"),
    P("Si le fichier audio n’est plus à sa place, Papagayo le cherche à côté du projet, dans ses sous-dossiers et "
      "dans le dossier parent. S’il le trouve, il propose de l’utiliser ; sinon, choisissez-le manuellement. "
      "Enregistrez le projet pour conserver son nouvel emplacement."),
    Fig("relink", "Le fichier audio a été retrouvé dans un autre dossier.", 60),
    Tip("Mémorisation du zoom", "Chaque chanson se rouvre avec le même zoom et au même endroit qu’à la dernière "
        "fermeture. À la première ouverture, toute l’onde sonore est affichée."),
]),
("03", "Le texte et le découpage", "Préparer le texte et déterminer la séquence des formes de bouche.", [
    Steps("Saisissez les paroles du personnage dans <b>Texte parlé</b>. Chaque ligne devient une phrase (en vert).",
          "Choisissez la langue de découpage sous le texte. Papagayo décompose aussitôt les mots en formes de "
          "bouche selon la langue choisie."),
    Fig("bottom_row", "Langue de découpage, bouton « Découper » et export."),
    H3("Les langues de découpage"),
    Side([Defs(("English", "Dictionnaire de prononciation de plus de 100 000 mots."),
               ("Français", "Règles de lecture avec les liaisons : « les‿amis » ajoute le son [z]."),
               ("Español et Italiano", "Règles de lecture (ces langues se lisent comme elles s’écrivent)."))],
         Fig("voice_languages", "Liste des langues.", 70), 78),
    Fig("waveform", "Phrases, mots et formes de bouche sur la ligne de temps."),
    Warn("Modification du texte", "Modifier le texte ne déplace pas les éléments déjà calés : seules les phrases "
         "modifiées sont recalculées. Le bouton <b>Découper</b> recalcule toute la voix ; le calage manuel est alors perdu."),
]),
("04", "Synchronisation automatique", "Papagayo analyse le son pour placer les phrases, les mots et les formes de bouche au bon moment.", [
    P("Cliquez sur <b>Synchroniser sur le son…</b> (à côté de « Découper » ou dans le menu « Édition »). L’anglais, "
      "le français, l’espagnol et l’italien sont pris en charge, selon la langue de la voix active."),
    Bullets("Avant de commencer, Papagayo prévient que le calage existant sera remplacé. Désactivez cet "
            "avertissement dans <b>Édition → Demander avant de synchroniser</b>.",
            "À la première utilisation d’une langue, un modèle de reconnaissance vocale est proposé au téléchargement "
            "(environ 40 Mo, une seule fois). Sans Internet, téléchargez-le ailleurs et choisissez <b>J’ai déjà le fichier .zip…</b>.",
            "Avec une sélection In/Out, seules les phrases de la sélection sont synchronisées.",
            "Les mots non reconnus sont placés entre leurs voisins et entourés de rouge. Vérifiez-les et déplacez-les "
            "au besoin ; le rouge disparaît dès leur déplacement. <b>Ctrl+Z</b> annule toute la synchronisation."),
    Figs(("autosync_warning", "Avertissement avant de synchroniser.", 56),
         ("autosync_result", "Résultat de la synchronisation automatique.", 44)),
    Fig("autosync_waveform", "Mots non reconnus, entourés de rouge."),
    H3("Isoler la voix d’une chanson"),
    P("Pour de meilleurs résultats, utilisez une piste de voix seule. Cochez <b>Isoler la voix d’abord</b> dans "
      "l’avertissement ou <b>Isoler la voix avant de synchroniser</b> dans « Édition ». Papagayo retire la musique "
      "avec le modèle gratuit d’Ultimate Vocal Remover (64 Mo, téléchargé une fois)."),
    P("Sur une carte graphique DirectX 12 (NVIDIA, AMD, Intel), cela prend de quelques secondes à une ou deux "
      "minutes ; sur le processeur seul, plusieurs minutes. La fenêtre indique l’appareil utilisé et le temps "
      "restant. La voix est conservée à côté de la chanson (chanson (voix).wav), pour éviter de répéter "
      "l’isolation. Le projet conserve la chanson originale."),
]),
("04", "Ajuster le calage à la main", "Glissez les phrases, les mots et les formes de bouche pour les caler précisément sur le son.", [
    P("Lorsque la souris survole une phrase ou un mot, la zone qui serait saisie par un clic devient plus foncée."),
    Hover(("hover_start", "Début", "Glissez le bord gauche pour ajuster le début."),
          ("hover_middle", "Centre", "Glissez le centre pour déplacer l’élément entier."),
          ("hover_end", "Fin", "Glissez le bord droit pour ajuster la fin.")),
    H3("Règles de déplacement"),
    Bullets("Déplacer une phrase déplace aussi ses mots et ses formes de bouche ; l’étirer les répartit de nouveau. "
            "Déplacer un mot entraîne ses bouches ; une bouche se déplace indépendamment.",
            "Près du bord de la fenêtre, l’onde défile automatiquement pendant le glisser.",
            "Un mot pris par le milieu se déplace en entier ; pris par un bord, ce bord s’étire. Un mot de deux images "
            "seulement n’a pas de milieu : sa moitié du haut le déplace, sa moitié du bas étire ses bords.",
            "Quand une phrase est saisie, deux fines lignes vert foncé descendent de ses extrémités au bas de l’onde "
            "pour l’aligner sur le son.",
            "Pendant le glisser, le curseur reste en place, sans son : placez-le d’abord au bon endroit, puis amenez "
            "le mot contre lui.",
            "Si In et Out coïncident avec les bords des mots, étirer le premier ou le dernier mot modifie aussi la sélection.",
            "Un double-clic sur une phrase, un mot ou une bouche joue le fragment correspondant, puis ramène le "
            "curseur à son début."),
    P('<b>Ctrl</b> en rétrécissant une phrase par un bord : quand le mot du bord est à son minimum, il pousse les mots suivants (les silences se ferment, puis les mots rétrécissent), jusqu’au minimum de la phrase ; les mots poussés sont encadrés de rouge. <b>Affichage → Aimant</b> (touche <b>M</b>) : les bords étirés ou déplacés se collent au point In, au point Out et à la barre de lecture, et les points In et Out aux bords des phrases ; tenez <b>Alt</b> pour glisser sans aimant.'),
]),
("04", "Verrouiller les phrases", "Confirmer les modifications et protéger le calage terminé.", [
    P("Après le déplacement d’une phrase, Papagayo demande confirmation. <b>Non</b> remet tout en place. Désactivez "
      "la question avec la case du bas, ou réactivez-la dans <b>Édition → Demander avant de déplacer une phrase</b>."),
    Fig("question_phrase", "Confirmation après le déplacement ou le redimensionnement d’une phrase.", 90),
    Bullets("Clic droit sur une phrase synchronisée ou calée à la main → <b>Verrouiller cette phrase</b>. Pour In/Out : "
            "<b>Verrouiller les phrases de la sélection</b> (Ctrl+L).",
            "<b>Déverrouiller les phrases de la sélection</b> (Ctrl+Maj+L) retire le verrouillage. Un cadenas à la fin "
            "d’une phrase indique que ses éléments ne bougent plus. Les cadenas sont enregistrés avec le projet. Une phrase verrouillée est rouge ; elle redevient verte une fois déverrouillée."),
    Warn("Attention", "Tant qu’une phrase est verrouillée, la synchronisation est impossible. <b>Déverrouiller toutes "
         "les phrases</b> ou <b>Découper</b> retire les cadenas."),
    Sub("05", "Corriger un mot"),
    P("Faites un clic droit sur un mot (en orangé) dans la ligne de temps."),
    Fig("word_dialog", "Fenêtre de correction du mot et de ses formes de bouche.", 94),
    Bullets("Corrigez l’orthographe dans <b>Mot</b> : les bouches sont recalculées pendant la saisie. Le mot change "
            "dans la phrase verte et le texte parlé, sans rien décaler.",
            "Modifiez les bouches avec les boutons (AI, O, E, U, L, WQ, MBP, FV, etc, rest) ou dans le champ. Un "
            "bouton ajoute sa bouche au curseur, ou remplace la bouche sélectionnée.",
            "Cochez <b>Retenir…</b> pour enregistrer cette prononciation dans votre dictionnaire personnel et "
            "l’appliquer à ce mot dans tous les projets."),
]),
("06", "Le dictionnaire personnel", "Réutiliser vos prononciations personnalisées dans vos projets.", [
    P("<b>Édition → Dictionnaire personnel…</b> affiche vos prononciations personnalisées. Elles priment sur le "
      "découpage automatique dans chaque projet, pour la langue indiquée."),
    Fig("dictionary", "Dictionnaire personnel : langue, mot, formes de bouche et commandes de modification.", 88),
    Steps("Ajoutez, modifiez ou retirez des mots, puis cliquez sur <b>OK</b>.",
          "Les boutons sous la liste ajoutent la forme de bouche correspondante dans le champ <b>Bouches</b> du mot "
          "choisi, à la position du curseur. Pour un nouveau mot, les bouches sont proposées automatiquement et "
          "peuvent être retouchées."),
    Tip("Appliquer les changements", "La case au bas de la fenêtre applique immédiatement les modifications au projet ouvert."),
]),
("07", "Écouter", "Contrôler la lecture, sa vitesse et la position du curseur.", [
    Fig("toolbar_groups", "A — fichier ; B — lecture ; C — zoom ; D — sélection (chapitre 8)."),
    P("Groupe A : ouvrir, enregistrer, ouvrir le dossier du projet. Groupe B : commandes de lecture."),
    Keys([("Aller au début", "Place le curseur au début (touche Début)."),
          ("Lecture", "Du point In (ou du début) au point Out (ou à la fin)."),
          ("Pause", "Met en pause ; le bouton reste enfoncé. Un nouveau clic reprend au même endroit."),
          ("Arrêt", "Arrête la lecture."),
          ("Aller à la fin", "Place le curseur à la fin (touche Fin)."),
          ("Lire la sélection en boucle", "Rejoue la sélection (L) ; l’icône devient verte."),
          ("1× / ¾× / ½× / ¼×", "Vitesse de lecture ; le son ralenti conserve sa hauteur.")]),
    Side([P("<b>Un clic dans l’onde</b> (hors des phrases, mots et bouches) y place le curseur. Cliquez sur "
            "« Lecture » pour repartir de cet endroit."),
          P("<b>Cliquez et glissez</b> pour entendre le son sous la souris. En relâchant, le curseur revient à "
            "l’endroit du clic."),
          P("<b>La barre d’espace</b> agit comme « Pause » : elle met en pause puis reprend à l’endroit de l’arrêt "
            "ou du clic. Après « Arrêt », la lecture repart du point In. Ces commandes figurent aussi dans le menu "
            "« Lecture ».")],
         Fig("menu_playback", "Menu « Lecture »."), 60),
]),
("08", "La sélection In / Out", "La règle en haut de la ligne de temps définit la partie sur laquelle vous travaillez.", [
    Fig("ruler_selection", "Sélection sur la règle, délimitée par les points In et Out."),
    H3("Créer et ajuster la sélection"),
    Bullets("Glissez dans la règle pour sélectionner une zone (en bleu). Un clic pose le point In, Maj+clic pose le point Out.",
            "Un deuxième clic à droite du point In place le point Out. Une fois les deux points posés, les autres "
            "clics ne modifient plus la sélection. Pour recommencer : clic droit → <b>Effacer la sélection</b>.",
            "Un double-clic dans la sélection (sur la règle ou dans l’onde entre les blocs) effectue un zoom sur cette zone.",
            "La règle indique les numéros d’images à partir de 1. <b>Affichage → Règle en minutes:secondes</b> "
            "affiche plutôt le début de chaque image en temps.",
            "Glissez les petits drapeaux bleus pour ajuster In et Out. La lecture se fait dans la sélection, en "
            "boucle si la boucle est activée."),
    Figs(("menu_ruler", "Clic droit sur la règle : placer ou retirer les points, ou effacer la sélection."),
         ("menu_zoomsel", "Clic droit sur « Zoom sur la sélection » : effacer la sélection.")),
    H3("Boutons D de la barre d’outils"),
    Cards(("Maj+I / Maj+O", "Aller au point In / Out."), ("Z", "Zoom sur la sélection.")),
    Tip("Annuler", "Toutes ces actions peuvent être annulées avec <b>Ctrl+Z</b>."),
]),
("09", "Zoom et déplacement", "Contrôler le zoom sans perdre la position dans la ligne de temps.", [
    Bullets("Boutons C : <b>Zoom avant, Zoom arrière, Zoom normal, Onde entière</b> (toute la chanson dans la fenêtre).",
            "<b>Ctrl + molette</b> sur l’onde : zoom autour du pointeur de la souris.",
            '<b>Molette</b> sur l’onde : la ligne de temps défile vers la droite ou la gauche ; le curseur reste en place.',
            "<b>Zoom sur la sélection (Z)</b> : la sélection remplit la fenêtre."),
    Fig("overview", "Aperçu de la chanson et cadre bleu de la partie visible."),
    P("À droite du nom de la voix, l’aperçu montre l’onde entière, une échelle en secondes, le curseur rouge, la "
      "sélection et le cadre bleu. Glissez le cadre pour vous déplacer dans la chanson."),
    Sub("10", "Plusieurs voix"),
    P("Un projet peut contenir plusieurs voix, par exemple un dialogue entre deux personnages. Chaque voix a son "
      "nom, son texte, sa langue de découpage et son propre calage."),
    Side([P("<b>Nouvelle</b> ajoute une voix et propose son texte : « Ouvrir un fichier de paroles (.txt)… », "
            "« Copier le texte de la voix » (d’une autre voix, avec sa langue) ou « Laisser vide (le taper plus tard) »."),
          P("Cliquez sur une voix pour l’afficher."),
          P("<b>Cloner</b> copie la voix sélectionnée (texte, phrases, mots, bouches et positions) et place la copie "
            "juste après elle."),
          P("<b>Supprimer</b> retire la voix sélectionnée, après confirmation.")],
         Fig("voices", "Liste des voix et boutons de gestion."), 57),
]),
("11", "Images par seconde et export", "Régler la fréquence et transférer les données au logiciel d’animation.", [
    P("Le champ <b>IPS / FPS</b> (en haut à droite) indique le nombre d’images par seconde. Si vous le modifiez, "
      "Papagayo propose de convertir le calage (les éléments restent au même moment du son, recommandé) ou de "
      "garder les numéros d’image."),
    Fig("fps_question", "Modification du nombre d’images par seconde.", 86),
    P("Pour exporter, choisissez le format sous le texte et cliquez sur <b>Exporter…</b>. xLights lit directement "
      "le fichier .pgo lui-même."),
    Cards(("20 IPS", "xLights : minutage de 50 ms."), ("40 IPS", "xLights : minutage de 25 ms.")),
    P("Avec ces réglages, les formes de bouche tombent exactement sur les cases de la séquence xLights."),
    Sub("12", "Annuler et enregistrer"),
    Side([P("<b>Édition → Annuler (Ctrl+Z)</b> et <b>Ctrl+Y</b> : annuler ou rétablir le texte, le calage, les mots, "
            "les points In/Out et la fréquence. Le menu indique quelle action sera annulée."),
          P("<b>Enregistrer (Ctrl+S)</b> enregistre le projet. Un astérisque (*) dans le titre signale des "
            "changements non enregistrés."),
          P("<b>Fichier → Enregistrement automatique (toutes les 5 minutes)</b> (coché par défaut) enregistre les "
            "modifications toutes les 5 minutes. Un message s’affiche dans la barre d’état en bas de la fenêtre.")],
         Fig("menu_edit", "Menu « Édition »."), 60),
    Warn("Premier enregistrement", "L’enregistrement automatique ne s’applique pas à un nouveau projet jamais "
         "enregistré. Enregistrez-le une première fois avec <b>Enregistrer</b>."),
]),
("12", "Langue et raccourcis clavier", "Personnaliser l’interface et accéder rapidement aux commandes.", [
    P("<b>Affichage → Langue de l’interface</b> : automatique (langue de Windows) ou l’une des huit langues. Le "
      "changement est immédiat. En survolant une langue, son nom s’affiche dans la langue actuelle. Ce guide suit "
      "la langue de l’interface."),
    P('<b>Affichage → Thème</b> : Automatique (comme Windows), Clair ou Sombre. Le changement est immédiat et mémorisé.'),
    P('<b>Aide → Rechercher une mise à jour...</b> : Papagayo regarde sur GitHub si une nouvelle version existe. Il le fait aussi tout seul au démarrage, une fois par jour, sans rien afficher s’il est à jour ou hors ligne ; décochez <b>Aide → Rechercher les mises à jour au démarrage</b> pour l’arrêter. Si une version plus récente existe, <b>Télécharger</b> ouvre sa page dans le navigateur ; <b>Ignorer cette version</b> ne la propose plus.'),
    Fig("menu_view", "Menu de choix de la langue de l’interface.", 66),
    H3("Raccourcis clavier"),
    Keys([("Espace", "Lecture / pause"), ("Début / Fin", "Aller au début / à la fin"), ("L", "Boucle"),
          ('← / → (Maj : 1 s)', 'Image précédente / suivante, avec le son'), ("1 / 2 / 3 / 4", "Vitesse : 1×, ¾×, ½×, ¼×"), ("Z", "Zoom sur la sélection"),
          ("Maj+I / Maj+O", "Aller au point In / Out"), ("Ctrl + molette", "Zoom autour du pointeur de la souris"),
          ("Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W", "Nouveau projet / ouvrir / enregistrer / fermer"),
          ("Ctrl+Z / Ctrl+Y", "Annuler / rétablir"), ("F1", "Ce guide")],
         head=("Touches", "Action"), col=33),
]),
("13", 'Vos propres bouches', 'Afficher vos propres dessins de bouche pendant le calage.', [
    P('En haut de la liste des voix, choisissez le jeu de bouches affiché pour l’image du curseur. En plus des quatre jeux de Papagayo, vous pouvez ajouter les vôtres. Les bouches ne sont qu’un <b>aperçu</b> : l’export contient les noms des formes de bouche, et l’apparence finale vient du logiciel d’animation (dans xLights, le modèle de visage).'),
    Fig("mouth_shapes", 'Les 10 formes de bouche (ici le jeu « Preston Blair »).'),
    Steps('<b>Affichage → Jeux de bouches → Créer un modèle de jeu de bouches…</b> : un dossier avec les 10 images de « Bouche 1 » et un guide.',
          'Remplacez chaque image par votre dessin <b>en gardant son nom</b> (PNG ou JPG, toutes de la même taille, carrées si possible).',
          'Renommez le dossier avec le nom de votre jeu.',
          '<b>Affichage → Jeux de bouches → Ajouter un jeu de bouches…</b>, puis choisissez le dossier. Le jeu apparaît dans la liste et est conservé pour la prochaine fois.'),
    Keys2([('AI', 'A, I (papa, ami, lit)'),
          ('E', 'E, É, È (été, mer, le)'),
          ('O', 'O (pot, or)'),
          ('U', 'OU (vous, tout)'),
          ('WQ', 'W, OI (oui, moi)'),
          ('MBP', 'M, B, P : lèvres fermées'),
          ('FV', 'F, V : dents sur la lèvre'),
          ('L', 'L : langue derrière les dents'),
          ('etc', 'les autres consonnes'),
          ('rest', 'bouche au repos')],
         head=('Image', 'Sons'), col=24),
    Warn('Images manquantes', 'Un dossier sans l’une des 10 images est refusé, et les noms manquants sont indiqués. Les images restent dans votre dossier : un dessin retouché est relu au prochain démarrage. Un clic droit sur la bouche ouvre le même menu.'),
]),
]
