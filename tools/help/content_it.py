TITLE = "Tutorial di Papagayo"
INTRO = ("Papagayo sincronizza le labbra di un personaggio con una voce registrata: gli date un suono e il testo parlato, "
         "lui divide il testo in <i>bocche</i> (fonemi) e le colloca sulla linea temporale. Poi regolate la "
         "sincronizzazione con il mouse ed esportate il risultato verso il vostro programma di animazione o verso xLights. "
         "Questo tutorial presenta tutte le funzioni, nell'ordine in cui si usano.")

CHAPTERS = [
("finestra", "1. La finestra di Papagayo", """
{img:main_numbered|La finestra principale con un progetto aperto}
<ol>
<li><b>I menu</b>: [[File]], [[Edit]], [[View]], [[Playback]], [[Help]].</li>
<li><b>La barra degli strumenti</b>: file, riproduzione, zoom e selezione (vedi il capitolo 7).</li>
<li><b>La linea temporale</b>: l'onda del suono, il righello in fotogrammi, le <span style="color:#5a9a2a">frasi in verde</span>,
le <span style="color:#c77a20">parole in arancione</span> e le <span style="color:#b0507a">bocche in rosa</span>.</li>
<li><b>La bocca</b> del fotogramma in cui si trova il cursore.</li>
<li><b>Il set di bocche</b> usato per l'anteprima.</li>
<li><b>Il nome della voce</b>.</li>
<li><b>La panoramica di tutta la canzone</b>, con il cursore rosso e la selezione.</li>
<li><b>Il testo parlato</b> della voce.</li>
<li><b>La lingua di scomposizione</b> della voce e il pulsante [[Breakdown]].</li>
<li><b>L'esportazione</b>: il formato e il pulsante [[Export...]].</li>
<li><b>L'elenco delle voci</b> del progetto.</li>
<li><b>I fotogrammi al secondo</b> (FPS) del progetto.</li>
</ol>
"""),

("aprire", "2. Aprire un suono o un progetto", """
<p>Usate [[File]] → [[Open]] (Ctrl+O), oppure trascinate semplicemente un file nella finestra. Papagayo legge suoni
<b>WAV</b>, <b>AIFF</b> e <b>MP3</b>, e i propri progetti <b>.pgo</b>.</p>
<p>Quando aprite una <b>canzone</b> (e non un progetto .pgo), Papagayo chiede prima i <b>fotogrammi al secondo</b> del nuovo progetto, con le scelte abituali: 20 o 40 per xLights (intervallo di 50 ms o 25 ms), 24 per il cinema, 25 o 30 per il video… Viene proposta l'ultima scelta. Poi propone di <b>salvare il progetto</b> subito, accanto alla canzone e con lo stesso nome. <b>Annulla</b> alla prima domanda non apre nulla.</p>
<p>Per iniziare un nuovo progetto, usate [[File]] → [[New Project...]] (Ctrl+N) e scegliete la canzone: seguono le domande qui sopra. Dopo il salvataggio, Papagayo propone di aprire un <b>file di testo della canzone</b> (.txt, una frase per riga): il suo testo va direttamente nella voce.</p>
{img:new_fps|La domanda dei fotogrammi al secondo per un nuovo progetto}
{img:menu_file|Il menu File e i progetti recenti}
<ul>
<li>[[Open Recent]]: gli ultimi 10 progetti. Un progetto non trovato è in grigio; [[Clear List]] svuota l'elenco.</li>
<li>[[Open Project Folder]]: apre la cartella del progetto in Esplora file, con il file .pgo selezionato.
Lo stesso pulsante si trova a destra di [[Save]] nella barra degli strumenti.</li>
<li>[[Close]] (Ctrl+W): chiude il progetto (Papagayo propone di salvare le modifiche).</li>
</ul>
<h3>Un suono spostato o rinominato</h3>
<p>Se il suono di un progetto non è più al suo posto, Papagayo lo cerca accanto al progetto, nelle sottocartelle e nella
cartella superiore. Se lo trova, propone di usarlo; altrimenti [[Locate...]] vi permette di sceglierlo.
Salvate poi il progetto per conservare la nuova posizione.</p>
{img:relink|Il suono è stato trovato altrove}
<p class="tip">Ogni canzone si riapre con lo stesso zoom e nello stesso punto dell'ultima chiusura.
La prima volta viene mostrata l'onda intera.</p>
"""),

("testo", "3. Il testo e la scomposizione", """
<p>Scrivete ciò che dice la voce in [[Spoken text:]]. <b>Ogni riga diventa una frase</b> (in verde). Papagayo divide
subito ogni parola in bocche, nella lingua scelta sotto il testo.</p>
{img:bottom_row|La lingua di scomposizione, il pulsante Scomponi e l'esportazione}
{img:voice_languages|Le lingue di scomposizione}
<ul>
<li><b>English</b>: con un dizionario di pronuncia di oltre 100.000 parole.</li>
<li><b>Français</b>: con regole di lettura, comprese le <b>liaisons</b> («les‿amis» aggiunge una z a «les»).</li>
<li><b>Español</b> e <b>Italiano</b>: con regole di lettura (queste lingue si leggono come si scrivono).</li>
</ul>
<p>Modificare il testo non sposta ciò che è già sincronizzato: vengono rifatte solo le frasi cambiate.
Il pulsante [[Breakdown]] ricalcola tutta la voce (la sincronizzazione regolata a mano va persa).</p>
{img:waveform|Frasi, parole e bocche sulla linea temporale}
"""),

("sincronizzazione", "4. Regolare la sincronizzazione", """
<h3>La sincronizzazione automatica</h3>
<p>Il pulsante [[Synchronize With the Sound...]] (accanto a [[Breakdown]], anche nel menu [[Edit]]) ascolta la canzone e colloca da solo frasi, parole e bocche dove si sentono. Funziona in inglese, francese, spagnolo e italiano, secondo la lingua della voce (in basso a sinistra).</p>
<ul>
<li>Prima di iniziare, Papagayo avvisa che la temporizzazione già fatta sarà sostituita (la domanda si può disattivare: [[Ask Before Synchronizing]], menu [[Edit]]).</li>
<li>La prima volta per una lingua, Papagayo propone di scaricare il suo modello di riconoscimento vocale (circa 40 MB, una sola volta). Senza Internet, scaricatelo altrove e scegliete [[I Already Have the .zip File...]].</li>
<li>Con una selezione In/Out, vengono sincronizzate solo le frasi della selezione.</li>
<li>Le parole che Papagayo non ha riconosciuto sono collocate tra le vicine e <b>contornate di rosso</b>: controllatele e spostatele se serve (il rosso sparisce appena le si sposta).</li>
<li>Ctrl+Z annulla tutta la sincronizzazione.</li>
<li>Con la musica il risultato è meno preciso: una traccia della sola voce dà i risultati migliori. Spuntate [[Isolate the voice first (song with music; takes a while the first time)]] nell'avviso (o [[Isolate the Voice Before Synchronizing]], menu [[Edit]]): Papagayo toglie prima la musica, con il modello gratuito di isolamento della voce di Ultimate Vocal Remover (64 MB, scaricato una volta). Su una scheda grafica (DirectX 12: NVIDIA, AMD, Intel) ci vogliono da pochi secondi a un paio di minuti; con il solo processore, diversi minuti; la finestra indica dove si fa il calcolo e il tempo rimanente; poi la voce è conservata accanto alla canzone (<i>canzone (voce).wav</i>) e le volte successive sono immediate. Il progetto conserva la canzone vera.</li>
</ul>
{img:autosync_warning|L'avviso prima di sincronizzare}
{img:autosync_model|La prima volta: il modello della lingua}
{img:autosync_result|Il risultato}
{img:autosync_waveform|Le parole non riconosciute, contornate di rosso}
<h3>Regolare a mano</h3>
<p>Trascinate frasi, parole e bocche con il mouse per metterle esattamente sul suono.
Passando il mouse su una frase o una parola, <b>la parte che un clic afferrerebbe diventa più scura</b>:</p>
{img:hover_start|L'inizio: si allunga}
{img:hover_middle|Il centro: si sposta tutto}
{img:hover_end|La fine: si allunga}
<ul>
<li>Spostare una <b>frase</b> sposta anche le sue parole e bocche; allungare una frase le ridistribuisce.</li>
<li>Spostare una <b>parola</b> sposta le sue bocche; una <b>bocca</b> si sposta da sola.</li>
<li>Vicino al bordo della finestra, l'onda scorre da sola mentre trascinate.</li>
<li>La <b>metà superiore di una parola</b> la sposta sempre intera, anche se è corta; la metà inferiore ne allunga i bordi.</li>
<li>Mentre una frase è tenuta, due sottili <b>linee verde scuro</b> scendono dalle sue estremità fino in fondo all'onda (sopra le bocche), per allinearla al suono.</li>
<li>Mentre trascinate, <b>il cursore resta al suo posto</b>, senza suono: mettetelo prima nel punto giusto, poi portate la parola contro di esso.</li>
<li>Se i punti In e Out sono esattamente sui bordi delle parole, allungare la prima o l'ultima parola <b>porta con sé la selezione</b>.</li>
<li><b>Doppio clic</b> su una frase, una parola o una bocca: Papagayo la riproduce, poi riporta il cursore al suo inizio.</li>
</ul>
<p>Dopo lo spostamento di una frase, Papagayo chiede se siete d'accordo; <b>No</b> rimette tutto a posto.
Questa domanda si può disattivare (casella in basso) e riattivare con [[Edit]] → [[Ask Before Moving a Phrase]].</p>
<h3>I lucchetti</h3>
<p>Sincronizzata o collocata a mano, una frase può essere bloccata: clic destro su di essa → [[Lock This Phrase]] (oppure [[Edit]] → [[Lock the Phrases of the Selection]], Ctrl+L, per la selezione In/Out; [[Unlock the Phrases of the Selection]], Ctrl+Maiusc+L, li toglie): compare un lucchetto alla fine della frase e niente vi si sposta più. Finché una frase è bloccata, la sincronizzazione non è possibile: [[Unlock All Phrases]] toglie i lucchetti, e anche [[Breakdown]]. I lucchetti sono salvati con il progetto.</p>
{img:question_phrase|La domanda dopo lo spostamento di una frase}
"""),

("parola", "5. Correggere una parola", """
<p>Fate <b>clic destro su una parola</b> (in arancione) nella linea temporale:</p>
{img:word_dialog|La finestra della parola}
<ul>
<li>Correggete l'ortografia in [[Word:]]: le bocche vengono ricalcolate mentre scrivete. La parola cambia anche nella
frase verde e nel testo parlato, <b>senza spostare nulla</b>.</li>
<li>Ritoccate le bocche con i pulsanti (AI, O, E, U, L, WQ, MBP, FV, etc, rest) o nel campo. Un pulsante inserisce la sua bocca nel punto del cursore (o al posto della bocca selezionata).</li>
<li>Spuntate <b>Ricorda…</b> per salvare questa pronuncia nel vostro dizionario personale: verrà usata per questa parola
in tutti i vostri progetti.</li>
</ul>
"""),

("dizionario", "6. Il dizionario personale", """
<p>[[Edit]] → [[Personal Dictionary...]] mostra le vostre pronunce. Hanno la precedenza sulla scomposizione automatica,
in ogni progetto, per la lingua indicata.</p>
{img:dictionary|Il dizionario personale}
<p>Aggiungete, modificate o rimuovete parole, poi OK. La casella in basso applica subito le modifiche al progetto aperto.</p>
<p>Gli <b>stessi pulsanti delle bocche</b> della finestra della parola sono sotto l'elenco: un clic inserisce la bocca nella casella [[Mouths]] della parola scelta, nel punto del cursore. Quando digitate una nuova parola, le sue bocche vengono proposte, pronte da ritoccare.</p>
"""),

("ascoltare", "7. Ascoltare", """
{img:toolbar_groups|La barra degli strumenti}
<p><b>A</b>: aprire, salvare, aprire la cartella del progetto. <b>B</b>: la riproduzione. <b>C</b>: lo zoom.
<b>D</b>: la selezione (capitolo 8).</p>
<table>
<tr><td class="key">[[Go to Start]]</td><td class="what">Il cursore all'inizio (tasto Home).</td></tr>
<tr><td class="key">[[Play]]</td><td class="what">Riproduce dal punto In (o dall'inizio) fino al punto Out (o alla fine).</td></tr>
<tr><td class="key">[[Pause]]</td><td class="what">Mette in pausa; il pulsante resta premuto. Un altro clic riprende dallo stesso punto.</td></tr>
<tr><td class="key">[[Stop]]</td><td class="what">Ferma la riproduzione.</td></tr>
<tr><td class="key">[[Go to End]]</td><td class="what">Il cursore alla fine (tasto Fine).</td></tr>
<tr><td class="key">[[Loop Selection]]</td><td class="what">Ripete la selezione all'infinito (tasto L); l'icona diventa verde.</td></tr>
<tr><td class="key">1× ▾</td><td class="what">La velocità: 1, ¾, ½ o ¼ (il suono rallentato mantiene la sua intonazione).</td></tr>
</table>
<p><b>Un clic nella forma d'onda</b> (fuori da frasi, parole e bocche) vi porta il cursore, e [[Play]] riparte da lì. <b>Fate clic e trascinate</b> per sentire il suono sotto il mouse; rilasciando, il cursore torna al punto del clic.</p>
<p>La <b>barra spaziatrice</b> funziona come [[Pause]]: mette in pausa, e premuta di nuovo riparte dove il cursore si è fermato (o dal punto cliccato; dopo [[Stop]], dal punto In).
Gli stessi comandi sono nel menu [[Playback]].</p>
{img:menu_playback|Il menu Riproduzione e le scorciatoie}
"""),

("selezione", "8. La selezione In / Out", """
<p>Il <b>righello</b> in alto nella linea temporale serve a scegliere la parte su cui lavorare:</p>
<ul>
<li><b>Trascinate</b> nel righello per selezionare (in blu); un <b>clic</b> imposta il punto In,
<b>Maiusc+clic</b> il punto Out.</li>
<li>Un secondo <b>clic</b>, a destra del punto In, imposta lì il punto Out. Una volta impostati In e Out, gli altri clic nel righello non cambiano più nulla (clic destro → [[Clear Selection]] per ricominciare).</li>
<li>Un <b>doppio clic</b> nella selezione (nel righello, o nell'onda tra i riquadri) la ingrandisce.</li>
<li>I numeri del righello sono <b>numeri di fotogramma</b> (da 1). [[View]] → [[Ruler in Minutes:Seconds]] mostra invece dei tempi (dove inizia ogni fotogramma).</li>
<li>Trascinate le piccole bandiere blu per regolare In e Out.</li>
<li>La riproduzione resta allora nella selezione (e si ripete se la ripetizione è attiva).</li>
</ul>
{img:ruler_selection|Una selezione nel righello}
<p><b>Clic destro nel righello</b>: impostare o rimuovere i punti, cancellare la selezione.</p>
{img:menu_ruler|Il menu del righello}
<p>I pulsanti <b>D</b> della barra: [[Go to In Point]] (Maiusc+I), [[Zoom to Selection]] (Z) e
[[Go to Out Point]] (Maiusc+O). Un <b>clic destro su [[Zoom to Selection]]</b> permette anche di cancellare la selezione.
Tutte queste azioni si annullano con Ctrl+Z.</p>
{img:menu_zoomsel|Clic destro sul pulsante di zoom sulla selezione}
"""),

("zoom", "9. Zoom e spostamenti", """
<ul>
<li>I pulsanti <b>C</b>: [[Zoom In]], [[Zoom Out]], [[Normal Zoom]] e [[Whole Waveform]] (tutta la canzone nella finestra).</li>
<li><b>Ctrl + rotellina</b> sull'onda: zoom attorno al mouse.</li>
<li>[[Zoom to Selection]] (Z): la selezione riempie la finestra.</li>
</ul>
<p><b>La panoramica di tutta la canzone</b>, a destra del nome della voce, mostra l'onda intera con una scala in secondi,
il cursore rosso, la selezione e una cornice blu: la parte visibile nella finestra grande.
<b>Trascinate questa cornice</b> per spostarvi nella canzone.</p>
{img:overview|La panoramica e la cornice della parte visibile}
"""),

("voci", "10. Più voci", """
<p>Un progetto può contenere più voci (per esempio un dialogo tra due personaggi).
Ogni voce ha il suo nome, il suo testo, la sua lingua di scomposizione e la sua sincronizzazione.</p>
{img:voices|L'elenco delle voci}
<p>[[New]] aggiunge una voce (Papagayo chiede allora il suo testo: [[Open a lyrics file (.txt)...]], [[Copy the text of the voice:]] un'altra voce che ha già un testo, con la sua lingua, oppure [[Leave it empty (type it later)]]), [[Delete]] rimuove quella selezionata. Fate clic su una voce per mostrarla. [[Clone]] fa una copia della voce selezionata (testo, frasi, parole, bocche e le loro posizioni), subito dopo di essa; [[Delete]] chiede conferma prima di rimuovere una voce.</p>
"""),

("esportare", "11. Fotogrammi al secondo ed esportazione", """
<p>Il campo <b>FPS</b> (in alto a destra) indica il numero di fotogrammi al secondo. Quando lo cambiate, Papagayo propone di
<b>convertire la sincronizzazione</b> (tutto resta nello stesso istante del suono, consigliato) o di mantenere i numeri di fotogramma.</p>
{img:fps_question|Cambiare i fotogrammi al secondo}
<p>Per esportare, scegliete il formato sotto il testo, poi [[Export...]]. <b>xLights</b> legge direttamente il file .pgo.</p>
<p class="tip">Per xLights: scegliete <b>20 FPS</b> per una sequenza a 50 ms, oppure <b>40 FPS</b> per una sequenza a 25 ms.
Le bocche cadono così esattamente sulle caselle della sequenza.</p>
"""),

("annullare", "12. Annullare, salvare, lingua e scorciatoie", """
<p>Tutto si annulla con [[Edit]] → [[Undo]] (Ctrl+Z) e si ripete con Ctrl+Y: testo, sincronizzazione, parole,
punti In/Out, fotogrammi al secondo. Il menu indica cosa verrà annullato.</p>
{img:menu_edit|Il menu Modifica}
<p>[[Save]] (Ctrl+S) salva il progetto; un asterisco * nel titolo della finestra segnala modifiche non salvate.</p>
<p>[[File]] → [[Auto-Save Every 5 Minutes]] (attivo per impostazione predefinita): ogni 5 minuti, un progetto con modifiche non salvate si salva da solo; un breve messaggio nella barra di stato, in fondo alla finestra, lo segnala. Un nuovo progetto mai salvato non viene toccato: salvatelo una prima volta con [[Save]].</p>
<h3>La lingua dell'interfaccia</h3>
<p>[[View]] → [[Interface Language]]: automatica (la lingua di Windows) o una delle 8 lingue.
Il cambio è immediato. Passando il mouse su una lingua, il suo nome appare nella lingua attuale.
Questo tutorial segue la lingua dell'interfaccia.</p>
{img:menu_view|La lingua dell'interfaccia}
<h3>Scorciatoie da tastiera</h3>
<table>
<tr><td class="key">Spazio</td><td class="what">Riproduci / pausa</td></tr>
<tr><td class="key">Home / Fine</td><td class="what">Vai all'inizio / alla fine</td></tr>
<tr><td class="key">L</td><td class="what">Ripetizione</td></tr>
<tr><td class="key">1 2 3 4</td><td class="what">Velocità di riproduzione: 1×, ¾×, ½×, ¼×</td></tr>
<tr><td class="key">Z</td><td class="what">Zoom sulla selezione</td></tr>
<tr><td class="key">Maiusc+I / Maiusc+O</td><td class="what">Vai al punto In / Out</td></tr>
<tr><td class="key">Ctrl + rotellina</td><td class="what">Zoom attorno al mouse</td></tr>
<tr><td class="key">Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W</td><td class="what">Nuovo progetto / Apri / Salva / Chiudi</td></tr>
<tr><td class="key">Ctrl+Z / Ctrl+Y</td><td class="what">Annulla / Ripeti</td></tr>
<tr><td class="key">F1</td><td class="what">Questo tutorial</td></tr>
</table>
"""),
]
