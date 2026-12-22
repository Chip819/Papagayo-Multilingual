from gen import *

STRINGS = dict(
    language="Nederlands", guide="Gebruikershandleiding", contents="Inhoud", practical="Praktische gids",
    cover_title="Gebruikers&shy;handleiding",
    cover_sub="Lipsynchronisatie met de stem en export van de animaties",
    cover_text="Van het audiobestand en de tekst tot de precieze plaatsing van de mondvormen (visemen) op de tijdlijn.",
    toc_sub="Klik op een hoofdstuk om ernaartoe te gaan.",
    toc=[("01", "Het venster van Papagayo"), ("02", "Een geluid of project openen"), ("03", "De tekst en de opsplitsing"),
         ("04", "De synchronisatie bijstellen"), ("05", "Een woord verbeteren"), ("06", "Het persoonlijke woordenboek"),
         ("07", "Luisteren"), ("08", "De In / Out-selectie"), ("09", "Zoomen en verschuiven"),
         ("10", "Meerdere stemmen"), ("11", "Beelden per seconde en export"),
         ("12", "Ongedaan maken, opslaan, taal en sneltoetsen"),
         ("13", 'Uw eigen monden')],
    quick_title="Uw eerste project in 5 stappen",
    quick=[("Geluid openen", "Ctrl+O"), ("Tekst invoeren", "Eén zin per regel"),
           ("Taal kiezen", "Fonetische opsplitsing"), ("Synchroniseren", "Woorden controleren"),
           ("Exporteren", "Formaat onder de tekst")],
    quick_after="Controleer na de automatische synchronisatie de niet-herkende woorden en stel ze zo nodig met de hand bij.",
)

