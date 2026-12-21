# Guide utilisateur en PDF (8 langues)

Mise en page d'après le modèle fait pour la version française (couverture, sommaire, encadrés, A4).

    python3 gen.py            # les 8 langues
    python3 gen.py fr uk      # seulement certaines

- Texte : `guide_<langue>.py` (`[[Texte anglais de l'interface]]` est remplacé par le texte de l'interface dans la langue).
- Images : `rsrc/help/<langue>/*.png` (les mêmes captures que l'aide intégrée).
- Polices : Noto Sans (licence OFL), fichiers woff2 de `@fontsource/noto-sans` dans `fonts/`.
- Les PDF sont écrits dans `rsrc/guide/` (intégrés au programme par `rsrc/help.qrc`; F1 ouvre celui de la langue dans le navigateur par défaut).
- Rendu : Google Chrome sans interface ; le texte d'une page trop pleine est réduit (au plus 14 %).

## Captures en vectoriel (SVG)

`tools/help/shots` enregistre chaque capture deux fois : en image (PNG) et en dessin (SVG, que Papagayo dessine
lui-même). Le guide prend le SVG quand il existe (`PAPAGAYO_SVG`, par défaut `/home/claude/helpshots/out`) : le texte,
les cadres et l'onde restent nets à tout zoom et à l'impression. Le SVG est écrit au format SVG 1.1 (avec le
découpage), ce qui demande les bibliothèques Qt 6.5 ou plus récentes à l'exécution (`run.sh` utilise celles de
Qt 6.12 si elles sont dans `/opt/qt612`). `annotate.py` ajoute les repères numérotés aussi sur les SVG.
