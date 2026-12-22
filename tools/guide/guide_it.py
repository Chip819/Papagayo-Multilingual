from gen import *

STRINGS = dict(
    language="Italiano", guide="Guida utente", contents="Sommario", practical="Guida pratica",
    cover_title="Guida utente",
    cover_sub="Sincronizzazione delle labbra con la voce ed esportazione delle animazioni",
    cover_text="Dal file audio e dal testo alla sincronizzazione precisa delle forme della bocca (visemi) sulla linea del tempo.",
    toc_sub="Fate clic su un capitolo per raggiungerlo.",
    toc=[("01", "La finestra di Papagayo"), ("02", "Aprire un suono o un progetto"), ("03", "Il testo e la scomposizione"),
         ("04", "Regolare la sincronizzazione"), ("05", "Correggere una parola"), ("06", "Il dizionario personale"),
         ("07", "Ascoltare"), ("08", "La selezione In / Out"), ("09", "Zoom e spostamento"),
         ("10", "Più voci"), ("11", "Fotogrammi al secondo ed esportazione"),
         ("12", "Annullare, salvare, lingua e scorciatoie"),
         ("13", 'Le vostre bocche')],
    quick_title="Il vostro primo progetto in 5 passi",
    quick=[("Aprire il suono", "Ctrl+O"), ("Scrivere il testo", "Una frase per riga"),
           ("Scegliere la lingua", "Scomposizione fonetica"), ("Sincronizzare", "Controllare le parole"),
           ("Esportare", "Formato sotto il testo")],
    quick_after="Dopo la sincronizzazione automatica, controllate le parole non riconosciute e regolatele a mano se serve.",
)

