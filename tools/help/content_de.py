TITLE = "Papagayo-Anleitung"
INTRO = ("Papagayo synchronisiert die Lippen einer Figur mit einer aufgenommenen Stimme: Sie geben ihm einen Ton und den "
         "gesprochenen Text, es zerlegt den Text in <i>Münder</i> (Phoneme) und setzt sie auf die Zeitleiste. Danach passen "
         "Sie das Timing mit der Maus an und exportieren das Ergebnis in Ihr Animationsprogramm oder nach xLights. Diese "
         "Anleitung zeigt alle Funktionen in der Reihenfolge, in der man sie benutzt.")

CHAPTERS = [
("fenster", "1. Das Papagayo-Fenster", """
{img:main_numbered|Das Hauptfenster mit einem geöffneten Projekt}
<ol>
<li><b>Die Menüs</b>: [[File]], [[Edit]], [[View]], [[Playback]], [[Help]].</li>
<li><b>Die Werkzeugleiste</b>: Datei, Wiedergabe, Zoom und Auswahl (siehe Kapitel 7).</li>
<li><b>Die Zeitleiste</b>: die Wellenform, das Lineal in Bildern, die <span style="color:#5a9a2a">Sätze in Grün</span>,
die <span style="color:#c77a20">Wörter in Orange</span> und die <span style="color:#b0507a">Münder in Rosa</span>.</li>
<li><b>Der Mund</b> für das Bild unter dem Cursor.</li>
<li><b>Der Mundsatz</b> für die Vorschau.</li>
<li><b>Der Name der Stimme</b>.</li>
<li><b>Die Übersicht über das ganze Lied</b>, mit dem roten Cursor und der Auswahl.</li>
<li><b>Der gesprochene Text</b> der Stimme.</li>
<li><b>Die Zerlegungssprache</b> der Stimme und die Schaltfläche [[Breakdown]].</li>
<li><b>Der Export</b>: das Format und die Schaltfläche [[Export...]].</li>
<li><b>Die Liste der Stimmen</b> im Projekt.</li>
<li><b>Die Bilder pro Sekunde</b> (FPS) des Projekts.</li>
</ol>
"""),

("oeffnen", "2. Einen Ton oder ein Projekt öffnen", """
<p>Verwenden Sie [[File]] → [[Open]] (Strg+O) oder ziehen Sie einfach eine Datei in das Fenster. Papagayo liest
<b>WAV</b>-, <b>AIFF</b>- und <b>MP3</b>-Töne sowie eigene <b>.pgo</b>-Projekte.</p>
<p>Wenn Sie ein <b>Lied</b> öffnen (kein .pgo-Projekt), fragt Papagayo zuerst nach den <b>Bildern pro Sekunde</b> des neuen Projekts, mit den üblichen Möglichkeiten: 20 oder 40 für xLights (Raster 50 ms oder 25 ms), 24 für Kino, 25 oder 30 für Video… Die letzte Wahl wird vorgeschlagen. Danach bietet es an, <b>das Projekt sofort zu speichern</b>, neben dem Lied und mit demselben Namen. <b>Abbrechen</b> bei der ersten Frage öffnet nichts.</p>
<p>Für ein neues Projekt wählen Sie [[File]] → [[New Project...]] (Strg+N) und dann das Lied: Die Fragen oben folgen. Nach dem Speichern bietet Papagayo an, eine <b>Liedtextdatei</b> zu öffnen (.txt, ein Satz pro Zeile): Ihr Text kommt direkt in die Stimme.</p>
{img:new_fps|Die Frage nach den Bildern pro Sekunde für ein neues Projekt}
{img:menu_file|Das Menü Datei und die zuletzt geöffneten Projekte}
<ul>
<li>[[Open Recent]]: die letzten 10 Projekte. Ein nicht gefundenes Projekt ist ausgegraut; [[Clear List]] leert die Liste.</li>
<li>[[Open Project Folder]]: öffnet den Ordner des Projekts im Explorer, mit der markierten .pgo-Datei.
Dieselbe Schaltfläche befindet sich rechts von [[Save]] in der Werkzeugleiste.</li>
<li>[[Close]] (Strg+W): schließt das Projekt (Papagayo bietet an, Änderungen zu speichern).</li>
</ul>
<h3>Ein verschobener oder umbenannter Ton</h3>
<p>Wenn der Ton eines Projekts nicht mehr an seinem Platz ist, sucht Papagayo ihn neben dem Projekt, in dessen
Unterordnern und im Ordner darüber. Findet es ihn, schlägt es vor, ihn zu verwenden; sonst können Sie ihn mit
[[Locate...]] auswählen. Speichern Sie danach das Projekt, um den neuen Ort zu behalten.</p>
{img:relink|Der Ton wurde an einem anderen Ort gefunden}
<p class="tip">Jedes Lied öffnet sich wieder mit demselben Zoom und an derselben Stelle wie beim letzten Schließen.
Beim ersten Mal wird die ganze Wellenform angezeigt.</p>
"""),

("text", "3. Der Text und die Zerlegung", """
<p>Tippen Sie in [[Spoken text:]] ein, was die Stimme sagt. <b>Jede Zeile wird zu einem Satz</b> (in Grün). Papagayo
zerlegt sofort jedes Wort in Münder, in der unter dem Text gewählten Sprache.</p>
{img:bottom_row|Die Zerlegungssprache, die Schaltfläche Zerlegen und der Export}
{img:voice_languages|Die Zerlegungssprachen}
<ul>
<li><b>English</b>: mit einem Aussprachewörterbuch von mehr als 100.000 Wörtern.</li>
<li><b>Français</b>: mit Leseregeln, einschließlich der <b>Liaisons</b> („les‿amis“ fügt „les“ ein z hinzu).</li>
<li><b>Español</b> und <b>Italiano</b>: mit Leseregeln (diese Sprachen werden gelesen, wie sie geschrieben werden).</li>
</ul>
<p>Eine Änderung des Textes verschiebt nichts, was schon abgestimmt ist: nur die geänderten Sätze werden neu berechnet.
Die Schaltfläche [[Breakdown]] berechnet die ganze Stimme neu (von Hand angepasstes Timing geht dann verloren).</p>
{img:waveform|Sätze, Wörter und Münder auf der Zeitleiste}
"""),

("timing", "4. Das Timing anpassen", """
<h3>Die automatische Synchronisation</h3>
<p>Die Schaltfläche [[Synchronize With the Sound...]] (neben [[Breakdown]], auch im Menü [[Edit]]) hört das Lied an und setzt Sätze, Wörter und Münder von selbst dorthin, wo sie zu hören sind. Sie funktioniert auf Englisch, Französisch, Spanisch und Italienisch, je nach Sprache der Stimme (unten links).</p>
<ul>
<li>Vor dem Start warnt Papagayo, dass das bisherige Timing ersetzt wird (die Frage lässt sich abschalten: [[Ask Before Synchronizing]], Menü [[Edit]]).</li>
<li>Beim ersten Mal für eine Sprache bietet Papagayo an, ihr Spracherkennungsmodell herunterzuladen (etwa 40 MB, nur einmal). Ohne Internet laden Sie es anderswo herunter und wählen [[I Already Have the .zip File...]].</li>
<li>Mit einer In/Out-Auswahl werden nur die Sätze der Auswahl synchronisiert.</li>
<li>Die Wörter, die Papagayo nicht erkannt hat, stehen zwischen ihren Nachbarn und sind <b>rot umrandet</b>: Prüfen und verschieben Sie sie bei Bedarf (das Rot verschwindet, sobald man sie verschiebt).</li>
<li>Strg+Z macht die ganze Synchronisation rückgängig.</li>
<li>Mit Musik ist das Ergebnis ungenauer: Eine Spur nur mit der Stimme liefert die besten Ergebnisse. Kreuzen Sie in der Warnung [[Isolate the voice first (song with music; takes a while the first time)]] an (oder [[Isolate the Voice Before Synchronizing]], Menü [[Edit]]): Papagayo entfernt zuerst die Musik, mit dem kostenlosen Stimmisolierungsmodell von Ultimate Vocal Remover (64 MB, einmal heruntergeladen). Auf einer Grafikkarte (DirectX 12: NVIDIA, AMD, Intel) dauert das einige Sekunden bis ein, zwei Minuten, nur mit dem Prozessor mehrere Minuten; das Fenster zeigt, wo gerechnet wird, und die verbleibende Zeit; die Stimme wird dann neben dem Lied aufbewahrt (<i>Lied (Stimme).wav</i>), und die nächsten Male geht es sofort. Das Projekt behält das echte Lied.</li>
</ul>
{img:autosync_warning|Die Warnung vor dem Synchronisieren}
{img:autosync_model|Beim ersten Mal: das Modell der Sprache}
{img:autosync_result|Das Ergebnis}
{img:autosync_waveform|Die nicht erkannten Wörter, rot umrandet}
<h3>Von Hand anpassen</h3>
<p>Ziehen Sie Sätze, Wörter und Münder mit der Maus genau auf den Ton.
Wenn die Maus über einem Satz oder einem Wort ist, <b>wird der Teil, den ein Klick greifen würde, dunkler</b>:</p>
{img:hover_start|Der Anfang: wird gedehnt}
{img:hover_middle|Die Mitte: alles wird verschoben}
{img:hover_end|Das Ende: wird gedehnt}
<ul>
<li>Das Verschieben eines <b>Satzes</b> verschiebt auch seine Wörter und Münder; Dehnen verteilt sie neu.</li>
<li>Das Verschieben eines <b>Wortes</b> verschiebt seine Münder; ein <b>Mund</b> wird allein verschoben.</li>
<li>Nahe am Fensterrand rollt die Wellenform beim Ziehen von selbst weiter.</li>
<li>Die <b>obere Hälfte eines Wortes</b> verschiebt es immer ganz, auch ein kurzes; die untere Hälfte dehnt seine Ränder.</li>
<li>Solange ein Satz gehalten wird, führen zwei feine <b>dunkelgrüne Linien</b> von seinen Enden bis zum unteren Teil der Wellenform (über den Mündern), um ihn am Ton auszurichten.</li>
<li>Beim Ziehen <b>bleibt der Cursor an seinem Platz</b>, ohne Ton: Setzen Sie ihn zuerst an die richtige Stelle und ziehen Sie dann das Wort daran.</li>
<li>Liegen In- und Out-Punkt genau auf den Rändern der Wörter, <b>nimmt das Dehnen</b> des ersten oder letzten Wortes <b>die Auswahl mit</b>.</li>
<li><b>Doppelklick</b> auf einen Satz, ein Wort oder einen Mund: Papagayo spielt ihn ab und setzt den Cursor dann an seinen Anfang zurück.</li>
</ul>
<p>Nach dem Verschieben eines Satzes fragt Papagayo, ob Sie einverstanden sind; <b>Nein</b> stellt alles wieder her.
Diese Frage lässt sich abschalten (Kästchen unten) und mit [[Edit]] → [[Ask Before Moving a Phrase]] wieder einschalten.</p>
<h3>Schlösser</h3>
<p>Ob synchronisiert oder von Hand gesetzt, ein Satz lässt sich sperren: Rechtsklick darauf → [[Lock This Phrase]] (oder [[Edit]] → [[Lock the Phrases of the Selection]], Strg+L, für die In/Out-Auswahl; [[Unlock the Phrases of the Selection]], Strg+Umschalt+L, entfernt sie): Am Ende des Satzes erscheint ein Schloss, und nichts darin lässt sich mehr verschieben. Solange ein Satz gesperrt ist, ist das Synchronisieren nicht möglich: [[Unlock All Phrases]] entfernt die Schlösser, ebenso [[Breakdown]]. Die Schlösser werden mit dem Projekt gespeichert.</p>
{img:question_phrase|Die Frage nach dem Verschieben eines Satzes}
"""),

("wort", "5. Ein Wort korrigieren", """
<p>Klicken Sie auf der Zeitleiste <b>mit der rechten Maustaste auf ein Wort</b> (in Orange):</p>
{img:word_dialog|Das Wortfenster}
<ul>
<li>Korrigieren Sie die Schreibweise in [[Word:]]: die Münder werden beim Tippen neu berechnet. Das Wort ändert sich
auch im grünen Satz und im gesprochenen Text, <b>ohne dass sich etwas verschiebt</b>.</li>
<li>Passen Sie die Münder mit den Schaltflächen (AI, O, E, U, L, WQ, MBP, FV, etc, rest) oder im Feld an. Eine Schaltfläche fügt ihren Mund an der Cursorposition ein (oder ersetzt den markierten Mund).</li>
<li>Kreuzen Sie <b>Merken…</b> an, um diese Aussprache in Ihrem persönlichen Wörterbuch zu speichern: sie gilt dann für
dieses Wort in allen Ihren Projekten.</li>
</ul>
"""),

("woerterbuch", "6. Das persönliche Wörterbuch", """
<p>[[Edit]] → [[Personal Dictionary...]] zeigt Ihre eigenen Aussprachen. Sie haben Vorrang vor der automatischen
Zerlegung, in jedem Projekt, für die angegebene Sprache.</p>
{img:dictionary|Das persönliche Wörterbuch}
<p>Fügen Sie Wörter hinzu, ändern oder entfernen Sie sie, dann OK. Das Kästchen unten wendet die Änderungen sofort auf das offene Projekt an.</p>
<p>Die <b>gleichen Mund-Schaltflächen</b> wie im Wortfenster stehen unter der Liste: Ein Klick fügt den Mund an der Cursorposition in das Feld [[Mouths]] des gewählten Wortes ein. Wenn Sie ein neues Wort tippen, werden seine Münder vorgeschlagen, bereit zum Anpassen.</p>
"""),

("hoeren", "7. Anhören", """
{img:toolbar_groups|Die Werkzeugleiste}
<p><b>A</b>: öffnen, speichern, Projektordner öffnen. <b>B</b>: die Wiedergabe. <b>C</b>: der Zoom.
<b>D</b>: die Auswahl (Kapitel 8).</p>
<table>
<tr><td class="key">[[Go to Start]]</td><td class="what">Der Cursor an den Anfang (Taste Pos1).</td></tr>
<tr><td class="key">[[Play]]</td><td class="what">Spielt vom In-Punkt (oder vom Anfang) bis zum Out-Punkt (oder zum Ende).</td></tr>
<tr><td class="key">[[Pause]]</td><td class="what">Pausiert; die Schaltfläche bleibt gedrückt. Ein weiterer Klick setzt an derselben Stelle fort.</td></tr>
<tr><td class="key">[[Stop]]</td><td class="what">Beendet die Wiedergabe.</td></tr>
<tr><td class="key">[[Go to End]]</td><td class="what">Der Cursor an das Ende (Taste Ende).</td></tr>
<tr><td class="key">[[Loop Selection]]</td><td class="what">Spielt die Auswahl immer wieder (Taste L); das Symbol wird grün.</td></tr>
<tr><td class="key">1× ▾</td><td class="what">Die Geschwindigkeit: 1, ¾, ½ oder ¼ (der verlangsamte Ton behält seine Tonhöhe).</td></tr>
</table>
<p><b>Ein Klick in die Wellenform</b> (außerhalb von Sätzen, Wörtern und Mündern) setzt den Cursor dorthin, und [[Play]] startet von dort. <b>Klicken und ziehen</b> Sie, um den Ton unter der Maus zu hören; beim Loslassen springt der Cursor an die Klickstelle zurück.</p>
<p>Die <b>Leertaste</b> wirkt wie [[Pause]]: Sie pausiert, und erneut gedrückt geht es dort weiter, wo der Cursor stehen blieb (oder an der angeklickten Stelle; nach [[Stop]] ab dem In-Punkt).
Dieselben Befehle stehen im Menü [[Playback]].</p>
{img:menu_playback|Das Menü Wiedergabe und seine Tastenkürzel}
"""),

("auswahl", "8. Die In/Out-Auswahl", """
<p>Das <b>Lineal</b> oben auf der Zeitleiste wählt den Teil, an dem Sie arbeiten:</p>
<ul>
<li><b>Ziehen</b> Sie im Lineal, um auszuwählen (in Blau); ein <b>Klick</b> setzt den In-Punkt,
<b>Umschalt+Klick</b> den Out-Punkt.</li>
<li>Ein zweiter <b>Klick</b> rechts vom In-Punkt setzt dort den Out-Punkt. Stehen In und Out, ändern weitere Klicks im Lineal nichts mehr (Rechtsklick → [[Clear Selection]], um neu zu beginnen).</li>
<li>Ein <b>Doppelklick</b> in die Auswahl (im Lineal oder in der Wellenform zwischen den Kästchen) zoomt auf sie.</li>
<li>Die Zahlen des Lineals sind <b>Bildnummern</b> (ab 1). [[View]] → [[Ruler in Minutes:Seconds]] zeigt stattdessen Zeiten (wo jedes Bild beginnt).</li>
<li>Ziehen Sie die kleinen blauen Fähnchen, um In und Out anzupassen.</li>
<li>Die Wiedergabe bleibt dann in der Auswahl (und wiederholt sich, wenn die Wiederholung an ist).</li>
</ul>
{img:ruler_selection|Eine Auswahl im Lineal}
<p><b>Rechtsklick ins Lineal</b>: Punkte setzen oder entfernen, Auswahl löschen.</p>
{img:menu_ruler|Das Menü des Lineals}
<p>Die Schaltflächen <b>D</b> der Werkzeugleiste: [[Go to In Point]] (Umschalt+I), [[Zoom to Selection]] (Z) und
[[Go to Out Point]] (Umschalt+O). Ein <b>Rechtsklick auf [[Zoom to Selection]]</b> bietet auch an, die Auswahl zu löschen.
Alle diese Aktionen lassen sich mit Strg+Z rückgängig machen.</p>
{img:menu_zoomsel|Rechtsklick auf die Schaltfläche Auf Auswahl zoomen}
"""),

("zoom", "9. Zoomen und bewegen", """
<ul>
<li>Die Schaltflächen <b>C</b>: [[Zoom In]], [[Zoom Out]], [[Normal Zoom]] und [[Whole Waveform]] (das ganze Lied im Fenster).</li>
<li><b>Strg + Mausrad</b> auf der Wellenform: Zoom um die Maus herum.</li>
<li>[[Zoom to Selection]] (Z): die Auswahl füllt das Fenster.</li>
</ul>
<p><b>Die Übersicht über das ganze Lied</b>, rechts vom Namen der Stimme, zeigt die ganze Wellenform mit einer Skala in
Sekunden, den roten Cursor, die Auswahl und einen blauen Rahmen: den im großen Fenster sichtbaren Teil.
<b>Ziehen Sie diesen Rahmen</b>, um sich im Lied zu bewegen.</p>
{img:overview|Die Liedübersicht und der Rahmen des sichtbaren Teils}
"""),

("stimmen", "10. Mehrere Stimmen", """
<p>Ein Projekt kann mehrere Stimmen enthalten (zum Beispiel einen Dialog zwischen zwei Figuren).
Jede Stimme hat ihren eigenen Namen, Text, ihre Zerlegungssprache und ihr Timing.</p>
{img:voices|Die Liste der Stimmen}
<p>[[New]] fügt eine Stimme hinzu (Papagayo fragt dann nach ihrem Text: [[Open a lyrics file (.txt)...]], [[Copy the text of the voice:]] einer anderen Stimme, die schon Text hat, samt Sprache, oder [[Leave it empty (type it later)]]), [[Delete]] entfernt die ausgewählte. Klicken Sie auf eine Stimme, um sie anzuzeigen. [[Clone]] erstellt eine Kopie der ausgewählten Stimme (Text, Sätze, Wörter, Münder und ihre Positionen) direkt dahinter; [[Delete]] fragt nach, bevor eine Stimme entfernt wird.</p>
"""),

("export", "11. Bilder pro Sekunde und Export", """
<p>Das Feld <b>FPS</b> (oben rechts) gibt die Zahl der Bilder pro Sekunde an. Wenn Sie es ändern, bietet Papagayo an,
<b>das Timing umzurechnen</b> (alles bleibt an derselben Stelle im Ton, empfohlen) oder die Bildnummern zu behalten.</p>
{img:fps_question|Die Bilder pro Sekunde ändern}
<p>Zum Exportieren wählen Sie das Format unter dem Text, dann [[Export...]]. <b>xLights</b> liest die .pgo-Datei selbst direkt.</p>
<p class="tip">Für xLights: wählen Sie <b>20 FPS</b> für eine Sequenz mit 50 ms oder <b>40 FPS</b> für eine Sequenz mit 25 ms.
Dann fallen die Münder genau auf die Zellen der Sequenz.</p>
"""),

("rueckgaengig", "12. Rückgängig, Speichern, Sprache und Tastenkürzel", """
<p>Alles lässt sich mit [[Edit]] → [[Undo]] (Strg+Z) rückgängig machen und mit Strg+Y wiederherstellen: Text, Timing,
Wörter, In/Out-Punkte, Bilder pro Sekunde. Das Menü zeigt, was rückgängig gemacht wird.</p>
{img:menu_edit|Das Menü Bearbeiten}
<p>[[Save]] (Strg+S) speichert das Projekt; ein Sternchen * im Fenstertitel zeigt ungespeicherte Änderungen.</p>
<p>[[File]] → [[Auto-Save Every 5 Minutes]] (standardmäßig aktiv): Alle 5 Minuten wird ein Projekt mit ungespeicherten Änderungen von selbst gespeichert; eine kurze Meldung in der Statusleiste unten im Fenster zeigt das an. Ein neues, noch nie gespeichertes Projekt bleibt unberührt: Speichern Sie es einmal mit [[Save]].</p>
<h3>Die Sprache der Oberfläche</h3>
<p>[[View]] → [[Interface Language]]: automatisch (die Sprache von Windows) oder eine der 8 Sprachen.
Die Änderung wirkt sofort. Wenn die Maus über einer Sprache ist, erscheint ihr Name in der aktuellen Sprache.
Diese Anleitung folgt der Sprache der Oberfläche.</p>
{img:menu_view|Die Sprache der Oberfläche}
<h3>Tastenkürzel</h3>
<table>
<tr><td class="key">Leertaste</td><td class="what">Wiedergabe / Pause</td></tr>
<tr><td class="key">Pos1 / Ende</td><td class="what">Zum Anfang / zum Ende</td></tr>
<tr><td class="key">L</td><td class="what">Wiederholung</td></tr>
<tr><td class="key">1 2 3 4</td><td class="what">Wiedergabegeschwindigkeit: 1×, ¾×, ½×, ¼×</td></tr>
<tr><td class="key">Z</td><td class="what">Auf Auswahl zoomen</td></tr>
<tr><td class="key">Umschalt+I / Umschalt+O</td><td class="what">Zum In- / Out-Punkt</td></tr>
<tr><td class="key">Strg + Mausrad</td><td class="what">Zoom um die Maus herum</td></tr>
<tr><td class="key">Strg+N / Strg+O / Strg+S / Strg+W</td><td class="what">Neues Projekt / Öffnen / Speichern / Schließen</td></tr>
<tr><td class="key">Strg+Z / Strg+Y</td><td class="what">Rückgängig / Wiederherstellen</td></tr>
<tr><td class="key">F1</td><td class="what">Diese Anleitung</td></tr>
</table>
"""),
]
