from gen import *

STRINGS = dict(
    language="Deutsch", guide="Benutzerhandbuch", contents="Inhalt", practical="Praxisleitfaden",
    cover_title="Benutzer&shy;handbuch",
    cover_sub="Lippensynchronisation mit der Stimme und Export der Animationen",
    cover_text="Von der Audiodatei und dem Text bis zur genauen Platzierung der Mundformen (Viseme) auf der Zeitleiste.",
    toc_sub="Klicken Sie auf ein Kapitel, um dorthin zu springen.",
    toc=[("01", "Das Papagayo-Fenster"), ("02", "Einen Ton oder ein Projekt öffnen"), ("03", "Der Text und die Zerlegung"),
         ("04", "Die Synchronisation anpassen"), ("05", "Ein Wort korrigieren"), ("06", "Das persönliche Wörterbuch"),
         ("07", "Anhören"), ("08", "Die In-/Out-Auswahl"), ("09", "Zoomen und Verschieben"),
         ("10", "Mehrere Stimmen"), ("11", "Bilder pro Sekunde und Export"),
         ("12", "Rückgängig, Speichern, Sprache und Tastenkürzel"),
         ("13", 'Eigene Münder')],
    quick_title="Ihr erstes Projekt in 5 Schritten",
    quick=[("Ton öffnen", "Strg+O"), ("Text eingeben", "Ein Satz pro Zeile"),
           ("Sprache wählen", "Phonetische Zerlegung"), ("Synchronisieren", "Wörter prüfen"),
           ("Exportieren", "Format unter dem Text")],
    quick_after="Prüfen Sie nach der automatischen Synchronisation die nicht erkannten Wörter und passen Sie sie bei Bedarf von Hand an.",
)