PAGES = [
("01", "La finestra di Papagayo", "Gli elementi principali dell’interfaccia con un progetto aperto.", [
    Fig("main_numbered", "Finestra principale con gli elementi numerati da 1 a 12."),
    Legend(("Menu", "[[File]], [[Edit]], [[View]], [[Playback]], [[Help]]."),
           ("Barra degli strumenti", "File, riproduzione, zoom e selezione."),
           ("Linea del tempo", "Forma d’onda, righello in fotogrammi, frasi (verde), parole (arancione), bocche (rosa)."),
           ("Forma della bocca", "Quella del fotogramma in cui si trova il cursore."),
           ("Set di bocche", "Usato per l’anteprima."),
           ("Nome della voce", "Nome della voce attiva."),
           ("Panoramica della canzone", "Forma d’onda, cursore rosso e selezione."),
           ("Testo parlato", "Testo della voce attiva."),
           ("Scomposizione fonetica", "Lingua di scomposizione e pulsante «[[Breakdown]]»."),
           ("Esportazione", "Formato e pulsante «[[Export...]]»."),
           ("Elenco voci", "Tutte le voci del progetto."),
           ("Fotogrammi al secondo", "Frequenza del progetto (FPS).")),
    P('<b>Trascinate le barre</b> tra la forma d’onda e le zone sottostanti, e tra le zone, per cambiarne le dimensioni. La disposizione viene ricordata; <b>[[View]] → [[Reset the Layout]]</b> la ripristina. La bocca può fluttuare in una finestra propria: il suo pulsante in alto a destra, o trascinatene il titolo; riportatela al suo posto (diventa blu) o fate doppio clic sul titolo.'),
]),
("02", "Aprire un suono o un progetto", "Partite da un file audio o da un progetto salvato.", [
    P("Usate <b>[[File]] → [[Open]]</b> (Ctrl+O) o trascinate un file nella finestra. Papagayo legge i file audio "
      "<b>WAV, AIFF e MP3</b> e i propri progetti <b>.pgo</b>. All’apertura di una canzone (e non di un .pgo), "
      "chiede anche la frequenza dei fotogrammi e propone di salvare il nuovo progetto."),
    H3("Creare un nuovo progetto"),
    Side([Steps("Scegliete <b>[[File]] → [[New Project...]]</b> (Ctrl+N), poi la canzone.",
                "Indicate il <b>numero di fotogrammi al secondo</b>. Viene proposta l’ultima scelta.",
                "Salvate il progetto. Papagayo propone di metterlo accanto alla canzone, con lo stesso nome.",
                "Se volete, aprite un <b>file di testo</b> (.txt, una frase per riga). "
                "Il testo viene aggiunto direttamente alla voce.")],
         Fig("new_fps", "Finestra di dialogo: fotogrammi al secondo."), 54),
    Tip("Consiglio: scegliere la frequenza",
        "Per xLights, <b>20 FPS</b> corrispondono a un intervallo di 50 ms e <b>40 FPS</b> a 25 ms. "
        "Per il cinema scegliete 24 FPS; per il video, 25 o 30 FPS."),
    Warn("Annullare", "All’apertura di una canzone, se fate clic su <b>Annulla</b> nella prima finestra, non si apre nulla."),
]),
("02", "Gestire i file del progetto", "Progetti recenti e recupero di un file audio spostato.", [
    Fig("menu_file", "Menu «[[File]]» ed elenco dei progetti recenti."),
    Bullets("<b>[[Open Recent]]</b>: gli ultimi 10 progetti. Un progetto introvabile è in grigio; "
            "«[[Clear List]]» svuota l’elenco.",
            "<b>[[Open Project Folder]]</b>: apre Esplora file con il file .pgo selezionato. Lo stesso pulsante si "
            "trova a destra di «[[Save]]» nella barra degli strumenti.",
            "<b>[[Close]] (Ctrl+W)</b>: chiude il progetto. Se ci sono modifiche, Papagayo propone di salvarle.",
            '<b>All’avvio</b>, Papagayo propone di aprire l’ultimo progetto salvato. Per disattivarlo: «Non chiedere più», o <b>[[File]] → [[Offer the Last Project at Startup]]</b>.'),
    H3("Un file audio spostato o rinominato"),
    P("Se il file audio non è più al suo posto, Papagayo lo cerca accanto al progetto, nelle sue sottocartelle e "
      "nella cartella superiore. Se lo trova, propone di usarlo; altrimenti sceglietelo voi. Salvate il progetto "
      "per conservarne la nuova posizione."),
    Fig("relink", "Il file audio è stato ritrovato in un’altra cartella."),
    Tip("Lo zoom viene ricordato", "Ogni canzone si riapre con lo stesso zoom e nello stesso punto dell’ultima "
        "chiusura. La prima volta viene mostrata tutta la forma d’onda."),
]),
("03", "Il testo e la scomposizione", "Preparare il testo e ricavare la sequenza delle forme della bocca.", [
    Steps("Scrivete le battute del personaggio in <b>[[Spoken text:]]</b>. Ogni riga diventa una frase (in verde).",
          "Scegliete la lingua di scomposizione sotto il testo. Papagayo scompone subito le parole in forme della "
          "bocca secondo quella lingua."),
    Fig("bottom_row", "Lingua di scomposizione, pulsante «[[Breakdown]]» ed esportazione."),
    H3("Le lingue di scomposizione"),
    Side([Defs(("English", "Dizionario di pronuncia di oltre 100 000 parole."),
               ("Français", "Regole di lettura con i collegamenti (liaisons): «les‿amis» aggiunge il suono [z]."),
               ("Español e Italiano", "Regole di lettura (queste lingue si leggono come si scrivono)."))],
         Fig("voice_languages", "Elenco delle lingue."), 78),
    Fig("waveform", "Frasi, parole e forme della bocca sulla linea del tempo."),
    Warn("Modificare il testo", "Modificare il testo non sposta ciò che è già posizionato: vengono ricalcolate solo "
         "le frasi modificate. Il pulsante <b>[[Breakdown]]</b> ricalcola tutta la voce; la regolazione manuale va persa."),
]),
("04", "Sincronizzazione automatica", "Papagayo analizza il suono per collocare frasi, parole e forme della bocca al momento giusto.", [
    P("Fate clic su <b>[[Synchronize With the Sound...]]</b> (accanto a «[[Breakdown]]» o nel menu «[[Edit]]»). Sono "
      "supportati inglese, francese, spagnolo e italiano, secondo la lingua della voce attiva."),
    Bullets("Prima di iniziare, Papagayo avverte che la sincronizzazione esistente sarà sostituita. Disattivate "
            "l’avviso in <b>[[Edit]] → [[Ask Before Synchronizing]]</b>.",
            "Al primo uso di una lingua viene proposto il download di un modello di riconoscimento vocale "
            "(circa 40 MB, una sola volta). Senza Internet, scaricatelo altrove e scegliete <b>[[I Already Have the .zip File...]]</b>.",
            "Con una selezione In/Out vengono sincronizzate solo le frasi della selezione.",
            "Le parole non riconosciute vengono messe tra le vicine e cerchiate di rosso. Controllatele e spostatele "
            "se serve; il rosso sparisce appena vengono spostate. <b>Ctrl+Z</b> annulla tutta la sincronizzazione."),
    Figs(("autosync_warning", "Avviso prima di sincronizzare.", 56),
         ("autosync_result", "Risultato della sincronizzazione automatica.", 44)),
    Fig("autosync_waveform", "Parole non riconosciute, cerchiate di rosso."),
    H3("Isolare la voce di una canzone"),
    P("Per risultati migliori usate una traccia con la sola voce. Spuntate <b>Isolare prima la voce</b> nell’avviso, o "
      "<b>[[Isolate the Voice Before Synchronizing]]</b> in «[[Edit]]». Papagayo toglie la musica con il modello "
      "gratuito di Ultimate Vocal Remover (64 MB, scaricato una volta)."),
    P("Con una scheda grafica DirectX 12 (NVIDIA, AMD, Intel) servono da pochi secondi a uno o due minuti; con il solo "
      "processore, diversi minuti. La finestra indica il dispositivo usato e il tempo rimanente. La voce viene "
      "conservata accanto alla canzone (canzone (voce).wav), per non ripetere l’isolamento. Il progetto conserva la "
      "canzone originale."),
]),
("04", "Regolare la sincronizzazione a mano", "Trascinate frasi, parole e forme della bocca per allinearle con precisione al suono.", [
    P("Quando il mouse passa su una frase o una parola, la parte che un clic afferrerebbe diventa più scura."),
    Hover(("hover_start", "Inizio", "Trascinate il bordo sinistro per regolare l’inizio."),
          ("hover_middle", "Centro", "Trascinate il centro per spostare l’intero elemento."),
          ("hover_end", "Fine", "Trascinate il bordo destro per regolare la fine.")),
    H3("Regole di spostamento"),
    Bullets("Spostare una frase sposta anche le sue parole e forme della bocca; allungarla le ridistribuisce. "
            "Spostare una parola trascina le sue bocche; una bocca si sposta da sola.",
            "Vicino al bordo della finestra, la forma d’onda scorre da sola durante il trascinamento.",
            "Una parola presa al centro si sposta intera; presa per un bordo, quel bordo si allunga. Una parola di sole due immagini non ha centro: la metà superiore la sposta, la metà inferiore ne allunga i bordi.",
            "Mentre tenete una frase, due sottili linee verde scuro scendono dalle sue estremità fino in fondo alla "
            "forma d’onda, per allinearla al suono.",
            "Durante il trascinamento il cursore resta fermo, senza suono: mettetelo prima al punto giusto, poi "
            "portate la parola contro di esso.",
            "Se In e Out coincidono con i bordi delle parole, allungare la prima o l’ultima parola cambia anche la selezione.",
            "Un doppio clic su una frase, una parola o una bocca riproduce quel frammento, poi riporta il cursore al suo inizio."),
    P('<b>Ctrl</b> restringendo una frase da un bordo: quando la parola del bordo è al minimo, spinge le parole successive (i silenzi si chiudono, poi le parole si restringono), fino al minimo della frase; le parole spinte sono incorniciate di rosso. <b>[[View]] → [[Magnet]]</b> (tasto <b>M</b>): i bordi allungati o spostati si attaccano al punto In, al punto Out e al cursore di riproduzione, e i punti In e Out ai bordi delle frasi; tenete premuto <b>Alt</b> per trascinare senza calamita.'),
]),
("04", "Bloccare le frasi", "Confermare le modifiche e proteggere la sincronizzazione finita.", [
    P("Dopo lo spostamento di una frase, Papagayo chiede conferma. <b>No</b> rimette tutto a posto. Disattivate la "
      "domanda con la casella in basso, o riattivatela in <b>[[Edit]] → [[Ask Before Moving a Phrase]]</b>."),
    Fig("question_phrase", "Conferma dopo lo spostamento o il ridimensionamento di una frase."),
    Bullets("Clic destro su una frase sincronizzata o regolata a mano → <b>[[Lock This Phrase]]</b>. Per In/Out: "
            "<b>[[Lock the Phrases of the Selection]]</b> (Ctrl+L).",
            "<b>[[Unlock the Phrases of the Selection]]</b> (Ctrl+Maiusc+L) toglie il blocco. Un lucchetto alla fine di "
            "una frase indica che i suoi elementi non si spostano più. I lucchetti vengono salvati con il progetto. Una frase bloccata appare in rosso e torna verde una volta sbloccata."),
    Warn("Attenzione", "Finché una frase è bloccata, la sincronizzazione è impossibile. <b>[[Unlock All Phrases]]</b> "
         "o <b>[[Breakdown]]</b> tolgono i lucchetti."),
    Sub("05", "Correggere una parola"),
    P("Fate clic destro su una parola (in arancione) nella linea del tempo."),
    Fig("word_dialog", "Finestra di correzione della parola e delle sue forme della bocca."),
    Bullets("Correggete l’ortografia in <b>[[Word:]]</b>: le bocche vengono ricalcolate mentre scrivete. La parola "
            "cambia anche nella frase verde e nel testo parlato, senza spostare nulla.",
            "Modificate le bocche con i pulsanti (AI, O, E, U, L, WQ, MBP, FV, etc, rest) o nel campo. Un pulsante "
            "aggiunge la sua bocca nel punto del cursore, o sostituisce la bocca selezionata.",
            "Spuntate <b>Ricorda…</b> per salvare questa pronuncia nel vostro dizionario personale e applicarla a "
            "questa parola in tutti i progetti."),
]),
("06", "Il dizionario personale", "Riutilizzare le vostre pronunce personalizzate nei progetti.", [
    P("<b>[[Edit]] → [[Personal Dictionary...]]</b> mostra le vostre pronunce personalizzate. Hanno la precedenza "
      "sulla scomposizione automatica in ogni progetto, per la lingua indicata."),
    Fig("dictionary", "Dizionario personale: lingua, parola, forme della bocca e pulsanti di modifica."),
    Steps("Aggiungete, modificate o togliete parole, poi fate clic su <b>OK</b>.",
          "I pulsanti sotto l’elenco aggiungono la forma della bocca corrispondente nel campo <b>[[Mouths]]</b> della "
          "parola scelta, nel punto del cursore. Per una parola nuova, le bocche vengono proposte da sole e si "
          "possono ritoccare."),
    Tip("Applicare le modifiche", "La casella in fondo alla finestra applica subito le modifiche al progetto aperto."),
]),
("07", "Ascoltare", "Controllare la riproduzione, la sua velocità e la posizione del cursore.", [
    Fig("toolbar_groups", "A — file; B — riproduzione; C — zoom; D — selezione (capitolo 8)."),
    P("Gruppo A: aprire, salvare, aprire la cartella del progetto. Gruppo B: comandi di riproduzione."),
    Keys([("[[Go to Start]]", "Mette il cursore all’inizio (tasto Home)."),
          ("[[Play]]", "Dal punto In (o dall’inizio) al punto Out (o alla fine)."),
          ("[[Pause]]", "Mette in pausa; il pulsante resta premuto. Un nuovo clic riprende dallo stesso punto."),
          ("[[Stop]]", "Ferma la riproduzione."),
          ("[[Go to End]]", "Mette il cursore alla fine (tasto Fine)."),
          ("[[Loop Selection]]", "Ripete la selezione (L); l’icona diventa verde."),
          ("1× / ¾× / ½× / ¼×", "Velocità di riproduzione; il suono rallentato conserva la sua altezza.")]),
    Side([P("<b>Un clic sulla forma d’onda</b> (fuori da frasi, parole e bocche) vi mette il cursore. Fate clic su "
            "«[[Play]]» per ripartire da quel punto."),
          P("<b>Fate clic e trascinate</b> per sentire il suono sotto il mouse. Rilasciando, il cursore torna al punto del clic."),
          P("<b>La barra spaziatrice</b> agisce come «[[Pause]]»: mette in pausa, poi riprende da dove si era fermata "
            "o dal clic. Dopo «[[Stop]]», la riproduzione riparte dal punto In. Questi comandi sono anche nel menu "
            "«[[Playback]]».")],
         Fig("menu_playback", "Menu «[[Playback]]»."), 60),
]),
("08", "La selezione In / Out", "Il righello in cima alla linea del tempo definisce la parte su cui lavorate.", [
    Fig("ruler_selection", "Selezione sul righello, delimitata dai punti In e Out."),
    H3("Creare e regolare la selezione"),
    Bullets("Trascinate sul righello per selezionare una zona (in blu). Un clic mette il punto In, Maiusc+clic mette il punto Out.",
            "Un secondo clic a destra del punto In mette il punto Out. Posati i due punti, gli altri clic non cambiano "
            "più la selezione. Per ricominciare: clic destro → <b>[[Clear Selection]]</b>.",
            "Un doppio clic dentro la selezione (sul righello o sulla forma d’onda tra i blocchi) fa lo zoom su di essa.",
            "Il righello indica i numeri dei fotogrammi a partire da 1. <b>[[View]] → [[Ruler in Minutes:Seconds]]</b> "
            "mostra invece l’inizio di ogni fotogramma in tempo.",
            "Trascinate le piccole bandiere blu per regolare In e Out. La riproduzione avviene nella selezione, in "
            "ciclo se la ripetizione è attiva."),
    Figs(("menu_ruler", "Clic destro sul righello: mettere o togliere i punti, o cancellare la selezione."),
         ("menu_zoomsel", "Clic destro su «[[Zoom to Selection]]»: cancellare la selezione.")),
    H3("Pulsanti D della barra degli strumenti"),
    Cards(("Maiusc+I / Maiusc+O", "Andare al punto In / Out."), ("Z", "[[Zoom to Selection]].")),
    Tip("Annullare", "Tutte queste azioni si possono annullare con <b>Ctrl+Z</b>."),
]),
("09", "Zoom e spostamento", "Controllare lo zoom senza perdere la posizione sulla linea del tempo.", [
    Bullets("Pulsanti C: <b>[[Zoom In]], [[Zoom Out]], [[Normal Zoom]], [[Whole Waveform]]</b> (tutta la canzone nella finestra).",
            "<b>Ctrl + rotellina</b> sulla forma d’onda: zoom attorno al puntatore del mouse.",
            '<b>Rotellina</b> sulla forma d’onda: la linea del tempo scorre a destra o a sinistra; il cursore resta al suo posto.',
            "<b>[[Zoom to Selection]] (Z)</b>: la selezione riempie la finestra."),
    Fig("overview", "Panoramica della canzone e riquadro blu della parte visibile."),
    P("A destra del nome della voce, la panoramica mostra tutta la forma d’onda, una scala in secondi, il cursore "
      "rosso, la selezione e il riquadro blu. Trascinate il riquadro per spostarvi nella canzone."),
    Sub("10", "Più voci"),
    P("Un progetto può contenere più voci, per esempio un dialogo tra due personaggi. Ogni voce ha il suo nome, il "
      "suo testo, la sua lingua di scomposizione e la sua sincronizzazione."),
    Side([P("<b>[[New]]</b> aggiunge una voce e ne propone il testo: «[[Open a lyrics file (.txt)...]]», «[[Copy the "
            "text of the voice:]]» (da un’altra voce, con la sua lingua) o «[[Leave it empty (type it later)]]»."),
          P("Fate clic su una voce per mostrarla."),
          P("<b>[[Clone]]</b> copia la voce selezionata (testo, frasi, parole, bocche e posizioni) e mette la copia "
            "subito dopo."),
          P("<b>[[Delete]]</b> toglie la voce selezionata, dopo conferma.")],
         Fig("voices", "Elenco delle voci e pulsanti di gestione."), 57),
]),
("11", "Fotogrammi al secondo ed esportazione", "Regolare la frequenza e passare i dati al programma di animazione.", [
    P("Il campo <b>FPS</b> (in alto a destra) indica il numero di fotogrammi al secondo. Se lo cambiate, Papagayo "
      "propone di convertire la sincronizzazione (tutto resta nello stesso momento del suono, consigliato) o di "
      "mantenere i numeri dei fotogrammi."),
    Fig("fps_question", "Modifica del numero di fotogrammi al secondo."),
    P("Per esportare, scegliete il formato sotto il testo e fate clic su <b>[[Export...]]</b>. xLights legge "
      "direttamente il file .pgo stesso."),
    Cards(("20 FPS", "xLights: intervallo di 50 ms."), ("40 FPS", "xLights: intervallo di 25 ms.")),
    P("Con queste impostazioni, le forme della bocca cadono esattamente sulle caselle della sequenza xLights."),
    Sub("12", "Annullare e salvare"),
    Side([P("<b>[[Edit]] → [[Undo]] (Ctrl+Z)</b> e <b>Ctrl+Y</b>: annullare o ripetere il testo, la sincronizzazione, "
            "le parole, i punti In/Out e la frequenza. Il menu indica quale azione sarà annullata."),
          P("<b>[[Save]] (Ctrl+S)</b> salva il progetto. Un asterisco (*) nel titolo segnala modifiche non salvate."),
          P("<b>[[File]] → [[Auto-Save Every 5 Minutes]]</b> (attivo per impostazione predefinita) salva le modifiche "
            "ogni 5 minuti. Un messaggio appare nella barra di stato in fondo alla finestra.")],
         Fig("menu_edit", "Menu «[[Edit]]»."), 60),
    Warn("Primo salvataggio", "Il salvataggio automatico non vale per un nuovo progetto mai salvato. Salvatelo una "
         "prima volta con <b>[[Save]]</b>."),
]),
("12", "Lingua e scorciatoie da tastiera", "Personalizzare l’interfaccia e raggiungere subito i comandi.", [
    P("<b>[[View]] → [[Interface Language]]</b>: automatica (la lingua di Windows) o una delle otto lingue. Il cambio "
      "è immediato. Passando con il mouse su una lingua, il suo nome appare nella lingua attuale. Questa guida segue "
      "la lingua dell’interfaccia."),
    P('<b>[[View]] → [[Theme]]</b>: [[Automatic (like Windows)]], [[Light]] o [[Dark]]. Il cambio è immediato e viene ricordato.'),
    P('<b>[[Help]] → [[Check for Updates...]]</b>: Papagayo cerca su GitHub una nuova versione. Lo fa anche da solo all’avvio, una volta al giorno, senza mostrare nulla se è aggiornato o non in linea; togliete la spunta a <b>[[Help]] → [[Check for Updates at Startup]]</b> per fermarlo. Se esiste una versione più recente, <b>[[Download]]</b> apre la sua pagina nel browser; <b>[[Skip This Version]]</b> non la propone più.'),
    Fig("menu_view", "Menu di scelta della lingua dell’interfaccia."),
    H3("Scorciatoie da tastiera"),
    Keys([("Spazio", "Riproduci / pausa"), ("Home / Fine", "Vai all’inizio / alla fine"), ("L", "Ripetizione"),
          ('← / → (Maiusc: 1 s)', 'Fotogramma precedente / successivo, con il suono'), ("1 / 2 / 3 / 4", "Velocità: 1×, ¾×, ½×, ¼×"), ("Z", "Zoom sulla selezione"),
          ("Maiusc+I / Maiusc+O", "Vai al punto In / Out"), ("Ctrl + rotellina", "Zoom attorno al puntatore del mouse"),
          ("Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W", "Nuovo progetto / apri / salva / chiudi"),
          ("Ctrl+Z / Ctrl+Y", "Annulla / ripeti"), ("F1", "Questa guida")],
         head=("Tasti", "Azione"), col=33),
]),
("13", 'Le vostre bocche', 'Mostrare i vostri disegni della bocca durante la sincronizzazione.', [
    P('In cima all’elenco delle voci, scegliete il set di bocche mostrato per il fotogramma del cursore. Oltre ai quattro set di Papagayo, potete aggiungere i vostri. Le bocche sono solo un’<b>anteprima</b>: l’esportazione contiene i nomi delle forme della bocca, e l’aspetto finale viene dal programma di animazione (in xLights, il modello del viso).'),
    Fig("mouth_shapes", 'Le 10 forme della bocca (qui il set «Preston Blair»).'),
    Steps('<b>[[View]] → [[Mouth Sets]] → [[Create a Mouth Set Template...]]</b>: una cartella con le 10 immagini di «[[Mouth 1]]» e una guida.',
          'Sostituite ogni immagine con il vostro disegno <b>mantenendo il nome</b> (PNG o JPG, tutte della stessa misura, quadrate se possibile).',
          'Date alla cartella il nome del vostro set.',
          '<b>[[View]] → [[Mouth Sets]] → [[Add a Mouth Set...]]</b> e scegliete la cartella. Il set compare nell’elenco e resta per la volta successiva.'),
    Keys2([('AI', 'A, I (casa, vino)'),
          ('E', 'E (bello)'),
          ('O', 'O (sole)'),
          ('U', 'U (luna)'),
          ('WQ', 'W, UO (uomo)'),
          ('MBP', 'M, B, P: labbra chiuse'),
          ('FV', 'F, V: denti sul labbro'),
          ('L', 'L: lingua dietro i denti'),
          ('etc', 'le altre consonanti'),
          ('rest', 'bocca a riposo')],
         head=('Immagine', 'Suoni'), col=24),
    Warn('Immagini mancanti', 'Una cartella senza una delle 10 immagini viene rifiutata, e i nomi mancanti vengono indicati. Le immagini restano nella vostra cartella: un disegno ritoccato viene riletto al successivo avvio. Un clic destro sulla bocca apre lo stesso menu.'),
]),
]
