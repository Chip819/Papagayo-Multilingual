TITLE = "Handleiding van Papagayo"
INTRO = ("Papagayo synchroniseert de lippen van een personage met een opgenomen stem: u geeft het een geluid en de gesproken "
         "tekst, het splitst de tekst op in <i>monden</i> (fonemen) en zet ze op de tijdlijn. Daarna past u de timing aan "
         "met de muis en exporteert u het resultaat naar uw animatieprogramma of naar xLights. Deze handleiding toont alle "
         "functies, in de volgorde waarin u ze gebruikt.")

CHAPTERS = [
("venster", "1. Het venster van Papagayo", """
{img:main_numbered|Het hoofdvenster met een geopend project}
<ol>
<li><b>De menu's</b>: [[File]], [[Edit]], [[View]], [[Playback]], [[Help]].</li>
<li><b>De werkbalk</b>: bestand, afspelen, zoom en selectie (zie hoofdstuk 7).</li>
<li><b>De tijdlijn</b>: de golfvorm, de liniaal in beelden, de <span style="color:#5a9a2a">zinnen in groen</span>,
de <span style="color:#c77a20">woorden in oranje</span> en de <span style="color:#b0507a">monden in roze</span>.</li>
<li><b>De mond</b> voor het beeld onder de cursor.</li>
<li><b>De mondenset</b> voor de voorvertoning.</li>
<li><b>De naam van de stem</b>.</li>
<li><b>Het overzicht van het hele nummer</b>, met de rode cursor en de selectie.</li>
<li><b>De gesproken tekst</b> van de stem.</li>
<li><b>De opsplitsingstaal</b> van de stem en de knop [[Breakdown]].</li>
<li><b>Exporteren</b>: het formaat en de knop [[Export...]].</li>
<li><b>De lijst met stemmen</b> van het project.</li>
<li><b>De beelden per seconde</b> (FPS) van het project.</li>
</ol>
"""),

("openen", "2. Een geluid of een project openen", """
<p>Gebruik [[File]] → [[Open]] (Ctrl+O) of sleep gewoon een bestand naar het venster. Papagayo leest <b>WAV</b>-,
<b>AIFF</b>- en <b>MP3</b>-geluiden en zijn eigen <b>.pgo</b>-projecten.</p>
<p>Als u een <b>nummer</b> opent (geen .pgo-project), vraagt Papagayo eerst het aantal <b>beelden per seconde</b> van het nieuwe project, met de gebruikelijke keuzes: 20 of 40 voor xLights (interval van 50 ms of 25 ms), 24 voor film, 25 of 30 voor video… De laatste keuze wordt voorgesteld. Daarna biedt het aan <b>het project meteen op te slaan</b>, naast het nummer en met dezelfde naam. <b>Annuleren</b> bij de eerste vraag opent niets.</p>
<p>Om een nieuw project te beginnen, kiest u [[File]] → [[New Project...]] (Ctrl+N) en daarna het nummer: de vragen hierboven volgen. Na het opslaan biedt Papagayo aan een <b>songtekstbestand</b> te openen (.txt, één zin per regel): de tekst gaat meteen naar de stem.</p>
{img:new_fps|De vraag naar de beelden per seconde voor een nieuw project}
{img:menu_file|Het menu Bestand en de recente projecten}
<ul>
<li>[[Open Recent]]: de laatste 10 projecten. Een project dat niet gevonden wordt, is grijs; [[Clear List]] maakt de lijst leeg.</li>
<li>[[Open Project Folder]]: opent de map van het project in Verkenner, met het .pgo-bestand geselecteerd.
Dezelfde knop staat rechts van [[Save]] in de werkbalk.</li>
<li>[[Close]] (Ctrl+W): sluit het project (Papagayo biedt aan de wijzigingen op te slaan).</li>
</ul>
<h3>Een verplaatst of hernoemd geluid</h3>
<p>Als het geluid van een project niet meer op zijn plaats staat, zoekt Papagayo het naast het project, in de submappen
en in de map erboven. Vindt het het, dan stelt het voor het te gebruiken; anders kunt u het kiezen met [[Locate...]].
Sla daarna het project op om de nieuwe plaats te bewaren.</p>
{img:relink|Het geluid is ergens anders gevonden}
<p class="tip">Elk nummer opent opnieuw met dezelfde zoom en op dezelfde plek als bij het laatste sluiten.
De eerste keer wordt de hele golfvorm getoond.</p>
"""),

("tekst", "3. De tekst en de opsplitsing", """
<p>Typ wat de stem zegt in [[Spoken text:]]. <b>Elke regel wordt een zin</b> (in groen). Papagayo splitst meteen elk
woord op in monden, in de taal die onder de tekst gekozen is.</p>
{img:bottom_row|De opsplitsingstaal, de knop Opsplitsen en exporteren}
{img:voice_languages|De opsplitsingstalen}
<ul>
<li><b>English</b>: met een uitspraakwoordenboek van meer dan 100.000 woorden.</li>
<li><b>Français</b>: met leesregels, inclusief de <b>liaisons</b> („les‿amis” voegt een z toe aan „les”).</li>
<li><b>Español</b> en <b>Italiano</b>: met leesregels (deze talen worden gelezen zoals ze geschreven worden).</li>
</ul>
<p>Een wijziging van de tekst verschuift niets wat al getimed is: alleen de gewijzigde zinnen worden opnieuw gedaan.
De knop [[Breakdown]] berekent de hele stem opnieuw (met de hand aangepaste timing gaat dan verloren).</p>
{img:waveform|Zinnen, woorden en monden op de tijdlijn}
"""),

("timing", "4. De timing aanpassen", """
<h3>De automatische synchronisatie</h3>
<p>De knop [[Synchronize With the Sound...]] (naast [[Breakdown]], ook in het menu [[Edit]]) luistert naar het nummer en zet de zinnen, woorden en monden vanzelf waar ze te horen zijn. Hij werkt in het Engels, Frans, Spaans en Italiaans, volgens de taal van de stem (linksonder).</p>
<ul>
<li>Vóór de start waarschuwt Papagayo dat de timing die al gedaan is, wordt vervangen (de vraag kan worden uitgezet: [[Ask Before Synchronizing]], menu [[Edit]]).</li>
<li>De eerste keer voor een taal biedt Papagayo aan het spraakherkenningsmodel ervan te downloaden (ongeveer 40 MB, maar één keer). Zonder internet downloadt u het elders en kiest u [[I Already Have the .zip File...]].</li>
<li>Met een In/Out-selectie worden alleen de zinnen van de selectie gesynchroniseerd.</li>
<li>De woorden die Papagayo niet herkende, staan tussen hun buren en zijn <b>rood omlijnd</b>: controleer ze en verplaats ze indien nodig (het rood verdwijnt zodra u ze verplaatst).</li>
<li>Ctrl+Z maakt de hele synchronisatie ongedaan.</li>
<li>Met muziek is het resultaat minder nauwkeurig: een spoor met alleen de stem geeft de beste resultaten. Vink in de waarschuwing [[Isolate the voice first (song with music; takes a while the first time)]] aan (of [[Isolate the Voice Before Synchronizing]], menu [[Edit]]): Papagayo haalt eerst de muziek weg, met het gratis stemisolatiemodel van Ultimate Vocal Remover (64 MB, één keer gedownload). Op een grafische kaart (DirectX 12: NVIDIA, AMD, Intel) duurt dat enkele seconden tot een paar minuten, met alleen de processor enkele minuten; het venster toont waar er gerekend wordt en de resterende tijd; daarna wordt de stem naast het nummer bewaard (<i>nummer (stem).wav</i>) en gaan de volgende keren meteen. Het project houdt het echte nummer.</li>
</ul>
{img:autosync_warning|De waarschuwing vóór het synchroniseren}
{img:autosync_model|De eerste keer: het model van de taal}
{img:autosync_result|Het resultaat}
{img:autosync_waveform|De niet herkende woorden, rood omlijnd}
<h3>Met de hand aanpassen</h3>
<p>Sleep zinnen, woorden en monden met de muis om ze precies op het geluid te zetten.
Als de muis boven een zin of een woord is, <b>wordt het deel dat een klik zou pakken donkerder</b>:</p>
{img:hover_start|Het begin: uitrekken}
{img:hover_middle|Het midden: alles verplaatsen}
{img:hover_end|Het einde: uitrekken}
<ul>
<li>Een <b>zin</b> verplaatsen verplaatst ook zijn woorden en monden; een zin uitrekken verdeelt ze opnieuw.</li>
<li>Een <b>woord</b> verplaatsen verplaatst zijn monden; een <b>mond</b> verplaatst alleen zichzelf.</li>
<li>Bij de rand van het venster schuift de golfvorm vanzelf mee tijdens het slepen.</li>
<li>De <b>bovenste helft van een woord</b> verplaatst het altijd in zijn geheel, ook een kort woord; de onderste helft rekt de randen uit.</li>
<li>Zolang een zin vastgehouden wordt, lopen twee dunne <b>donkergroene lijnen</b> van de uiteinden omlaag tot onderaan de golfvorm (boven de monden), om hem op het geluid uit te lijnen.</li>
<li>Tijdens het slepen <b>blijft de cursor op zijn plaats</b>, zonder geluid: zet hem eerst op de juiste plek en breng het woord er dan tegenaan.</li>
<li>Staan de In- en Out-punten precies op de randen van de woorden, dan <b>neemt het uitrekken</b> van het eerste of laatste woord <b>de selectie mee</b>.</li>
<li><b>Dubbelklik</b> op een zin, woord of mond: Papagayo speelt het af en zet de cursor daarna terug op het begin.</li>
</ul>
<p>Na het verplaatsen van een zin vraagt Papagayo of u akkoord gaat; <b>Nee</b> zet alles terug.
Deze vraag kan worden uitgezet (vakje onderaan) en weer aangezet met [[Edit]] → [[Ask Before Moving a Phrase]].</p>
<h3>Sloten</h3>
<p>Gesynchroniseerd of met de hand geplaatst, een zin kan vergrendeld worden: rechtsklik erop → [[Lock This Phrase]] (of [[Edit]] → [[Lock the Phrases of the Selection]], Ctrl+L, voor de In/Out-selectie; [[Unlock the Phrases of the Selection]], Ctrl+Shift+L, haalt ze weg): aan het einde van de zin verschijnt een slot en niets erin kan nog bewegen. Zolang een zin vergrendeld is, is synchroniseren niet mogelijk: [[Unlock All Phrases]] verwijdert de sloten, en [[Breakdown]] ook. De sloten worden met het project opgeslagen.</p>
{img:question_phrase|De vraag na het verplaatsen van een zin}
"""),

("woord", "5. Een woord verbeteren", """
<p>Klik met de <b>rechtermuisknop op een woord</b> (in oranje) op de tijdlijn:</p>
{img:word_dialog|Het woordvenster}
<ul>
<li>Verbeter de spelling in [[Word:]]: de monden worden opnieuw berekend terwijl u typt. Het woord verandert ook in de
groene zin en in de gesproken tekst, <b>zonder iets te verschuiven</b>.</li>
<li>Pas de monden aan met de knoppen (AI, O, E, U, L, WQ, MBP, FV, etc, rest) of in het veld. Een knop zet zijn mond op de plek van de cursor (of in plaats van de geselecteerde mond).</li>
<li>Vink <b>Onthouden…</b> aan om deze uitspraak in uw persoonlijke woordenboek op te slaan: ze wordt dan voor dit woord
gebruikt in al uw projecten.</li>
</ul>
"""),

("woordenboek", "6. Het persoonlijke woordenboek", """
<p>[[Edit]] → [[Personal Dictionary...]] toont uw eigen uitspraken. Ze gaan voor de automatische opsplitsing, in elk
project, voor de aangegeven taal.</p>
{img:dictionary|Het persoonlijke woordenboek}
<p>Voeg woorden toe, wijzig of verwijder ze en klik op OK. Het vakje onderaan past de wijzigingen meteen toe op het geopende project.</p>
<p>Dezelfde <b>mondknoppen</b> als in het woordvenster staan onder de lijst: een klik zet de mond in het vak [[Mouths]] van het gekozen woord, op de plek van de cursor. Als u een nieuw woord typt, worden de monden voorgesteld, klaar om aan te passen.</p>
"""),

("luisteren", "7. Luisteren", """
{img:toolbar_groups|De werkbalk}
<p><b>A</b>: openen, opslaan, projectmap openen. <b>B</b>: afspelen. <b>C</b>: zoomen.
<b>D</b>: de selectie (hoofdstuk 8).</p>
<table>
<tr><td class="key">[[Go to Start]]</td><td class="what">De cursor naar het begin (Home-toets).</td></tr>
<tr><td class="key">[[Play]]</td><td class="what">Speelt af vanaf het In-punt (of het begin) tot het Out-punt (of het einde).</td></tr>
<tr><td class="key">[[Pause]]</td><td class="what">Pauzeert; de knop blijft ingedrukt. Nog een klik gaat verder op dezelfde plek.</td></tr>
<tr><td class="key">[[Stop]]</td><td class="what">Stopt het afspelen.</td></tr>
<tr><td class="key">[[Go to End]]</td><td class="what">De cursor naar het einde (End-toets).</td></tr>
<tr><td class="key">[[Loop Selection]]</td><td class="what">Speelt de selectie steeds opnieuw (toets L); het pictogram wordt groen.</td></tr>
<tr><td class="key">1× ▾</td><td class="what">De snelheid: 1, ¾, ½ of ¼ (het vertraagde geluid houdt zijn toonhoogte).</td></tr>
</table>
<p><b>Een klik in de golfvorm</b> (buiten de zinnen, woorden en monden) zet de cursor daar, en [[Play]] begint vanaf daar. <b>Klik en sleep</b> om het geluid onder de muis te horen; bij het loslaten gaat de cursor terug naar de plek van de klik.</p>
<p>De <b>spatiebalk</b> werkt als [[Pause]]: hij pauzeert, en opnieuw ingedrukt gaat het verder waar de cursor stopte (of vanaf de aangeklikte plek; na [[Stop]] vanaf het In-punt).
Dezelfde opdrachten staan in het menu [[Playback]].</p>
{img:menu_playback|Het menu Afspelen en de sneltoetsen}
"""),

("selectie", "8. De In/Out-selectie", """
<p>De <b>liniaal</b> boven aan de tijdlijn kiest het deel waaraan u werkt:</p>
<ul>
<li><b>Sleep</b> in de liniaal om te selecteren (in blauw); een <b>klik</b> zet het In-punt,
<b>Shift+klik</b> het Out-punt.</li>
<li>Een tweede <b>klik</b>, rechts van het In-punt, zet daar het Out-punt. Staan In en Out eenmaal, dan veranderen andere klikken in de liniaal niets meer (rechtsklik → [[Clear Selection]] om opnieuw te beginnen).</li>
<li>Een <b>dubbelklik</b> in de selectie (in de liniaal, of in de golfvorm tussen de vakjes) zoomt erop in.</li>
<li>De getallen van de liniaal zijn <b>beeldnummers</b> (vanaf 1). [[View]] → [[Ruler in Minutes:Seconds]] toont in plaats daarvan tijden (waar elk beeld begint).</li>
<li>Sleep de kleine blauwe vlaggetjes om In en Out aan te passen.</li>
<li>Het afspelen blijft dan binnen de selectie (en herhaalt als herhalen aan staat).</li>
</ul>
{img:ruler_selection|Een selectie in de liniaal}
<p><b>Rechtsklik in de liniaal</b>: punten plaatsen of verwijderen, de selectie wissen.</p>
{img:menu_ruler|Het menu van de liniaal}
<p>De knoppen <b>D</b> van de werkbalk: [[Go to In Point]] (Shift+I), [[Zoom to Selection]] (Z) en
[[Go to Out Point]] (Shift+O). Een <b>rechtsklik op [[Zoom to Selection]]</b> biedt ook aan de selectie te wissen.
Al deze acties kunnen ongedaan worden gemaakt met Ctrl+Z.</p>
{img:menu_zoomsel|Rechtsklik op de knop Zoomen op selectie}
"""),

("zoom", "9. Zoomen en verplaatsen", """
<ul>
<li>De knoppen <b>C</b>: [[Zoom In]], [[Zoom Out]], [[Normal Zoom]] en [[Whole Waveform]] (het hele nummer in het venster).</li>
<li><b>Ctrl + muiswiel</b> op de golfvorm: zoomen rond de muis.</li>
<li>[[Zoom to Selection]] (Z): de selectie vult het venster.</li>
</ul>
<p><b>Het overzicht van het hele nummer</b>, rechts van de naam van de stem, toont de hele golfvorm met een schaal in
seconden, de rode cursor, de selectie en een blauw kader: het deel dat zichtbaar is in het grote venster.
<b>Sleep dit kader</b> om door het nummer te bewegen.</p>
{img:overview|Het overzicht en het kader van het zichtbare deel}
"""),

("stemmen", "10. Meerdere stemmen", """
<p>Een project kan meerdere stemmen bevatten (bijvoorbeeld een dialoog tussen twee personages).
Elke stem heeft een eigen naam, tekst, opsplitsingstaal en timing.</p>
{img:voices|De lijst met stemmen}
<p>[[New]] voegt een stem toe (Papagayo vraagt dan om de tekst: [[Open a lyrics file (.txt)...]], [[Copy the text of the voice:]] een andere stem die al tekst heeft, met haar taal, of [[Leave it empty (type it later)]]), [[Delete]] verwijdert de geselecteerde. Klik op een stem om ze te tonen. [[Clone]] maakt een kopie van de geselecteerde stem (tekst, zinnen, woorden, monden en hun posities), direct erna; [[Delete]] vraagt om bevestiging voordat een stem verdwijnt.</p>
"""),

("exporteren", "11. Beelden per seconde en exporteren", """
<p>Het veld <b>FPS</b> (rechtsboven) geeft het aantal beelden per seconde. Als u het wijzigt, biedt Papagayo aan
<b>de timing om te rekenen</b> (alles blijft op hetzelfde moment in het geluid, aanbevolen) of de beeldnummers te behouden.</p>
{img:fps_question|De beelden per seconde wijzigen}
<p>Om te exporteren kiest u het formaat onder de tekst en daarna [[Export...]]. <b>xLights</b> leest het .pgo-bestand zelf rechtstreeks.</p>
<p class="tip">Voor xLights: kies <b>20 FPS</b> voor een sequentie van 50 ms, of <b>40 FPS</b> voor een sequentie van 25 ms.
De monden vallen dan precies op de vakjes van de sequentie.</p>
"""),

("ongedaan", "12. Ongedaan maken, opslaan, taal en sneltoetsen", """
<p>Alles kan ongedaan worden gemaakt met [[Edit]] → [[Undo]] (Ctrl+Z) en opnieuw gedaan met Ctrl+Y: tekst, timing,
woorden, In/Out-punten, beelden per seconde. Het menu toont wat ongedaan wordt gemaakt.</p>
{img:menu_edit|Het menu Bewerken}
<p>[[Save]] (Ctrl+S) slaat het project op; een sterretje * in de venstertitel geeft niet-opgeslagen wijzigingen aan.</p>
<p>[[File]] → [[Auto-Save Every 5 Minutes]] (standaard aan): elke 5 minuten wordt een project met niet-opgeslagen wijzigingen vanzelf opgeslagen; een kort bericht in de statusbalk onderaan het venster meldt dit. Een nieuw project dat nog nooit is opgeslagen, blijft ongemoeid: sla het eerst één keer op met [[Save]].</p>
<h3>De taal van de interface</h3>
<p>[[View]] → [[Interface Language]]: automatisch (de taal van Windows) of een van de 8 talen.
De wijziging werkt meteen. Als de muis boven een taal is, verschijnt de naam in de huidige taal.
Deze handleiding volgt de taal van de interface.</p>
{img:menu_view|De taal van de interface}
<h3>Sneltoetsen</h3>
<table>
<tr><td class="key">Spatiebalk</td><td class="what">Afspelen / pauzeren</td></tr>
<tr><td class="key">Home / End</td><td class="what">Naar het begin / het einde</td></tr>
<tr><td class="key">L</td><td class="what">Herhalen</td></tr>
<tr><td class="key">1 2 3 4</td><td class="what">Afspeelsnelheid: 1×, ¾×, ½×, ¼×</td></tr>
<tr><td class="key">Z</td><td class="what">Zoomen op de selectie</td></tr>
<tr><td class="key">Shift+I / Shift+O</td><td class="what">Naar het In- / Out-punt</td></tr>
<tr><td class="key">Ctrl + muiswiel</td><td class="what">Zoomen rond de muis</td></tr>
<tr><td class="key">Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W</td><td class="what">Nieuw project / Openen / Opslaan / Sluiten</td></tr>
<tr><td class="key">Ctrl+Z / Ctrl+Y</td><td class="what">Ongedaan maken / Opnieuw</td></tr>
<tr><td class="key">F1</td><td class="what">Deze handleiding</td></tr>
</table>
"""),
]