PAGES = [
("01", "Das Papagayo-Fenster", "Die wichtigsten Elemente der Oberfläche bei geöffnetem Projekt.", [
    Fig("main_numbered", "Hauptfenster mit den Elementen 1 bis 12."),
    Legend(("Menüs", "[[File]], [[Edit]], [[View]], [[Playback]], [[Help]]."),
           ("Werkzeugleiste", "Datei, Wiedergabe, Zoom und Auswahl."),
           ("Zeitleiste", "Wellenform, Lineal in Bildern, Sätze (grün), Wörter (orange), Münder (rosa)."),
           ("Mundform", "Die des Bildes, auf dem der Cursor steht."),
           ("Mundsatz", "Für die Vorschau."),
           ("Name der Stimme", "Name der aktiven Stimme."),
           ("Liedübersicht", "Wellenform, roter Cursor und Auswahl."),
           ("Gesprochener Text", "Text der aktiven Stimme."),
           ("Phonetische Zerlegung", "Zerlegungssprache und Schaltfläche „[[Breakdown]]“."),
           ("Export", "Format und Schaltfläche „[[Export...]]“."),
           ("Stimmenliste", "Alle Stimmen des Projekts."),
           ("Bilder pro Sekunde", "Bildrate des Projekts (FPS).")),
    P('<b>Ziehen Sie die Leisten</b> zwischen der Wellenform und den Bereichen darunter sowie zwischen den Bereichen, um ihre Größe zu ändern. Die Anordnung bleibt erhalten; <b>[[View]] → [[Reset the Layout]]</b> stellt sie wieder her. Der Mund kann in einem eigenen Fenster schweben: seine Schaltfläche oben rechts, oder seinen Titel ziehen; zurück an seinen Platz ziehen (er wird blau) oder Doppelklick auf den Titel.'),
]),
("02", "Einen Ton oder ein Projekt öffnen", "Beginnen Sie mit einer Audiodatei oder einem gespeicherten Projekt.", [
    P("Verwenden Sie <b>[[File]] → [[Open]]</b> (Strg+O) oder ziehen Sie eine Datei ins Fenster. Papagayo liest die "
      "Audiodateien <b>WAV, AIFF und MP3</b> sowie seine eigenen <b>.pgo</b>-Projekte. Beim Öffnen eines Liedes "
      "(nicht einer .pgo-Datei) fragt es auch nach der Bildrate und bietet an, das neue Projekt zu speichern."),
    H3("Ein neues Projekt anlegen"),
    Side([Steps("Wählen Sie <b>[[File]] → [[New Project...]]</b> (Strg+N) und dann das Lied.",
                "Geben Sie die <b>Anzahl der Bilder pro Sekunde</b> an. Die letzte Wahl wird vorgeschlagen.",
                "Speichern Sie das Projekt. Papagayo schlägt vor, es neben dem Lied unter demselben Namen abzulegen.",
                "Wenn Sie möchten, öffnen Sie eine <b>Liedtextdatei</b> (.txt, ein Satz pro Zeile). "
                "Der Text kommt direkt in die Stimme.")],
         Fig("new_fps", "Dialog: Bilder pro Sekunde."), 54),
    Tip("Tipp: die Bildrate wählen",
        "Für xLights entsprechen <b>20 FPS</b> einem Zeitraster von 50 ms und <b>40 FPS</b> einem von 25 ms. "
        "Für Film wählen Sie 24 FPS, für Video 25 oder 30 FPS."),
    Warn("Abbrechen", "Wenn Sie beim Öffnen eines Liedes im ersten Dialog auf <b>Abbrechen</b> klicken, wird nichts geöffnet."),
]),
("02", "Die Projektdateien verwalten", "Zuletzt geöffnete Projekte und eine verschobene Audiodatei wiederfinden.", [
    Fig("menu_file", "Das Menü „[[File]]“ und die zuletzt geöffneten Projekte."),
    Bullets("<b>[[Open Recent]]</b>: die letzten 10 Projekte. Ein nicht auffindbares Projekt ist grau; "
            "„[[Clear List]]“ leert die Liste.",
            "<b>[[Open Project Folder]]</b>: öffnet den Explorer mit ausgewählter .pgo-Datei. Dieselbe Schaltfläche "
            "befindet sich rechts von „[[Save]]“ in der Werkzeugleiste.",
            "<b>[[Close]] (Strg+W)</b>: schließt das Projekt. Bei Änderungen bietet Papagayo an, sie zu speichern.",
            '<b>Beim Start</b> bietet Papagayo an, das zuletzt gespeicherte Projekt zu öffnen. Abschalten: „Nicht mehr fragen“ oder <b>[[File]] → [[Offer the Last Project at Startup]]</b>.'),
    H3("Eine verschobene oder umbenannte Audiodatei"),
    P("Liegt die Audiodatei nicht mehr an ihrem Platz, sucht Papagayo sie neben dem Projekt, in seinen Unterordnern "
      "und im übergeordneten Ordner. Findet es sie, schlägt es vor, sie zu verwenden; sonst wählen Sie sie selbst. "
      "Speichern Sie das Projekt, um den neuen Ort zu behalten."),
    Fig("relink", "Die Audiodatei wurde in einem anderen Ordner gefunden."),
    Tip("Der Zoom bleibt erhalten", "Jedes Lied öffnet sich wieder mit demselben Zoom und an derselben Stelle wie beim "
        "letzten Schließen. Beim ersten Öffnen wird die ganze Wellenform gezeigt."),
]),
("03", "Der Text und die Zerlegung", "Den Text vorbereiten und die Folge der Mundformen bestimmen.", [
    Steps("Geben Sie den Text der Figur in <b>[[Spoken text:]]</b> ein. Jede Zeile wird ein Satz (grün).",
          "Wählen Sie die Zerlegungssprache unter dem Text. Papagayo zerlegt die Wörter sofort in Mundformen "
          "nach dieser Sprache."),
    Fig("bottom_row", "Zerlegungssprache, Schaltfläche „[[Breakdown]]“ und Export."),
    H3("Die Zerlegungssprachen"),
    Side([Defs(("English", "Aussprachewörterbuch mit über 100 000 Wörtern."),
               ("Français", "Leseregeln mit Bindungen (liaisons): „les‿amis“ fügt den Laut [z] hinzu."),
               ("Español und Italiano", "Leseregeln (diese Sprachen werden gelesen, wie sie geschrieben werden)."))],
         Fig("voice_languages", "Liste der Sprachen."), 78),
    Fig("waveform", "Sätze, Wörter und Mundformen auf der Zeitleiste."),
    Warn("Den Text ändern", "Eine Textänderung verschiebt nichts, was schon platziert ist: Nur die geänderten Sätze "
         "werden neu berechnet. Die Schaltfläche <b>[[Breakdown]]</b> berechnet die ganze Stimme neu; die Handarbeit geht dabei verloren."),
]),
("04", "Automatische Synchronisation", "Papagayo analysiert den Ton, um Sätze, Wörter und Mundformen zur richtigen Zeit zu platzieren.", [
    P("Klicken Sie auf <b>[[Synchronize With the Sound...]]</b> (neben „[[Breakdown]]“ oder im Menü „[[Edit]]“). "
      "Englisch, Französisch, Spanisch und Italienisch werden unterstützt, je nach Sprache der aktiven Stimme."),
    Bullets("Vor dem Start warnt Papagayo, dass die bestehende Synchronisation ersetzt wird. Schalten Sie diese "
            "Warnung unter <b>[[Edit]] → [[Ask Before Synchronizing]]</b> aus.",
            "Beim ersten Gebrauch einer Sprache wird ein Spracherkennungsmodell zum Herunterladen angeboten "
            "(etwa 40 MB, nur einmal). Ohne Internet laden Sie es woanders herunter und wählen <b>[[I Already Have the .zip File...]]</b>.",
            "Mit einer In-/Out-Auswahl werden nur die Sätze der Auswahl synchronisiert.",
            "Nicht erkannte Wörter werden zwischen ihre Nachbarn gesetzt und rot umrandet. Prüfen und verschieben Sie "
            "sie bei Bedarf; das Rot verschwindet, sobald sie verschoben werden. <b>Strg+Z</b> macht die ganze Synchronisation rückgängig."),
    Figs(("autosync_warning", "Warnung vor dem Synchronisieren.", 56),
         ("autosync_result", "Ergebnis der automatischen Synchronisation.", 44)),
    Fig("autosync_waveform", "Nicht erkannte Wörter, rot umrandet."),
    H3("Die Stimme eines Liedes isolieren"),
    P("Für bessere Ergebnisse verwenden Sie eine Spur nur mit der Stimme. Kreuzen Sie <b>Zuerst die Stimme isolieren</b> "
      "in der Warnung an oder <b>[[Isolate the Voice Before Synchronizing]]</b> im Menü „[[Edit]]“. Papagayo entfernt "
      "die Musik mit dem kostenlosen Modell von Ultimate Vocal Remover (64 MB, einmal heruntergeladen)."),
    P("Mit einer DirectX-12-Grafikkarte (NVIDIA, AMD, Intel) dauert das einige Sekunden bis ein, zwei Minuten; nur "
      "mit dem Prozessor mehrere Minuten. Das Fenster zeigt das verwendete Gerät und die Restzeit. Die Stimme wird "
      "neben dem Lied aufbewahrt (Lied (Stimme).wav), damit die Isolation nicht wiederholt wird. Das Projekt behält "
      "das Originallied."),
]),
("04", "Die Synchronisation von Hand anpassen", "Ziehen Sie Sätze, Wörter und Mundformen, um sie genau auf den Ton zu setzen.", [
    P("Wenn die Maus über einem Satz oder Wort steht, wird der Teil dunkler, den ein Klick greifen würde."),
    Hover(("hover_start", "Anfang", "Ziehen Sie den linken Rand, um den Anfang anzupassen."),
          ("hover_middle", "Mitte", "Ziehen Sie die Mitte, um das ganze Element zu verschieben."),
          ("hover_end", "Ende", "Ziehen Sie den rechten Rand, um das Ende anzupassen.")),
    H3("Regeln beim Verschieben"),
    Bullets("Wer einen Satz verschiebt, verschiebt auch seine Wörter und Mundformen; Dehnen verteilt sie neu. "
            "Ein verschobenes Wort nimmt seine Münder mit; ein Mund bewegt sich für sich allein.",
            "Am Fensterrand scrollt die Wellenform beim Ziehen von selbst.",
            "In der Mitte gefasst, wird ein Wort ganz verschoben; am Rand gefasst, wird dieser Rand gedehnt. Ein Wort von nur zwei Bildern hat keine Mitte: Die obere Hälfte verschiebt es, die untere dehnt seine Ränder.",
            "Solange ein Satz gehalten wird, führen zwei feine dunkelgrüne Linien von seinen Enden bis zum unteren Rand "
            "der Wellenform, um ihn am Ton auszurichten.",
            "Beim Ziehen bleibt der Cursor stumm an seinem Platz: Setzen Sie ihn zuerst an die richtige Stelle und "
            "ziehen Sie dann das Wort an ihn heran.",
            "Fallen In und Out mit den Rändern der Wörter zusammen, ändert das Dehnen des ersten oder letzten Wortes "
            "auch die Auswahl.",
            "Ein Doppelklick auf einen Satz, ein Wort oder einen Mund spielt diesen Abschnitt ab und setzt den Cursor "
            "dann an seinen Anfang zurück."),
    P('<b>Strg</b> beim Verkürzen eines Satzes am Rand: Ist das Randwort am Minimum, schiebt es die nächsten Wörter (erst die Pausen, dann die Wörter selbst); geschobene Wörter erhalten einen roten Rahmen. <b>[[View]] → [[Magnet]]</b> (Taste <b>M</b>): Ränder rasten an In, Out und dem Abspielcursor ein, In und Out an den Satzrändern; mit <b>Alt</b> ohne Magnet ziehen.'),
]),
("04", "Sätze sperren", "Änderungen bestätigen und die fertige Synchronisation schützen.", [
    P("Nach dem Verschieben eines Satzes fragt Papagayo nach einer Bestätigung. <b>Nein</b> stellt alles wieder her. "
      "Schalten Sie die Frage mit dem Kästchen unten aus oder unter <b>[[Edit]] → [[Ask Before Moving a Phrase]]</b> wieder ein."),
    Fig("question_phrase", "Bestätigung nach dem Verschieben oder Ändern eines Satzes."),
    Bullets("Rechtsklick auf einen synchronisierten oder von Hand gesetzten Satz → <b>[[Lock This Phrase]]</b>. Für In/Out: "
            "<b>[[Lock the Phrases of the Selection]]</b> (Strg+L).",
            "<b>[[Unlock the Phrases of the Selection]]</b> (Strg+Umschalt+L) hebt die Sperre auf. Ein Schloss am Satzende "
            "zeigt, dass sich seine Elemente nicht mehr bewegen. Die Schlösser werden mit dem Projekt gespeichert. Ein gesperrter Satz wird rot angezeigt, nach dem Entsperren wieder grün."),
    Warn("Achtung", "Solange ein Satz gesperrt ist, ist keine Synchronisation möglich. <b>[[Unlock All Phrases]]</b> oder "
         "<b>[[Breakdown]]</b> entfernt die Schlösser."),
    Sub("05", "Ein Wort korrigieren"),
    P("Klicken Sie mit der rechten Maustaste auf ein Wort (orange) in der Zeitleiste."),
    Fig("word_dialog", "Fenster zum Korrigieren des Wortes und seiner Mundformen."),
    Bullets("Korrigieren Sie die Schreibweise in <b>[[Word:]]</b>: Die Münder werden beim Tippen neu berechnet. Das Wort "
            "ändert sich auch im grünen Satz und im gesprochenen Text, ohne etwas zu verschieben.",
            "Ändern Sie die Münder mit den Schaltflächen (AI, O, E, U, L, WQ, MBP, FV, etc, rest) oder im Feld. Eine "
            "Schaltfläche fügt ihren Mund am Cursor ein oder ersetzt den ausgewählten Mund.",
            "Kreuzen Sie <b>Merken…</b> an, um diese Aussprache in Ihr persönliches Wörterbuch aufzunehmen und für "
            "dieses Wort in allen Projekten zu verwenden."),
]),
("06", "Das persönliche Wörterbuch", "Eigene Aussprachen in allen Projekten wiederverwenden.", [
    P("<b>[[Edit]] → [[Personal Dictionary...]]</b> zeigt Ihre eigenen Aussprachen. Sie haben in jedem Projekt Vorrang "
      "vor der automatischen Zerlegung, für die angegebene Sprache."),
    Fig("dictionary", "Persönliches Wörterbuch: Sprache, Wort, Mundformen und Bearbeitungsschaltflächen."),
    Steps("Fügen Sie Wörter hinzu, ändern oder entfernen Sie sie, und klicken Sie dann auf <b>OK</b>.",
          "Die Schaltflächen unter der Liste fügen die passende Mundform in das Feld <b>[[Mouths]]</b> des gewählten "
          "Wortes an der Cursorposition ein. Für ein neues Wort werden die Münder sofort vorgeschlagen und lassen "
          "sich nachbessern."),
    Tip("Änderungen anwenden", "Das Kästchen unten im Fenster wendet die Änderungen sofort auf das geöffnete Projekt an."),
]),
("07", "Anhören", "Wiedergabe, Geschwindigkeit und Cursorposition steuern.", [
    Fig("toolbar_groups", "A — Datei; B — Wiedergabe; C — Zoom; D — Auswahl (Kapitel 8)."),
    P("Gruppe A: öffnen, speichern, Projektordner öffnen. Gruppe B: Wiedergabesteuerung."),
    Keys([("[[Go to Start]]", "Setzt den Cursor an den Anfang (Taste Pos1)."),
          ("[[Play]]", "Vom In-Punkt (oder Anfang) bis zum Out-Punkt (oder Ende)."),
          ("[[Pause]]", "Hält an; die Schaltfläche bleibt gedrückt. Ein weiterer Klick setzt an derselben Stelle fort."),
          ("[[Stop]]", "Beendet die Wiedergabe."),
          ("[[Go to End]]", "Setzt den Cursor ans Ende (Taste Ende)."),
          ("[[Loop Selection]]", "Wiederholt die Auswahl (L); das Symbol wird grün."),
          ("1× / ¾× / ½× / ¼×", "Wiedergabegeschwindigkeit; der verlangsamte Ton behält seine Tonhöhe.")], col=34),
    Side([P("<b>Ein Klick in die Wellenform</b> (außerhalb von Sätzen, Wörtern und Mündern) setzt den Cursor dorthin. "
            "Klicken Sie auf „[[Play]]“, um dort zu beginnen."),
          P("<b>Klicken und ziehen</b> Sie, um den Ton unter der Maus zu hören. Beim Loslassen kehrt der Cursor zur "
            "Klickstelle zurück."),
          P("<b>Die Leertaste</b> wirkt wie „[[Pause]]“: Sie hält an und setzt dann an der Haltestelle oder am Klick "
            "fort. Nach „[[Stop]]“ beginnt die Wiedergabe wieder am In-Punkt. Diese Befehle stehen auch im Menü "
            "„[[Playback]]“.")],
         Fig("menu_playback", "Das Menü „[[Playback]]“."), 60),
]),
("08", "Die In-/Out-Auswahl", "Das Lineal oben auf der Zeitleiste legt den Teil fest, an dem Sie arbeiten.", [
    Fig("ruler_selection", "Auswahl auf dem Lineal zwischen In- und Out-Punkt."),
    H3("Die Auswahl erstellen und anpassen"),
    Bullets("Ziehen Sie auf dem Lineal, um einen Bereich auszuwählen (blau). Ein Klick setzt den In-Punkt, "
            "Umschalt+Klick den Out-Punkt.",
            "Ein zweiter Klick rechts vom In-Punkt setzt den Out-Punkt. Sind beide Punkte gesetzt, ändern weitere "
            "Klicks die Auswahl nicht mehr. Neu beginnen: Rechtsklick → <b>[[Clear Selection]]</b>.",
            "Ein Doppelklick in die Auswahl (auf dem Lineal oder in der Wellenform zwischen den Blöcken) zoomt auf sie.",
            "Das Lineal zeigt die Bildnummern ab 1. <b>[[View]] → [[Ruler in Minutes:Seconds]]</b> zeigt stattdessen "
            "den Anfang jedes Bildes als Zeit.",
            "Ziehen Sie die kleinen blauen Fahnen, um In und Out anzupassen. Die Wiedergabe läuft in der Auswahl, "
            "in Schleife, wenn die Wiederholung an ist."),
    Figs(("menu_ruler", "Rechtsklick auf das Lineal: Punkte setzen oder entfernen oder die Auswahl löschen."),
         ("menu_zoomsel", "Rechtsklick auf „[[Zoom to Selection]]“: die Auswahl löschen.")),
    H3("Die D-Schaltflächen der Werkzeugleiste"),
    Cards(("Umschalt+I / Umschalt+O", "Zum In- / Out-Punkt."), ("Z", "[[Zoom to Selection]].")),
    Tip("Rückgängig", "All diese Aktionen lassen sich mit <b>Strg+Z</b> rückgängig machen."),
]),
("09", "Zoomen und Verschieben", "Den Zoom steuern, ohne die Position auf der Zeitleiste zu verlieren.", [
    Bullets("C-Schaltflächen: <b>[[Zoom In]], [[Zoom Out]], [[Normal Zoom]], [[Whole Waveform]]</b> (das ganze Lied im Fenster).",
            "<b>Strg + Mausrad</b> über der Wellenform: Zoom um den Mauszeiger.",
            '<b>Mausrad</b> über der Wellenform: Die Zeitleiste verschiebt sich nach rechts oder links; der Cursor bleibt stehen.',
            "<b>[[Zoom to Selection]] (Z)</b>: Die Auswahl füllt das Fenster."),
    Fig("overview", "Liedübersicht und blauer Rahmen des sichtbaren Teils."),
    P("Rechts vom Namen der Stimme zeigt die Übersicht die ganze Wellenform, eine Skala in Sekunden, den roten Cursor, "
      "die Auswahl und den blauen Rahmen. Ziehen Sie den Rahmen, um sich im Lied zu bewegen."),
    Sub("10", "Mehrere Stimmen"),
    P("Ein Projekt kann mehrere Stimmen enthalten, zum Beispiel einen Dialog zwischen zwei Figuren. Jede Stimme hat "
      "ihren Namen, ihren Text, ihre Zerlegungssprache und ihre eigene Synchronisation."),
    Side([P("<b>[[New]]</b> fügt eine Stimme hinzu und fragt nach ihrem Text: „[[Open a lyrics file (.txt)...]]“, "
            "„[[Copy the text of the voice:]]“ (einer anderen Stimme, mit ihrer Sprache) oder „[[Leave it empty (type it later)]]“."),
          P("Klicken Sie auf eine Stimme, um sie anzuzeigen."),
          P("<b>[[Clone]]</b> kopiert die ausgewählte Stimme (Text, Sätze, Wörter, Münder und Positionen) und setzt die "
            "Kopie direkt dahinter."),
          P("<b>[[Delete]]</b> entfernt die ausgewählte Stimme nach einer Bestätigung.")],
         Fig("voices", "Stimmenliste und Verwaltungsschaltflächen."), 57),
]),
("11", "Bilder pro Sekunde und Export", "Die Bildrate einstellen und die Daten an die Animationssoftware übergeben.", [
    P("Das Feld <b>FPS</b> (oben rechts) gibt die Anzahl der Bilder pro Sekunde an. Wenn Sie es ändern, bietet "
      "Papagayo an, die Synchronisation umzurechnen (alles bleibt am selben Moment des Tons, empfohlen) oder die "
      "Bildnummern zu behalten."),
    Fig("fps_question", "Änderung der Bilder pro Sekunde."),
    P("Zum Exportieren wählen Sie das Format unter dem Text und klicken auf <b>[[Export...]]</b>. xLights liest die "
      ".pgo-Datei selbst direkt."),
    Cards(("20 FPS", "xLights: Zeitraster 50 ms."), ("40 FPS", "xLights: Zeitraster 25 ms.")),
    P("Mit diesen Einstellungen fallen die Mundformen genau auf die Zellen der xLights-Sequenz."),
    Sub("12", "Rückgängig und Speichern"),
    Side([P("<b>[[Edit]] → [[Undo]] (Strg+Z)</b> und <b>Strg+Y</b>: Text, Synchronisation, Wörter, In-/Out-Punkte und "
            "Bildrate rückgängig machen oder wiederherstellen. Das Menü zeigt, welche Aktion rückgängig gemacht wird."),
          P("<b>[[Save]] (Strg+S)</b> speichert das Projekt. Ein Sternchen (*) im Titel zeigt ungespeicherte Änderungen."),
          P("<b>[[File]] → [[Auto-Save Every 5 Minutes]]</b> (standardmäßig an) speichert die Änderungen alle "
            "5 Minuten. Eine Meldung erscheint in der Statusleiste unten im Fenster.")],
         Fig("menu_edit", "Das Menü „[[Edit]]“."), 60),
    Warn("Erstes Speichern", "Das automatische Speichern gilt nicht für ein neues, noch nie gespeichertes Projekt. "
         "Speichern Sie es zuerst einmal mit <b>[[Save]]</b>."),
]),
("12", "Sprache und Tastenkürzel", "Die Oberfläche anpassen und Befehle schnell erreichen.", [
    P("<b>[[View]] → [[Interface Language]]</b>: automatisch (die Sprache von Windows) oder eine der acht Sprachen. "
      "Die Änderung wirkt sofort. Steht die Maus über einer Sprache, erscheint ihr Name in der aktuellen Sprache. "
      "Dieses Handbuch folgt der Sprache der Oberfläche."),
    P('<b>[[View]] → [[Theme]]</b>: [[Automatic (like Windows)]], [[Light]] oder [[Dark]]. Die Änderung wirkt sofort und bleibt erhalten.'),
    P('<b>[[Help]] → [[Check for Updates...]]</b>: sucht auf GitHub nach einer neuen Version, auch von selbst beim Start (einmal am Tag, still, wenn alles aktuell ist); abschaltbar mit <b>[[Help]] → [[Check for Updates at Startup]]</b>. <b>[[Download]]</b> öffnet die Seite der neuen Version, <b>[[Skip This Version]]</b> bietet sie nicht mehr an.'),
    Fig("menu_view", "Menü zur Wahl der Sprache der Oberfläche."),
    H3("Tastenkürzel"),
    Keys([("Leertaste", "Wiedergabe / Pause"), ("Pos1 / Ende", "Zum Anfang / zum Ende"), ("L", "Wiederholung"),
          ('← / → (Umschalt: 1 s)', 'Vorheriges / nächstes Bild, mit Ton'), ("1 / 2 / 3 / 4", "Geschwindigkeit: 1×, ¾×, ½×, ¼×"), ("Z", "Auf die Auswahl zoomen"),
          ("Umschalt+I / Umschalt+O", "Zum In- / Out-Punkt"), ("Strg + Mausrad", "Zoom um den Mauszeiger"),
          ("Strg+N / Strg+O / Strg+S / Strg+W", "Neues Projekt / öffnen / speichern / schließen"),
          ("Strg+Z / Strg+Y", "Rückgängig / wiederherstellen"), ("F1", "Dieses Handbuch")],
         head=("Tasten", "Aktion"), col=36),
]),
("13", 'Eigene Münder', 'Eigene Mundzeichnungen beim Synchronisieren anzeigen.', [
    P('Oben in der Stimmenliste wählen Sie den Mundsatz, der für das Bild am Cursor gezeigt wird. Neben den vier Sätzen von Papagayo können Sie eigene hinzufügen. Die Münder sind nur eine <b>Vorschau</b>: Der Export enthält die Namen der Mundformen, das endgültige Aussehen bestimmt die Animationssoftware (in xLights das Gesichtsmodell).'),
    Fig("mouth_shapes", 'Die 10 Mundformen (hier der Satz „Preston Blair“).'),
    Steps('<b>[[View]] → [[Mouth Sets]] → [[Create a Mouth Set Template...]]</b>: ein Ordner mit den 10 Bildern von „[[Mouth 1]]“ und einer Anleitung.',
          'Ersetzen Sie jedes Bild durch Ihre Zeichnung <b>mit demselben Namen</b> (PNG oder JPG, alle gleich groß, möglichst quadratisch).',
          'Benennen Sie den Ordner nach Ihrem Satz.',
          '<b>[[View]] → [[Mouth Sets]] → [[Add a Mouth Set...]]</b> und den Ordner wählen. Der Satz erscheint in der Liste und bleibt für das nächste Mal erhalten.'),
    Keys2([('AI', 'A, I (Vater, Bild)'),
          ('E', 'E (Bett, See)'),
          ('O', 'O (Sonne)'),
          ('U', 'U (gut)'),
          ('WQ', 'W (engl. we)'),
          ('MBP', 'M, B, P: Lippen zu'),
          ('FV', 'F, V, W: Zähne auf der Lippe'),
          ('L', 'L: Zunge hinter den Zähnen'),
          ('etc', 'die übrigen Konsonanten'),
          ('rest', 'Mund in Ruhe')],
         head=('Bild', 'Laute'), col=24),
    Warn('Fehlende Bilder', 'Ein Ordner, dem eines der 10 Bilder fehlt, wird abgelehnt, und die fehlenden Namen werden angezeigt. Die Bilder bleiben in Ihrem Ordner: Eine überarbeitete Zeichnung wird beim nächsten Start neu gelesen. Ein Rechtsklick auf den Mund öffnet dasselbe Menü.'),
]),
]
