TITLE = "Tutoriel de Papagayo"
INTRO = ("Papagayo synchronise les lèvres d'un personnage avec une voix enregistrée : vous lui donnez un son et "
         "le texte prononcé, il découpe le texte en <i>bouches</i> (phonèmes) et les place sur la ligne de temps. "
         "Vous ajustez ensuite le calage à la souris, puis vous exportez le résultat vers votre logiciel "
         "d'animation ou vers xLights. Ce tutoriel présente toutes les fonctions, dans l'ordre où on les utilise.")

CHAPTERS = [
("fenetre", "1. La fenêtre de Papagayo", """
{img:main_numbered|La fenêtre principale avec un projet ouvert}
<ol>
<li><b>Les menus</b> : [[File]], [[Edit]], [[View]], [[Playback]], [[Help]].</li>
<li><b>La barre d'outils</b> : fichier, lecture, zoom et sélection (voir le chapitre 7).</li>
<li><b>La ligne de temps</b> : l'onde du son, la règle graduée en images, les <span style="color:#5a9a2a">phrases en vert</span>,
les <span style="color:#c77a20">mots en orangé</span> et les <span style="color:#b0507a">bouches en rose</span>.</li>
<li><b>La bouche</b> qui correspond à l'image où se trouve le curseur.</li>
<li><b>Le jeu de bouches</b> utilisé pour l'aperçu.</li>
<li><b>Le nom de la voix</b>.</li>
<li><b>L'aperçu de toute la chanson</b>, avec le curseur rouge et la sélection.</li>
<li><b>Le texte parlé</b> de la voix.</li>
<li><b>La langue de découpage</b> de la voix et le bouton [[Breakdown]].</li>
<li><b>L'export</b> : le format et le bouton [[Export...]].</li>
<li><b>La liste des voix</b> du projet.</li>
<li><b>Les images par seconde</b> (IPS / FPS) du projet.</li>
</ol>
"""),

("ouvrir", "2. Ouvrir un son ou un projet", """
<p>Utilisez [[File]] → [[Open]] (Ctrl+O), ou glissez simplement un fichier dans la fenêtre. Papagayo lit les sons
<b>WAV</b>, <b>AIFF</b> et <b>MP3</b>, et ses propres projets <b>.pgo</b>.</p>
<p>Quand vous ouvrez une <b>chanson</b> (et non un projet .pgo), Papagayo demande d'abord les <b>images par seconde</b> du nouveau projet, avec les choix habituels : 20 ou 40 pour xLights (minutage de 50 ms ou 25 ms), 24 pour le cinéma, 25 ou 30 pour la vidéo… Le dernier choix est proposé. Il propose ensuite d'<b>enregistrer le projet</b> tout de suite, à côté de la chanson et avec le même nom. <b>Annuler</b> à la première question n'ouvre rien.</p>
<p>Pour commencer un nouveau projet, utilisez [[File]] → [[New Project...]] (Ctrl+N) et choisissez la chanson : les questions ci-dessus suivent. Après l'enregistrement, Papagayo propose d'ouvrir un <b>fichier de paroles</b> (.txt, une phrase par ligne) : son texte va directement dans la voix.</p>
{img:new_fps|La question des images par seconde pour un nouveau projet}
{img:menu_file|Le menu Fichier et ses projets récents}
<ul>
<li>[[Open Recent]] : les 10 derniers projets. Un projet introuvable est grisé ; [[Clear List]] vide la liste.</li>
<li>[[Open Project Folder]] : ouvre le dossier du projet dans l'Explorateur, avec le fichier .pgo sélectionné.
Le même bouton se trouve à droite d'[[Save]] dans la barre d'outils.</li>
<li>[[Close]] (Ctrl+W) : ferme le projet (Papagayo propose d'enregistrer s'il y a des changements).</li>
</ul>
<h3>Un son déplacé ou renommé</h3>
<p>Si le son d'un projet n'est plus à sa place, Papagayo le cherche à côté du projet, dans ses sous-dossiers et dans
le dossier au-dessus. S'il le trouve, il vous propose de l'utiliser ; sinon, [[Locate...]] vous laisse le choisir.
Enregistrez ensuite le projet pour garder le nouvel emplacement.</p>
{img:relink|Le son a été trouvé ailleurs}
<p class="tip">Chaque chanson se rouvre au même zoom et au même endroit qu'à la dernière fermeture.
La première fois, toute l'onde est affichée.</p>
"""),

("texte", "3. Le texte et le découpage", """
<p>Tapez ce que dit la voix dans [[Spoken text:]]. <b>Chaque ligne devient une phrase</b> (en vert). Papagayo découpe
aussitôt chaque mot en bouches, dans la langue choisie sous le texte.</p>
{img:bottom_row|La langue de découpage, le bouton Découper et l'export}
{img:voice_languages|Les langues de découpage}
<ul>
<li><b>English</b> : grâce à un dictionnaire de prononciation de plus de 100 000 mots.</li>
<li><b>Français</b> : par des règles de lecture, avec les <b>liaisons</b> (« les‿amis » ajoute un z à « les »).</li>
<li><b>Español</b> et <b>Italiano</b> : par des règles de lecture (ces langues se lisent comme elles s'écrivent).</li>
</ul>
<p>Modifier le texte ne déplace pas ce qui est déjà calé : seules les phrases changées sont refaites.
Le bouton [[Breakdown]] recalcule toute la voix (le calage fait à la main est alors perdu).</p>
{img:waveform|Phrases, mots et bouches sur la ligne de temps}
"""),

("calage", "4. Ajuster le calage", """
<h3>La synchronisation automatique</h3>
<p>Le bouton [[Synchronize With the Sound...]] (à côté de [[Breakdown]], aussi dans le menu [[Edit]]) écoute la chanson et place tout seul les phrases, les mots et les bouches là où on les entend. Il fonctionne en anglais, en français, en espagnol et en italien, selon la langue de la voix (en bas à gauche).</p>
<ul>
<li>Avant de commencer, Papagayo prévient que le calage déjà fait sera remplacé (la question peut être désactivée : [[Ask Before Synchronizing]], menu [[Edit]]).</li>
<li>La première fois pour une langue, Papagayo propose de télécharger son modèle de reconnaissance vocale (environ 40 Mo, une seule fois). Sans Internet, téléchargez-le ailleurs et choisissez [[I Already Have the .zip File...]].</li>
<li>Avec une sélection In/Out, seules les phrases de la sélection sont synchronisées.</li>
<li>Les mots que Papagayo n'a pas reconnus sont placés entre leurs voisins et <b>entourés de rouge</b> : vérifiez-les et déplacez-les au besoin (le rouge disparaît dès qu'on les déplace).</li>
<li>Ctrl+Z annule toute la synchronisation.</li>
<li>Avec de la musique, le résultat est moins précis : une piste de la voix seule donne les meilleurs résultats. Cochez [[Isolate the voice first (song with music; takes a while the first time)]] dans l'avertissement (ou [[Isolate the Voice Before Synchronizing]], menu [[Edit]]) : Papagayo retire d'abord la musique, avec le modèle gratuit d'isolation de la voix d'Ultimate Vocal Remover (64 Mo, téléchargé une fois). Sur une carte graphique (DirectX 12 : NVIDIA, AMD, Intel), cela prend de quelques secondes à une ou deux minutes ; sur le processeur seul, plusieurs minutes ; la fenêtre indique où se fait le calcul et le temps restant ; la voix est ensuite gardée à côté de la chanson (<i>chanson (voix).wav</i>) et les fois suivantes sont immédiates. Le projet garde la vraie chanson.</li>
</ul>
{img:autosync_warning|L'avertissement avant de synchroniser}
{img:autosync_model|La première fois : le modèle de la langue}
{img:autosync_result|Le résultat}
{img:autosync_waveform|Les mots non reconnus, entourés de rouge}
<h3>Ajuster à la main</h3>
<p>Glissez les phrases, les mots et les bouches à la souris pour les mettre exactement sur le son.
En passant la souris sur une phrase ou un mot, <b>la partie qu'un clic attraperait devient plus foncée</b> :</p>
{img:hover_start|Le début : on l'étire}
{img:hover_middle|Le centre : on déplace le tout}
{img:hover_end|La fin : on l'étire}
<ul>
<li>Déplacer une <b>phrase</b> déplace aussi ses mots et ses bouches ; étirer une phrase les répartit à nouveau.</li>
<li>Déplacer un <b>mot</b> déplace ses bouches ; une <b>bouche</b> se déplace seule.</li>
<li>Près du bord de la fenêtre, l'onde défile toute seule pendant le glisser.</li>
<li>La <b>moitié du haut d'un mot</b> le déplace toujours en entier, même un mot court ; sa moitié du bas étire ses bords.</li>
<li>Tant qu'une phrase est tenue, deux fines <b>lignes vert foncé</b> descendent de ses bouts jusqu'au bas de l'onde (au-dessus des bouches), pour l'aligner sur le son.</li>
<li>Pendant le glisser, <b>la barre reste à sa place</b>, sans son : placez-la d'abord au bon endroit, puis amenez le mot contre elle.</li>
<li>Si les points In et Out sont pile sur les bords des mots, étirer le premier ou le dernier mot <b>emmène la sélection avec lui</b>.</li>
<li><b>Double-clic</b> sur une phrase, un mot ou une bouche : Papagayo le joue, puis remet le curseur à son début.</li>
</ul>
<p>Après avoir déplacé une phrase, Papagayo vous demande si vous êtes d'accord ; <b>Non</b> remet tout en place.
Cette question peut être désactivée (case en bas) et réactivée par [[Edit]] → [[Ask Before Moving a Phrase]].</p>
<h3>Les cadenas</h3>
<p>Synchronisée ou placée à la main, une phrase peut être verrouillée : clic droit dessus → [[Lock This Phrase]] (ou [[Edit]] → [[Lock the Phrases of the Selection]], Ctrl+L, pour la sélection In/Out ; [[Unlock the Phrases of the Selection]], Ctrl+Maj+L, les retire) : un cadenas apparaît au bout de la phrase et plus rien n'y bouge. Tant qu'une phrase est verrouillée, la synchronisation n'est pas possible : [[Unlock All Phrases]] retire les cadenas, et [[Breakdown]] aussi. Les cadenas sont enregistrés avec le projet.</p>
{img:question_phrase|La question après le déplacement d'une phrase}
"""),

("mot", "5. Corriger un mot", """
<p>Faites un <b>clic droit sur un mot</b> (en orangé) dans la ligne de temps :</p>
{img:word_dialog|La fenêtre du mot}
<ul>
<li>Corrigez l'orthographe dans [[Word:]] : ses bouches sont recalculées pendant que vous tapez. Le mot change aussi
dans la phrase verte et dans le texte parlé, <b>sans rien décaler</b>.</li>
<li>Retouchez les bouches avec les boutons (AI, O, E, U, L, WQ, MBP, FV, etc, rest) ou dans le champ. Un bouton ajoute sa bouche à l'endroit du curseur (ou à la place de la bouche sélectionnée).</li>
<li>Cochez la case <b>Retenir…</b> pour enregistrer cette prononciation dans votre dictionnaire personnel :
elle s'appliquera à ce mot dans tous vos projets.</li>
</ul>
"""),

("dictionnaire", "6. Le dictionnaire personnel", """
<p>[[Edit]] → [[Personal Dictionary...]] montre vos prononciations à vous. Elles passent avant le découpage automatique,
dans chaque projet, pour la langue indiquée.</p>
{img:dictionary|Le dictionnaire personnel}
<p>Ajoutez, modifiez ou retirez des mots, puis OK. La case en bas applique tout de suite les changements au projet ouvert.</p>
<p>Les <b>mêmes boutons de bouches</b> que dans la fenêtre du mot sont sous la liste : un clic ajoute la bouche dans la case [[Mouths]] du mot choisi, à l'endroit du curseur. Quand vous tapez un nouveau mot, ses bouches sont proposées, prêtes à retoucher.</p>
"""),

("ecouter", "7. Écouter", """
{img:toolbar_groups|La barre d'outils}
<p><b>A</b> : ouvrir, enregistrer, ouvrir le dossier du projet. <b>B</b> : la lecture. <b>C</b> : le zoom.
<b>D</b> : la sélection (chapitre 8).</p>
<table>
<tr><td class="key">[[Go to Start]]</td><td class="what">Le curseur au début (touche Début).</td></tr>
<tr><td class="key">[[Play]]</td><td class="what">Joue depuis le point In (ou le début), jusqu'au point Out (ou la fin).</td></tr>
<tr><td class="key">[[Pause]]</td><td class="what">Met en pause ; le bouton reste enfoncé. Un nouveau clic reprend au même endroit.</td></tr>
<tr><td class="key">[[Stop]]</td><td class="what">Arrête la lecture.</td></tr>
<tr><td class="key">[[Go to End]]</td><td class="what">Le curseur à la fin (touche Fin).</td></tr>
<tr><td class="key">[[Loop Selection]]</td><td class="what">Rejoue la sélection en boucle (touche L) ; l'icône devient verte.</td></tr>
<tr><td class="key">1× ▾</td><td class="what">La vitesse : 1, ¾, ½ ou ¼ (le son ralenti garde sa hauteur).</td></tr>
</table>
<p><b>Un clic dans l'onde</b> (en dehors des phrases, mots et bouches) y place le curseur, et [[Play]] repart de là. <b>Cliquez et glissez</b> pour entendre le son sous la souris ; en relâchant, le curseur revient à l'endroit du clic.</p>
<p>La <b>barre d'espace</b> agit comme [[Pause]] : elle met en pause, et repart là où le curseur s'est arrêté (ou de l'endroit cliqué ; après [[Stop]], du point In).
Les mêmes commandes sont dans le menu [[Playback]].</p>
{img:menu_playback|Le menu Lecture et ses raccourcis}
"""),

("selection", "8. La sélection In / Out", """
<p>La <b>règle graduée</b> en haut de la ligne de temps sert à choisir la partie à travailler :</p>
<ul>
<li><b>Glissez</b> dans la règle pour sélectionner (en bleu) ; un <b>clic</b> pose le point In,
<b>Maj+clic</b> le point Out.</li>
<li>Un deuxième <b>clic</b>, à droite du point In, pose le point Out à cet endroit. Une fois In et Out posés, les autres clics dans la règle ne changent plus rien (clic droit → [[Clear Selection]] pour recommencer).</li>
<li>Un <b>double-clic</b> dans la sélection (dans la règle, ou dans l'onde entre les boîtes) zoome sur elle.</li>
<li>Les chiffres de la règle sont des <b>numéros d'images</b> (à partir de 1). [[View]] → [[Ruler in Minutes:Seconds]] affiche plutôt des temps (le début de chaque image).</li>
<li>Glissez les petits drapeaux bleus pour ajuster In et Out.</li>
<li>La lecture se fait alors dans la sélection (et en boucle si la boucle est activée).</li>
</ul>
{img:ruler_selection|Une sélection dans la règle}
<p><b>Clic droit dans la règle</b> : placer ou retirer les points, effacer la sélection.</p>
{img:menu_ruler|Le menu de la règle}
<p>Les boutons <b>D</b> de la barre d'outils : [[Go to In Point]] (Maj+I), [[Zoom to Selection]] (Z) et
[[Go to Out Point]] (Maj+O). Un <b>clic droit sur [[Zoom to Selection]]</b> propose aussi d'effacer la sélection.
Toutes ces actions s'annulent avec Ctrl+Z.</p>
{img:menu_zoomsel|Clic droit sur le bouton de zoom sur la sélection}
"""),

("zoom", "9. Zoom et déplacement", """
<ul>
<li>Les boutons <b>C</b> : [[Zoom In]], [[Zoom Out]], [[Normal Zoom]] et [[Whole Waveform]] (toute la chanson dans la fenêtre).</li>
<li><b>Ctrl + molette</b> sur l'onde : zoom autour de la souris.</li>
<li>[[Zoom to Selection]] (Z) : la sélection remplit la fenêtre.</li>
</ul>
<p><b>L'aperçu de toute la chanson</b>, à droite du nom de la voix, montre l'onde entière avec une échelle en secondes,
le curseur rouge, la sélection et un cadre bleu : la partie visible dans la grande fenêtre.
<b>Glissez ce cadre</b> pour vous déplacer dans la chanson.</p>
{img:overview|L'aperçu de la chanson et le cadre de la partie visible}
"""),

("voix", "10. Plusieurs voix", """
<p>Un projet peut contenir plusieurs voix (par exemple un dialogue entre deux personnages).
Chaque voix a son nom, son texte, sa langue de découpage et son propre calage.</p>
{img:voices|La liste des voix}
<p>[[New]] ajoute une voix (Papagayo demande alors son texte : [[Open a lyrics file (.txt)...]], [[Copy the text of the voice:]] une autre voix qui a déjà du texte, avec sa langue, ou [[Leave it empty (type it later)]]), [[Delete]] retire celle qui est sélectionnée. Cliquez sur une voix pour l'afficher. [[Clone]] fait une copie de la voix sélectionnée (texte, phrases, mots, bouches et leurs positions), placée juste après elle ; [[Delete]] demande confirmation avant de retirer une voix.</p>
"""),

("export", "11. Images par seconde et export", """
<p>Le champ <b>IPS / FPS</b> (en haut à droite) donne le nombre d'images par seconde. En le changeant,
Papagayo propose de <b>convertir le calage</b> (tout reste au même moment du son, recommandé) ou de garder
les numéros d'image.</p>
{img:fps_question|Changer les images par seconde}
<p>Pour exporter, choisissez le format sous le texte puis [[Export...]]. Le fichier .pgo lui-même est lu
directement par <b>xLights</b>.</p>
<p class="tip">Pour xLights : choisissez <b>20 IPS</b> pour une séquence à 50 ms, ou <b>40 IPS</b> pour une séquence
à 25 ms. Les bouches tombent alors exactement sur les cases de la séquence.</p>
"""),

("annuler", "12. Annuler, enregistrer, langue et raccourcis", """
<p>Tout se défait avec [[Edit]] → [[Undo]] (Ctrl+Z) et se refait avec Ctrl+Y : texte, calage, mots, points In/Out,
images par seconde. Le menu indique ce qui sera annulé.</p>
{img:menu_edit|Le menu Édition}
<p>[[Save]] (Ctrl+S) enregistre le projet ; un astérisque * dans le titre de la fenêtre signale des changements non enregistrés.</p>
<p>[[File]] → [[Auto-Save Every 5 Minutes]] (coché par défaut) : toutes les 5 minutes, un projet qui a des changements non enregistrés s'enregistre tout seul ; un court message l'indique dans la barre d'état, en bas de la fenêtre. Un nouveau projet jamais enregistré n'est pas touché : enregistrez-le une première fois avec [[Save]].</p>
<h3>La langue de l'interface</h3>
<p>[[View]] → [[Interface Language]] : automatique (la langue de Windows) ou l'une des 8 langues.
Le changement est immédiat. En passant la souris sur une langue, son nom s'affiche dans la langue actuelle.
Ce tutoriel suit la langue de l'interface.</p>
{img:menu_view|La langue de l'interface}
<h3>Raccourcis clavier</h3>
<table>
<tr><td class="key">Espace</td><td class="what">Lecture / pause</td></tr>
<tr><td class="key">Début / Fin</td><td class="what">Aller au début / à la fin</td></tr>
<tr><td class="key">L</td><td class="what">Boucle</td></tr>
<tr><td class="key">1 2 3 4</td><td class="what">Vitesse de lecture : 1×, ¾×, ½×, ¼×</td></tr>
<tr><td class="key">Z</td><td class="what">Zoom sur la sélection</td></tr>
<tr><td class="key">Maj+I / Maj+O</td><td class="what">Aller au point In / Out</td></tr>
<tr><td class="key">Ctrl + molette</td><td class="what">Zoom autour de la souris</td></tr>
<tr><td class="key">Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W</td><td class="what">Nouveau projet / Ouvrir / Enregistrer / Fermer</td></tr>
<tr><td class="key">Ctrl+Z / Ctrl+Y</td><td class="what">Annuler / Rétablir</td></tr>
<tr><td class="key">F1</td><td class="what">Ce tutoriel</td></tr>
</table>
"""),
]