PAGES = [
("01", "Het venster van Papagayo", "De belangrijkste onderdelen van de interface met een open project.", [
    Fig("main_numbered", "Hoofdvenster met de onderdelen 1 tot 12."),
    Legend(("Menu’s", "[[File]], [[Edit]], [[View]], [[Playback]], [[Help]]."),
           ("Werkbalk", "Bestand, afspelen, zoomen en selectie."),
           ("Tijdlijn", "Golfvorm, liniaal in beelden, zinnen (groen), woorden (oranje), monden (roze)."),
           ("Mondvorm", "Die van het beeld waar de cursor staat."),
           ("Mondenset", "Gebruikt voor het voorbeeld."),
           ("Naam van de stem", "Naam van de actieve stem."),
           ("Overzicht van het nummer", "Golfvorm, rode cursor en selectie."),
           ("Gesproken tekst", "Tekst van de actieve stem."),
           ("Fonetische opsplitsing", "Taal van de opsplitsing en de knop ‘[[Breakdown]]’."),
           ("Export", "Formaat en de knop ‘[[Export...]]’."),
           ("Stemmenlijst", "Alle stemmen van het project."),
           ("Beelden per seconde", "Beeldsnelheid van het project (FPS).")),
    P('<b>Sleep de balken</b> tussen de golfvorm en de vakken eronder, en tussen de vakken, om hun grootte te wijzigen. De indeling wordt onthouden; <b>[[View]] → [[Reset the Layout]]</b> zet haar terug. De mond kan in een eigen venster zweven: de knop rechtsboven, of sleep de titel; breng hem terug naar zijn plaats (die wordt blauw) of dubbelklik op de titel.'),
]),
("02", "Een geluid of project openen", "Begin met een audiobestand of een opgeslagen project.", [
    P("Gebruik <b>[[File]] → [[Open]]</b> (Ctrl+O) of sleep een bestand naar het venster. Papagayo leest de "
      "audiobestanden <b>WAV, AIFF en MP3</b> en zijn eigen <b>.pgo</b>-projecten. Bij het openen van een nummer "
      "(en niet van een .pgo) vraagt het ook de beeldsnelheid en biedt het aan het nieuwe project op te slaan."),
    H3("Een nieuw project maken"),
    Side([Steps("Kies <b>[[File]] → [[New Project...]]</b> (Ctrl+N) en daarna het nummer.",
                "Geef het <b>aantal beelden per seconde</b> op. Uw laatste keuze wordt voorgesteld.",
                "Sla het project op. Papagayo stelt voor het naast het nummer te zetten, met dezelfde naam.",
                "Open als u wilt een <b>songtekstbestand</b> (.txt, één zin per regel). "
                "De tekst gaat meteen naar de stem.")],
         Fig("new_fps", "Dialoogvenster: beelden per seconde."), 54),
    Tip("Tip: de beeldsnelheid kiezen",
        "Voor xLights komt <b>20 FPS</b> overeen met een timing van 50 ms en <b>40 FPS</b> met 25 ms. "
        "Kies voor film 24 FPS; voor video 25 of 30 FPS."),
    Warn("Annuleren", "Als u bij het openen van een nummer in het eerste dialoogvenster op <b>Annuleren</b> klikt, wordt er niets geopend."),
]),
("02", "De projectbestanden beheren", "Recente projecten en een verplaatst audiobestand terugvinden.", [
    Fig("menu_file", "Het menu ‘[[File]]’ en de recente projecten."),
    Bullets("<b>[[Open Recent]]</b>: de laatste 10 projecten. Een project dat niet te vinden is, staat in het grijs; "
            "‘[[Clear List]]’ maakt de lijst leeg.",
            "<b>[[Open Project Folder]]</b>: opent Verkenner met het .pgo-bestand geselecteerd. Dezelfde knop staat "
            "rechts van ‘[[Save]]’ in de werkbalk.",
            "<b>[[Close]] (Ctrl+W)</b>: sluit het project. Zijn er wijzigingen, dan biedt Papagayo aan ze op te slaan.",
            '<b>Bij het starten</b> biedt Papagayo aan het laatst opgeslagen project te openen. Uitzetten: ‘Niet meer vragen’, of <b>[[File]] → [[Offer the Last Project at Startup]]</b>.'),
    H3("Een verplaatst of hernoemd audiobestand"),
    P("Staat het audiobestand niet meer op zijn plaats, dan zoekt Papagayo het naast het project, in de submappen en "
      "in de bovenliggende map. Vindt het het, dan stelt het voor het te gebruiken; anders kiest u het zelf. Sla het "
      "project op om de nieuwe locatie te bewaren."),
    Fig("relink", "Het audiobestand is in een andere map gevonden."),
    Tip("De zoom wordt onthouden", "Elk nummer opent weer met dezelfde zoom en op dezelfde plek als bij het laatste "
        "sluiten. De eerste keer wordt de hele golfvorm getoond."),
]),
("03", "De tekst en de opsplitsing", "De tekst voorbereiden en de reeks mondvormen bepalen.", [
    Steps("Typ wat het personage zegt in <b>[[Spoken text:]]</b>. Elke regel wordt een zin (in het groen).",
          "Kies de taal van de opsplitsing onder de tekst. Papagayo splitst de woorden meteen op in mondvormen "
          "volgens die taal."),
    Fig("bottom_row", "Taal van de opsplitsing, knop ‘[[Breakdown]]’ en export."),
    H3("De talen van de opsplitsing"),
    Side([Defs(("English", "Uitspraakwoordenboek met meer dan 100 000 woorden."),
               ("Français", "Leesregels met verbindingen (liaisons): ‘les‿amis’ voegt de klank [z] toe."),
               ("Español en Italiano", "Leesregels (deze talen lees je zoals je ze schrijft)."))],
         Fig("voice_languages", "Lijst van talen."), 78),
    Fig("waveform", "Zinnen, woorden en mondvormen op de tijdlijn."),
    Warn("De tekst wijzigen", "De tekst wijzigen verschuift niets wat al geplaatst is: alleen de gewijzigde zinnen "
         "worden opnieuw berekend. De knop <b>[[Breakdown]]</b> berekent de hele stem opnieuw; het handwerk gaat dan verloren."),
]),
("04", "Automatische synchronisatie", "Papagayo analyseert het geluid om de zinnen, woorden en mondvormen op het juiste moment te zetten.", [
    P("Klik op <b>[[Synchronize With the Sound...]]</b> (naast ‘[[Breakdown]]’ of in het menu ‘[[Edit]]’). Engels, "
      "Frans, Spaans en Italiaans worden ondersteund, volgens de taal van de actieve stem."),
    Bullets("Vooraf waarschuwt Papagayo dat de bestaande synchronisatie vervangen wordt. Zet deze waarschuwing uit "
            "via <b>[[Edit]] → [[Ask Before Synchronizing]]</b>.",
            "Bij het eerste gebruik van een taal wordt een spraakherkenningsmodel aangeboden om te downloaden "
            "(ongeveer 40 MB, maar één keer). Zonder internet downloadt u het elders en kiest u <b>[[I Already Have the .zip File...]]</b>.",
            "Met een In/Out-selectie worden alleen de zinnen van de selectie gesynchroniseerd.",
            "Niet-herkende woorden worden tussen hun buren gezet en rood omcirkeld. Controleer ze en verplaats ze zo "
            "nodig; het rood verdwijnt zodra ze verplaatst zijn. <b>Ctrl+Z</b> maakt de hele synchronisatie ongedaan."),
    Figs(("autosync_warning", "Waarschuwing vóór het synchroniseren.", 56),
         ("autosync_result", "Resultaat van de automatische synchronisatie.", 44)),
    Fig("autosync_waveform", "Niet-herkende woorden, rood omcirkeld."),
    H3("De stem van een nummer isoleren"),
    P("Gebruik voor betere resultaten een spoor met alleen de stem. Vink <b>Eerst de stem isoleren</b> aan in de "
      "waarschuwing, of <b>[[Isolate the Voice Before Synchronizing]]</b> in ‘[[Edit]]’. Papagayo haalt de muziek "
      "weg met het gratis model van Ultimate Vocal Remover (64 MB, één keer gedownload)."),
    P("Op een DirectX 12-videokaart (NVIDIA, AMD, Intel) duurt dat van enkele seconden tot een of twee minuten; met "
      "alleen de processor enkele minuten. Het venster toont het gebruikte apparaat en de resterende tijd. De stem "
      "wordt naast het nummer bewaard (nummer (stem).wav), zodat het isoleren niet herhaald wordt. Het project houdt "
      "het originele nummer."),
]),
("04", "De synchronisatie met de hand bijstellen", "Sleep de zinnen, woorden en mondvormen om ze precies op het geluid te zetten.", [
    P("Als de muis boven een zin of woord staat, wordt het deel dat een klik zou pakken donkerder."),
    Hover(("hover_start", "Begin", "Sleep de linkerrand om het begin bij te stellen."),
          ("hover_middle", "Midden", "Sleep het midden om het hele element te verplaatsen."),
          ("hover_end", "Einde", "Sleep de rechterrand om het einde bij te stellen.")),
    H3("Regels voor verplaatsen"),
    Bullets("Een zin verplaatsen verplaatst ook zijn woorden en mondvormen; hem uitrekken verdeelt ze opnieuw. "
            "Een woord verplaatsen neemt zijn monden mee; een mond beweegt op zichzelf.",
            "Bij de rand van het venster schuift de golfvorm vanzelf mee tijdens het slepen.",
            "Een woord dat in het midden wordt vastgepakt, verplaatst in zijn geheel; bij een rand vastgepakt, rekt die rand uit. Een woord van maar twee beelden heeft geen midden: de bovenste helft verplaatst het, de onderste helft rekt de randen uit.",
            "Zolang een zin vastgehouden wordt, lopen twee dunne donkergroene lijnen van de uiteinden naar de onderkant "
            "van de golfvorm, om hem op het geluid uit te lijnen.",
            "Tijdens het slepen blijft de cursor stil op zijn plaats: zet hem eerst op de juiste plek en breng het "
            "woord er dan tegenaan.",
            "Vallen In en Out samen met de randen van de woorden, dan wijzigt het uitrekken van het eerste of laatste "
            "woord ook de selectie.",
            "Een dubbelklik op een zin, woord of mond speelt dat stuk af en zet de cursor daarna terug op het begin ervan."),
    P('<b>Ctrl</b> bij het verkorten van een zin aan een rand: staat het randwoord op zijn minimum, dan duwt het de volgende woorden (eerst sluiten de stiltes, dan krimpen de woorden), tot het minimum van de zin; geduwde woorden krijgen een rood kader. <b>[[View]] → [[Magnet]]</b> (toets <b>M</b>): uitgerekte of verplaatste randen klikken vast aan In, Out en de afspeelcursor, en de punten In en Out aan de randen van de zinnen; houd <b>Alt</b> ingedrukt om zonder magneet te slepen.'),
]),
("04", "Zinnen vergrendelen", "Wijzigingen bevestigen en de afgeronde synchronisatie beschermen.", [
    P("Na het verplaatsen van een zin vraagt Papagayo om bevestiging. <b>Nee</b> zet alles terug. Zet de vraag uit "
      "met het vakje onderaan, of weer aan via <b>[[Edit]] → [[Ask Before Moving a Phrase]]</b>."),
    Fig("question_phrase", "Bevestiging na het verplaatsen of vergroten of verkleinen van een zin."),
    Bullets("Rechtsklik op een gesynchroniseerde of met de hand geplaatste zin → <b>[[Lock This Phrase]]</b>. Voor In/Out: "
            "<b>[[Lock the Phrases of the Selection]]</b> (Ctrl+L).",
            "<b>[[Unlock the Phrases of the Selection]]</b> (Ctrl+Shift+L) heft de vergrendeling op. Een hangslot aan het "
            "einde van een zin geeft aan dat de elementen niet meer bewegen. De hangsloten worden met het project opgeslagen. Een vergrendelde zin is rood en wordt weer groen na het ontgrendelen."),
    Warn("Let op", "Zolang er een zin vergrendeld is, kan er niet gesynchroniseerd worden. <b>[[Unlock All Phrases]]</b> "
         "of <b>[[Breakdown]]</b> verwijdert de hangsloten."),
    Sub("05", "Een woord verbeteren"),
    P("Klik met de rechtermuisknop op een woord (in het oranje) in de tijdlijn."),
    Fig("word_dialog", "Venster om het woord en zijn mondvormen te verbeteren."),
    Bullets("Verbeter de spelling in <b>[[Word:]]</b>: de monden worden tijdens het typen opnieuw berekend. Het woord "
            "verandert ook in de groene zin en de gesproken tekst, zonder iets te verschuiven.",
            "Wijzig de monden met de knoppen (AI, O, E, U, L, WQ, MBP, FV, etc, rest) of in het veld. Een knop voegt zijn "
            "mond in bij de cursor, of vervangt de geselecteerde mond.",
            "Vink <b>Onthouden…</b> aan om deze uitspraak in uw persoonlijke woordenboek te bewaren en voor dit woord "
            "in alle projecten te gebruiken."),
]),
("06", "Het persoonlijke woordenboek", "Uw eigen uitspraken in al uw projecten opnieuw gebruiken.", [
    P("<b>[[Edit]] → [[Personal Dictionary...]]</b> toont uw eigen uitspraken. Ze gaan in elk project vóór de "
      "automatische opsplitsing, voor de opgegeven taal."),
    Fig("dictionary", "Persoonlijk woordenboek: taal, woord, mondvormen en bewerkknoppen."),
    Steps("Voeg woorden toe, wijzig of verwijder ze en klik dan op <b>OK</b>.",
          "De knoppen onder de lijst voegen de bijbehorende mondvorm in het veld <b>[[Mouths]]</b> van het gekozen woord "
          "in, op de plaats van de cursor. Voor een nieuw woord worden de monden meteen voorgesteld; u kunt ze bijwerken."),
    Tip("Wijzigingen toepassen", "Het vakje onderaan het venster past de wijzigingen meteen toe op het open project."),
]),
("07", "Luisteren", "Het afspelen, de snelheid en de positie van de cursor regelen.", [
    Fig("toolbar_groups", "A — bestand; B — afspelen; C — zoomen; D — selectie (hoofdstuk 8)."),
    P("Groep A: openen, opslaan, projectmap openen. Groep B: afspeelknoppen."),
    Keys([("[[Go to Start]]", "Zet de cursor aan het begin (toets Home)."),
          ("[[Play]]", "Van het In-punt (of het begin) tot het Out-punt (of het einde)."),
          ("[[Pause]]", "Pauzeert; de knop blijft ingedrukt. Nog een klik gaat verder op dezelfde plek."),
          ("[[Stop]]", "Stopt het afspelen."),
          ("[[Go to End]]", "Zet de cursor aan het einde (toets End)."),
          ("[[Loop Selection]]", "Herhaalt de selectie (L); het pictogram wordt groen."),
          ("1× / ¾× / ½× / ¼×", "Afspeelsnelheid; het vertraagde geluid houdt zijn toonhoogte.")]),
    Side([P("<b>Een klik in de golfvorm</b> (buiten zinnen, woorden en monden) zet de cursor daar. Klik op "
            "‘[[Play]]’ om vanaf die plek te beginnen."),
          P("<b>Klik en sleep</b> om het geluid onder de muis te horen. Bij het loslaten gaat de cursor terug naar "
            "de plek van de klik."),
          P("<b>De spatiebalk</b> werkt als ‘[[Pause]]’: hij pauzeert en gaat daarna verder waar hij stopte of vanaf "
            "de klik. Na ‘[[Stop]]’ begint het afspelen weer bij het In-punt. Deze opdrachten staan ook in het menu "
            "‘[[Playback]]’.")],
         Fig("menu_playback", "Het menu ‘[[Playback]]’."), 60),
]),
("08", "De In / Out-selectie", "De liniaal boven de tijdlijn bepaalt het deel waaraan u werkt.", [
    Fig("ruler_selection", "Selectie op de liniaal, tussen het In- en Out-punt."),
    H3("De selectie maken en bijstellen"),
    Bullets("Sleep over de liniaal om een stuk te selecteren (in het blauw). Een klik zet het In-punt, Shift+klik het Out-punt.",
            "Een tweede klik rechts van het In-punt zet het Out-punt. Staan beide punten, dan veranderen andere klikken "
            "de selectie niet meer. Opnieuw beginnen: rechtsklik → <b>[[Clear Selection]]</b>.",
            "Een dubbelklik in de selectie (op de liniaal of in de golfvorm tussen de blokken) zoomt erop in.",
            "De liniaal toont de beeldnummers vanaf 1. <b>[[View]] → [[Ruler in Minutes:Seconds]]</b> toont in plaats "
            "daarvan het begin van elk beeld als tijd.",
            "Sleep de kleine blauwe vlaggetjes om In en Out bij te stellen. Het afspelen gebeurt in de selectie, "
            "herhaald als herhalen aan staat."),
    Figs(("menu_ruler", "Rechtsklik op de liniaal: punten zetten of verwijderen, of de selectie wissen."),
         ("menu_zoomsel", "Rechtsklik op ‘[[Zoom to Selection]]’: de selectie wissen.")),
    H3("De D-knoppen van de werkbalk"),
    Cards(("Shift+I / Shift+O", "Naar het In- / Out-punt."), ("Z", "[[Zoom to Selection]].")),
    Tip("Ongedaan maken", "Al deze acties kunnen ongedaan gemaakt worden met <b>Ctrl+Z</b>."),
]),
("09", "Zoomen en verschuiven", "De zoom regelen zonder uw plek op de tijdlijn kwijt te raken.", [
    Bullets("C-knoppen: <b>[[Zoom In]], [[Zoom Out]], [[Normal Zoom]], [[Whole Waveform]]</b> (het hele nummer in het venster).",
            "<b>Ctrl + muiswiel</b> boven de golfvorm: zoomen rond de muisaanwijzer.",
            '<b>Muiswiel</b> boven de golfvorm: de tijdlijn schuift naar rechts of links; de cursor blijft staan.',
            "<b>[[Zoom to Selection]] (Z)</b>: de selectie vult het venster."),
    Fig("overview", "Overzicht van het nummer en blauw kader van het zichtbare deel."),
    P("Rechts van de naam van de stem toont het overzicht de hele golfvorm, een schaal in seconden, de rode cursor, de "
      "selectie en het blauwe kader. Sleep het kader om door het nummer te gaan."),
    Sub("10", "Meerdere stemmen"),
    P("Een project kan meerdere stemmen bevatten, bijvoorbeeld een dialoog tussen twee personages. Elke stem heeft "
      "een eigen naam, tekst, taal van de opsplitsing en synchronisatie."),
    Side([P("<b>[[New]]</b> voegt een stem toe en vraagt de tekst: ‘[[Open a lyrics file (.txt)...]]’, ‘[[Copy the text "
            "of the voice:]]’ (van een andere stem, met haar taal) of ‘[[Leave it empty (type it later)]]’."),
          P("Klik op een stem om haar te tonen."),
          P("<b>[[Clone]]</b> kopieert de geselecteerde stem (tekst, zinnen, woorden, monden en posities) en zet de "
            "kopie er direct achter."),
          P("<b>[[Delete]]</b> verwijdert de geselecteerde stem, na bevestiging.")],
         Fig("voices", "Stemmenlijst en beheerknoppen."), 57),
]),
("11", "Beelden per seconde en export", "De beeldsnelheid instellen en de gegevens naar het animatieprogramma sturen.", [
    P("Het veld <b>FPS</b> (rechtsboven) geeft het aantal beelden per seconde. Als u het wijzigt, biedt Papagayo aan "
      "de synchronisatie om te rekenen (alles blijft op hetzelfde moment van het geluid, aanbevolen) of de "
      "beeldnummers te behouden."),
    Fig("fps_question", "Het aantal beelden per seconde wijzigen."),
    P("Kies om te exporteren het formaat onder de tekst en klik op <b>[[Export...]]</b>. xLights leest het .pgo-bestand "
      "zelf rechtstreeks."),
    Cards(("20 FPS", "xLights: timing van 50 ms."), ("40 FPS", "xLights: timing van 25 ms.")),
    P("Met deze instellingen vallen de mondvormen precies op de vakjes van de xLights-reeks."),
    Sub("12", "Ongedaan maken en opslaan"),
    Side([P("<b>[[Edit]] → [[Undo]] (Ctrl+Z)</b> en <b>Ctrl+Y</b>: de tekst, de synchronisatie, de woorden, de In/Out-punten "
            "en de beeldsnelheid ongedaan maken of opnieuw doen. Het menu zegt welke actie ongedaan gemaakt wordt."),
          P("<b>[[Save]] (Ctrl+S)</b> slaat het project op. Een sterretje (*) in de titel wijst op niet-opgeslagen wijzigingen."),
          P("<b>[[File]] → [[Auto-Save Every 5 Minutes]]</b> (standaard aan) slaat de wijzigingen elke 5 minuten op. "
            "Er verschijnt een bericht in de statusbalk onderaan het venster.")],
         Fig("menu_edit", "Het menu ‘[[Edit]]’."), 60),
    Warn("Eerste keer opslaan", "Automatisch opslaan geldt niet voor een nieuw project dat nog nooit is opgeslagen. "
         "Sla het een eerste keer op met <b>[[Save]]</b>."),
]),
("12", "Taal en sneltoetsen", "De interface aanpassen en snel bij de opdrachten komen.", [
    P("<b>[[View]] → [[Interface Language]]</b>: automatisch (de taal van Windows) of een van de acht talen. De wijziging "
      "werkt meteen. Staat de muis boven een taal, dan verschijnt de naam in de huidige taal. Deze handleiding volgt "
      "de taal van de interface."),
    P('<b>[[View]] → [[Theme]]</b>: [[Automatic (like Windows)]], [[Light]] of [[Dark]]. De wijziging werkt meteen en wordt onthouden.'),
    P('<b>[[Help]] → [[Check for Updates...]]</b>: Papagayo kijkt op GitHub of er een nieuwe versie is. Dat gebeurt ook vanzelf bij het starten, eens per dag, zonder iets te tonen als alles up-to-date is of er geen verbinding is; vink <b>[[Help]] → [[Check for Updates at Startup]]</b> uit om het te stoppen. Is er een nieuwere versie, dan opent <b>[[Download]]</b> haar pagina in de browser; <b>[[Skip This Version]]</b> biedt haar niet meer aan.'),
    Fig("menu_view", "Het menu om de taal van de interface te kiezen."),
    H3("Sneltoetsen"),
    Keys([("Spatie", "Afspelen / pauzeren"), ("Home / End", "Naar het begin / het einde"), ("L", "Herhalen"),
          ('← / → (Shift: 1 s)', 'Vorig / volgend beeld, met het geluid'), ("1 / 2 / 3 / 4", "Snelheid: 1×, ¾×, ½×, ¼×"), ("Z", "Inzoomen op de selectie"),
          ("Shift+I / Shift+O", "Naar het In- / Out-punt"), ("Ctrl + muiswiel", "Zoomen rond de muisaanwijzer"),
          ("Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W", "Nieuw project / openen / opslaan / sluiten"),
          ("Ctrl+Z / Ctrl+Y", "Ongedaan maken / opnieuw"), ("F1", "Deze handleiding")],
         head=("Toetsen", "Actie"), col=33),
]),
("13", 'Uw eigen monden', 'Uw eigen mondtekeningen tonen tijdens het synchroniseren.', [
    P('Kies boven in de stemmenlijst de mondenset die voor het beeld van de cursor getoond wordt. Naast de vier sets van Papagayo kunt u uw eigen sets toevoegen. De monden zijn alleen een <b>voorbeeld</b>: de export bevat de namen van de mondvormen, en het uiteindelijke uiterlijk komt van het animatieprogramma (in xLights het gezichtsmodel).'),
    Fig("mouth_shapes", 'De 10 mondvormen (hier de set ‘Preston Blair’).'),
    Steps('<b>[[View]] → [[Mouth Sets]] → [[Create a Mouth Set Template...]]</b>: een map met de 10 afbeeldingen van ‘[[Mouth 1]]’ en een uitleg.',
          'Vervang elke afbeelding door uw tekening <b>met dezelfde naam</b> (PNG of JPG, allemaal even groot, liefst vierkant).',
          'Geef de map de naam van uw set.',
          '<b>[[View]] → [[Mouth Sets]] → [[Add a Mouth Set...]]</b> en kies de map. De set verschijnt in de lijst en blijft bewaard voor de volgende keer.'),
    Keys2([('AI', 'A, I (vader, ik)'),
          ('E', 'E (bed, zee)'),
          ('O', 'O (pot, boot)'),
          ('U', 'OE (boek)'),
          ('WQ', 'W (wij)'),
          ('MBP', 'M, B, P: lippen dicht'),
          ('FV', 'F, V: tanden op de lip'),
          ('L', 'L: tong achter de tanden'),
          ('etc', 'de andere medeklinkers'),
          ('rest', 'mond in rust')],
         head=('Afbeelding', 'Klanken'), col=24),
    Warn('Ontbrekende afbeeldingen', 'Een map waarin een van de 10 afbeeldingen ontbreekt, wordt geweigerd, en de ontbrekende namen worden getoond. De afbeeldingen blijven in uw map: een aangepaste tekening wordt bij de volgende start opnieuw gelezen. Een rechtsklik op de mond opent hetzelfde menu.'),
]),
]
