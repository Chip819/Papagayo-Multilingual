from gen import *

STRINGS = dict(
    language="Español", guide="Guía del usuario", contents="Índice", practical="Guía práctica",
    cover_title="Guía del usuario",
    cover_sub="Sincronización de los labios con la voz y exportación de las animaciones",
    cover_text="Del archivo de audio y el texto al ajuste preciso de las formas de boca (visemas) en la línea de tiempo.",
    toc_sub="Haga clic en un capítulo para ir a él.",
    toc=[("01", "La ventana de Papagayo"), ("02", "Abrir un sonido o un proyecto"), ("03", "El texto y la descomposición"),
         ("04", "Ajustar la sincronización"), ("05", "Corregir una palabra"), ("06", "El diccionario personal"),
         ("07", "Escuchar"), ("08", "La selección In / Out"), ("09", "Zoom y desplazamiento"),
         ("10", "Varias voces"), ("11", "Imágenes por segundo y exportación"),
         ("12", "Deshacer, guardar, idioma y atajos"),
         ("13", 'Sus propias bocas')],
    quick_title="Su primer proyecto en 5 pasos",
    quick=[("Abrir el sonido", "Ctrl+O"), ("Escribir el texto", "Una frase por línea"),
           ("Elegir el idioma", "Descomposición fonética"), ("Sincronizar", "Revisar las palabras"),
           ("Exportar", "Formato bajo el texto")],
    quick_after="Después de la sincronización automática, revise las palabras no reconocidas y ajústelas a mano si hace falta.",
)

PAGES = [
("01", "La ventana de Papagayo", "Los principales elementos de la interfaz con un proyecto abierto.", [
    Fig("main_numbered", "Ventana principal con los elementos numerados del 1 al 12."),
    Legend(("Menús", "[[File]], [[Edit]], [[View]], [[Playback]], [[Help]]."),
           ("Barra de herramientas", "Archivo, reproducción, zoom y selección."),
           ("Línea de tiempo", "Onda sonora, regla en imágenes, frases (verde), palabras (naranja), bocas (rosa)."),
           ("Forma de boca", "La de la imagen donde está el cursor."),
           ("Juego de bocas", "Usado para la vista previa."),
           ("Nombre de la voz", "Nombre de la voz activa."),
           ("Vista general de la canción", "Onda sonora, cursor rojo y selección."),
           ("Texto hablado", "Texto de la voz activa."),
           ("Descomposición fonética", "Idioma de descomposición y botón «[[Breakdown]]»."),
           ("Exportación", "Formato y botón «[[Export...]]»."),
           ("Lista de voces", "Todas las voces del proyecto."),
           ("Imágenes por segundo", "Frecuencia del proyecto (IPS / FPS).")),
    P('<b>Arrastre las barras</b> entre la onda y las zonas de abajo, y entre las zonas, para cambiar sus tamaños. La disposición se recuerda; <b>[[View]] → [[Reset the Layout]]</b> la restablece. La boca puede flotar en su propia ventana: su botón arriba a la derecha, o arrastre su título; llévela de vuelta a su sitio (se vuelve azul) o haga doble clic en el título.'),
]),
("02", "Abrir un sonido o un proyecto", "Empiece desde un archivo de audio o desde un proyecto guardado.", [
    P("Use <b>[[File]] → [[Open]]</b> (Ctrl+O) o arrastre un archivo a la ventana. Papagayo admite los archivos de "
      "audio <b>WAV, AIFF y MP3</b>, así como sus propios proyectos <b>.pgo</b>. Al abrir una canción (y no un "
      ".pgo), también pregunta la frecuencia de imágenes y propone guardar el nuevo proyecto."),
    H3("Crear un proyecto nuevo"),
    Side([Steps("Elija <b>[[File]] → [[New Project...]]</b> (Ctrl+N) y luego la canción.",
                "Indique el <b>número de imágenes por segundo</b>. Se propone su última elección.",
                "Guarde el proyecto. Papagayo propone ponerlo junto a la canción, con el mismo nombre.",
                "Si lo desea, abra un <b>archivo de letra</b> (.txt, una frase por línea). "
                "El texto se añade directamente a la voz.")],
         Fig("new_fps", "Cuadro de diálogo: imágenes por segundo."), 54),
    Tip("Consejo: elegir la frecuencia",
        "Para xLights, <b>20 IPS</b> corresponden a un intervalo de 50 ms y <b>40 IPS</b> a 25 ms. "
        "Para cine, elija 24 IPS; para vídeo, 25 o 30 IPS."),
    Warn("Cancelar", "Al abrir una canción, si hace clic en <b>Cancelar</b> en el primer cuadro de diálogo, no se abre nada."),
]),
("02", "Gestionar los archivos del proyecto", "Proyectos recientes y recuperación de un archivo de audio movido.", [
    Fig("menu_file", "Menú «[[File]]» y lista de proyectos recientes."),
    Bullets("<b>[[Open Recent]]</b>: los 10 últimos proyectos. Un proyecto que no se encuentra aparece en gris; "
            "«[[Clear List]]» borra la lista.",
            "<b>[[Open Project Folder]]</b>: abre el Explorador con el archivo .pgo seleccionado. El mismo botón está "
            "a la derecha de «[[Save]]» en la barra de herramientas.",
            "<b>[[Close]] (Ctrl+W)</b>: cierra el proyecto. Si hay cambios, Papagayo propone guardarlos.",
            '<b>Al iniciar</b>, Papagayo propone abrir el último proyecto guardado. Para desactivarlo: «No volver a preguntar», o <b>[[File]] → [[Offer the Last Project at Startup]]</b>.'),
    H3("Un archivo de audio movido o renombrado"),
    P("Si el archivo de audio ya no está en su sitio, Papagayo lo busca junto al proyecto, en sus subcarpetas y en la "
      "carpeta superior. Si lo encuentra, propone usarlo; si no, elíjalo usted. Guarde el proyecto para conservar "
      "su nueva ubicación."),
    Fig("relink", "El archivo de audio se encontró en otra carpeta."),
    Tip("El zoom se recuerda", "Cada canción se vuelve a abrir con el mismo zoom y en el mismo lugar que al cerrarla. "
        "La primera vez se muestra toda la onda sonora."),
]),
("03", "El texto y la descomposición", "Preparar el texto y determinar la secuencia de formas de boca.", [
    Steps("Escriba lo que dice el personaje en <b>[[Spoken text:]]</b>. Cada línea se convierte en una frase (en verde).",
          "Elija el idioma de descomposición bajo el texto. Papagayo descompone al instante las palabras en formas "
          "de boca según ese idioma."),
    Fig("bottom_row", "Idioma de descomposición, botón «[[Breakdown]]» y exportación."),
    H3("Los idiomas de descomposición"),
    Side([Defs(("English", "Diccionario de pronunciación de más de 100 000 palabras."),
               ("Français", "Reglas de lectura con los enlaces (liaisons): «les‿amis» añade el sonido [z]."),
               ("Español e Italiano", "Reglas de lectura (estos idiomas se leen como se escriben)."))],
         Fig("voice_languages", "Lista de idiomas."), 78),
    Fig("waveform", "Frases, palabras y formas de boca en la línea de tiempo."),
    Warn("Modificar el texto", "Modificar el texto no mueve lo que ya está colocado: solo se recalculan las frases "
         "modificadas. El botón <b>[[Breakdown]]</b> recalcula toda la voz; el ajuste manual se pierde."),
]),
("04", "Sincronización automática", "Papagayo analiza el sonido para colocar las frases, las palabras y las formas de boca en su momento.", [
    P("Haga clic en <b>[[Synchronize With the Sound...]]</b> (junto a «[[Breakdown]]» o en el menú «[[Edit]]»). Se "
      "admiten el inglés, el francés, el español y el italiano, según el idioma de la voz activa."),
    Bullets("Antes de empezar, Papagayo avisa de que la sincronización existente será reemplazada. Desactive este "
            "aviso en <b>[[Edit]] → [[Ask Before Synchronizing]]</b>.",
            "La primera vez que se usa un idioma, se ofrece descargar un modelo de reconocimiento de voz "
            "(unos 40 MB, una sola vez). Sin Internet, descárguelo en otro sitio y elija <b>[[I Already Have the .zip File...]]</b>.",
            "Con una selección In/Out, solo se sincronizan las frases de la selección.",
            "Las palabras no reconocidas se colocan entre sus vecinas y se rodean de rojo. Revíselas y muévalas si "
            "hace falta; el rojo desaparece en cuanto se mueven. <b>Ctrl+Z</b> deshace toda la sincronización."),
    Figs(("autosync_warning", "Aviso antes de sincronizar.", 56),
         ("autosync_result", "Resultado de la sincronización automática.", 44)),
    Fig("autosync_waveform", "Palabras no reconocidas, rodeadas de rojo."),
    H3("Aislar la voz de una canción"),
    P("Para mejores resultados, use una pista solo de voz. Marque <b>Aislar primero la voz</b> en el aviso, o "
      "<b>[[Isolate the Voice Before Synchronizing]]</b> en «[[Edit]]». Papagayo quita la música con el modelo "
      "gratuito de Ultimate Vocal Remover (64 MB, descargado una vez)."),
    P("Con una tarjeta gráfica DirectX 12 (NVIDIA, AMD, Intel), tarda de unos segundos a uno o dos minutos; solo con "
      "el procesador, varios minutos. La ventana indica el dispositivo usado y el tiempo restante. La voz se guarda "
      "junto a la canción (canción (voz).wav), para no repetir el aislamiento. El proyecto conserva la canción original."),
]),
("04", "Ajustar la sincronización a mano", "Arrastre las frases, las palabras y las formas de boca para colocarlas con precisión sobre el sonido.", [
    P("Cuando el ratón pasa sobre una frase o una palabra, la parte que agarraría un clic se oscurece."),
    Hover(("hover_start", "Inicio", "Arrastre el borde izquierdo para ajustar el inicio."),
          ("hover_middle", "Centro", "Arrastre el centro para mover todo el elemento."),
          ("hover_end", "Final", "Arrastre el borde derecho para ajustar el final.")),
    H3("Reglas de desplazamiento"),
    Bullets("Mover una frase mueve también sus palabras y sus formas de boca; estirarla las reparte de nuevo. "
            "Mover una palabra arrastra sus bocas; una boca se mueve sola.",
            "Cerca del borde de la ventana, la onda se desplaza sola mientras arrastra.",
            "Una palabra tomada por el centro se mueve entera; tomada por un borde, ese borde se estira. Una palabra de solo dos imágenes no tiene centro: su mitad superior la mueve, su mitad inferior estira sus bordes.",
            "Mientras se sujeta una frase, dos finas líneas verde oscuro bajan de sus extremos hasta el pie de la onda "
            "para alinearla con el sonido.",
            "Mientras arrastra, el cursor se queda en su sitio, sin sonido: colóquelo antes en el lugar correcto y "
            "luego lleve la palabra hasta él.",
            "Si In y Out coinciden con los bordes de las palabras, estirar la primera o la última palabra cambia "
            "también la selección.",
            "Un doble clic en una frase, una palabra o una boca reproduce ese fragmento y luego devuelve el cursor a su inicio."),
    P('<b>Ctrl</b> al encoger una frase por un borde: cuando la palabra del borde está en su mínimo, empuja las palabras siguientes (los silencios se cierran y luego las palabras se encogen), hasta el mínimo de la frase; las palabras empujadas quedan enmarcadas en rojo. <b>[[View]] → [[Magnet]]</b> (tecla <b>M</b>): los bordes estirados o movidos se pegan al punto In, al punto Out y al cursor de reproducción, y los puntos In y Out a los bordes de las frases; mantenga <b>Alt</b> para arrastrar sin imán.'),
]),
("04", "Bloquear las frases", "Confirmar los cambios y proteger la sincronización terminada.", [
    P("Después de mover una frase, Papagayo pide confirmación. <b>No</b> lo devuelve todo a su sitio. Desactive la "
      "pregunta con la casilla de abajo, o vuelva a activarla en <b>[[Edit]] → [[Ask Before Moving a Phrase]]</b>."),
    Fig("question_phrase", "Confirmación después de mover o redimensionar una frase."),
    Bullets("Clic derecho en una frase sincronizada o colocada a mano → <b>[[Lock This Phrase]]</b>. Para In/Out: "
            "<b>[[Lock the Phrases of the Selection]]</b> (Ctrl+L).",
            "<b>[[Unlock the Phrases of the Selection]]</b> (Ctrl+Mayús+L) quita el bloqueo. Un candado al final de una "
            "frase indica que sus elementos ya no se mueven. Los candados se guardan con el proyecto. Una frase bloqueada se ve en rojo y vuelve a verde al desbloquearla."),
    Warn("Atención", "Mientras haya una frase bloqueada, no se puede sincronizar. <b>[[Unlock All Phrases]]</b> o "
         "<b>[[Breakdown]]</b> quitan los candados."),
    Sub("05", "Corregir una palabra"),
    P("Haga clic derecho en una palabra (en naranja) en la línea de tiempo."),
    Fig("word_dialog", "Ventana de corrección de la palabra y de sus formas de boca."),
    Bullets("Corrija la ortografía en <b>[[Word:]]</b>: las bocas se recalculan mientras escribe. La palabra cambia "
            "también en la frase verde y en el texto hablado, sin mover nada.",
            "Modifique las bocas con los botones (AI, O, E, U, L, WQ, MBP, FV, etc, rest) o en el campo. Un botón añade "
            "su boca en el cursor, o reemplaza la boca seleccionada.",
            "Marque <b>Recordar…</b> para guardar esta pronunciación en su diccionario personal y aplicarla a esta "
            "palabra en todos los proyectos."),
]),
("06", "El diccionario personal", "Reutilizar sus propias pronunciaciones en sus proyectos.", [
    P("<b>[[Edit]] → [[Personal Dictionary...]]</b> muestra sus propias pronunciaciones. Tienen prioridad sobre la "
      "descomposición automática en cada proyecto, para el idioma indicado."),
    Fig("dictionary", "Diccionario personal: idioma, palabra, formas de boca y botones de edición."),
    Steps("Añada, modifique o quite palabras y luego haga clic en <b>OK</b>.",
          "Los botones bajo la lista añaden la forma de boca correspondiente en el campo <b>[[Mouths]]</b> de la "
          "palabra elegida, en la posición del cursor. Para una palabra nueva, las bocas se proponen solas y se "
          "pueden retocar."),
    Tip("Aplicar los cambios", "La casilla al pie de la ventana aplica de inmediato los cambios al proyecto abierto."),
]),
("07", "Escuchar", "Controlar la reproducción, su velocidad y la posición del cursor.", [
    Fig("toolbar_groups", "A — archivo; B — reproducción; C — zoom; D — selección (capítulo 8)."),
    P("Grupo A: abrir, guardar, abrir la carpeta del proyecto. Grupo B: controles de reproducción."),
    Keys([("[[Go to Start]]", "Pone el cursor al principio (tecla Inicio)."),
          ("[[Play]]", "Del punto In (o del principio) al punto Out (o al final)."),
          ("[[Pause]]", "Pausa; el botón queda pulsado. Otro clic sigue desde el mismo lugar."),
          ("[[Stop]]", "Detiene la reproducción."),
          ("[[Go to End]]", "Pone el cursor al final (tecla Fin)."),
          ("[[Loop Selection]]", "Repite la selección (L); el icono se vuelve verde."),
          ("1× / ¾× / ½× / ¼×", "Velocidad de reproducción; el sonido ralentizado conserva su tono.")]),
    Side([P("<b>Un clic en la onda</b> (fuera de las frases, palabras y bocas) pone allí el cursor. Haga clic en "
            "«[[Play]]» para empezar desde ese lugar."),
          P("<b>Haga clic y arrastre</b> para oír el sonido bajo el ratón. Al soltar, el cursor vuelve al lugar del clic."),
          P("<b>La barra espaciadora</b> actúa como «[[Pause]]»: pausa y luego sigue desde donde se paró o desde el "
            "clic. Después de «[[Stop]]», la reproducción vuelve a empezar en el punto In. Estos comandos también "
            "están en el menú «[[Playback]]».")],
         Fig("menu_playback", "Menú «[[Playback]]»."), 60),
]),
("08", "La selección In / Out", "La regla en lo alto de la línea de tiempo define la parte en la que trabaja.", [
    Fig("ruler_selection", "Selección en la regla, delimitada por los puntos In y Out."),
    H3("Crear y ajustar la selección"),
    Bullets("Arrastre en la regla para seleccionar una zona (en azul). Un clic pone el punto In, Mayús+clic pone el punto Out.",
            "Un segundo clic a la derecha del punto In pone el punto Out. Con los dos puntos puestos, los demás clics "
            "ya no cambian la selección. Para empezar de nuevo: clic derecho → <b>[[Clear Selection]]</b>.",
            "Un doble clic dentro de la selección (en la regla o en la onda entre los bloques) hace zoom sobre ella.",
            "La regla indica los números de imagen a partir de 1. <b>[[View]] → [[Ruler in Minutes:Seconds]]</b> "
            "muestra en su lugar el inicio de cada imagen en tiempo.",
            "Arrastre las pequeñas banderas azules para ajustar In y Out. La reproducción se hace dentro de la "
            "selección, en bucle si el bucle está activado."),
    Figs(("menu_ruler", "Clic derecho en la regla: poner o quitar los puntos, o borrar la selección."),
         ("menu_zoomsel", "Clic derecho en «[[Zoom to Selection]]»: borrar la selección.")),
    H3("Botones D de la barra de herramientas"),
    Cards(("Mayús+I / Mayús+O", "Ir al punto In / Out."), ("Z", "[[Zoom to Selection]].")),
    Tip("Deshacer", "Todas estas acciones se pueden deshacer con <b>Ctrl+Z</b>."),
]),
("09", "Zoom y desplazamiento", "Controlar el zoom sin perder la posición en la línea de tiempo.", [
    Bullets("Botones C: <b>[[Zoom In]], [[Zoom Out]], [[Normal Zoom]], [[Whole Waveform]]</b> (toda la canción en la ventana).",
            "<b>Ctrl + rueda del ratón</b> sobre la onda: zoom alrededor del puntero.",
            '<b>Rueda del ratón</b> sobre la onda: la línea de tiempo se desplaza a la derecha o a la izquierda; el cursor se queda en su sitio.',
            "<b>[[Zoom to Selection]] (Z)</b>: la selección llena la ventana."),
    Fig("overview", "Vista general de la canción y marco azul de la parte visible."),
    P("A la derecha del nombre de la voz, la vista general muestra toda la onda, una escala en segundos, el cursor "
      "rojo, la selección y el marco azul. Arrastre el marco para desplazarse por la canción."),
    Sub("10", "Varias voces"),
    P("Un proyecto puede tener varias voces, por ejemplo un diálogo entre dos personajes. Cada voz tiene su nombre, "
      "su texto, su idioma de descomposición y su propia sincronización."),
    Side([P("<b>[[New]]</b> añade una voz y propone su texto: «[[Open a lyrics file (.txt)...]]», «[[Copy the text of "
            "the voice:]]» (de otra voz, con su idioma) o «[[Leave it empty (type it later)]]»."),
          P("Haga clic en una voz para mostrarla."),
          P("<b>[[Clone]]</b> copia la voz seleccionada (texto, frases, palabras, bocas y posiciones) y pone la copia "
            "justo después."),
          P("<b>[[Delete]]</b> quita la voz seleccionada, tras confirmación.")],
         Fig("voices", "Lista de voces y botones de gestión."), 57),
]),
("11", "Imágenes por segundo y exportación", "Ajustar la frecuencia y pasar los datos al programa de animación.", [
    P("El campo <b>IPS / FPS</b> (arriba a la derecha) indica el número de imágenes por segundo. Si lo cambia, "
      "Papagayo propone convertir la sincronización (todo queda en el mismo momento del sonido, recomendado) o "
      "conservar los números de imagen."),
    Fig("fps_question", "Cambio del número de imágenes por segundo."),
    P("Para exportar, elija el formato bajo el texto y haga clic en <b>[[Export...]]</b>. xLights lee directamente "
      "el propio archivo .pgo."),
    Cards(("20 IPS", "xLights: intervalo de 50 ms."), ("40 IPS", "xLights: intervalo de 25 ms.")),
    P("Con estos ajustes, las formas de boca caen exactamente en las casillas de la secuencia de xLights."),
    Sub("12", "Deshacer y guardar"),
    Side([P("<b>[[Edit]] → [[Undo]] (Ctrl+Z)</b> y <b>Ctrl+Y</b>: deshacer o rehacer el texto, la sincronización, las "
            "palabras, los puntos In/Out y la frecuencia. El menú indica qué acción se deshará."),
          P("<b>[[Save]] (Ctrl+S)</b> guarda el proyecto. Un asterisco (*) en el título indica cambios sin guardar."),
          P("<b>[[File]] → [[Auto-Save Every 5 Minutes]]</b> (activado por defecto) guarda los cambios cada 5 minutos. "
            "Aparece un mensaje en la barra de estado, al pie de la ventana.")],
         Fig("menu_edit", "Menú «[[Edit]]»."), 60),
    Warn("Primer guardado", "El guardado automático no se aplica a un proyecto nuevo que nunca se ha guardado. "
         "Guárdelo una primera vez con <b>[[Save]]</b>."),
]),
("12", "Idioma y atajos de teclado", "Personalizar la interfaz y llegar rápido a los comandos.", [
    P("<b>[[View]] → [[Interface Language]]</b>: automático (el idioma de Windows) o uno de los ocho idiomas. El "
      "cambio es inmediato. Al pasar el ratón sobre un idioma, su nombre aparece en el idioma actual. Esta guía "
      "sigue el idioma de la interfaz."),
    P('<b>[[View]] → [[Theme]]</b>: [[Automatic (like Windows)]], [[Light]] u [[Dark]]. El cambio es inmediato y se recuerda.'),
    P('<b>[[Help]] → [[Check for Updates...]]</b>: Papagayo busca en GitHub una nueva versión. También lo hace solo al iniciar, una vez al día, sin mostrar nada si está actualizado o sin conexión; desmarque <b>[[Help]] → [[Check for Updates at Startup]]</b> para detenerlo. Si existe una versión más reciente, <b>[[Download]]</b> abre su página en el navegador; <b>[[Skip This Version]]</b> deja de proponerla.'),
    Fig("menu_view", "Menú de elección del idioma de la interfaz."),
    H3("Atajos de teclado"),
    Keys([("Espacio", "Reproducir / pausa"), ("Inicio / Fin", "Ir al principio / al final"), ("L", "Bucle"),
          ('← / → (Mayús: 1 s)', 'Imagen anterior / siguiente, con su sonido'), ("1 / 2 / 3 / 4", "Velocidad: 1×, ¾×, ½×, ¼×"), ("Z", "Zoom sobre la selección"),
          ("Mayús+I / Mayús+O", "Ir al punto In / Out"), ("Ctrl + rueda", "Zoom alrededor del puntero del ratón"),
          ("Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W", "Proyecto nuevo / abrir / guardar / cerrar"),
          ("Ctrl+Z / Ctrl+Y", "Deshacer / rehacer"), ("F1", "Esta guía")],
         head=("Teclas", "Acción"), col=33),
]),
("13", 'Sus propias bocas', 'Mostrar sus propios dibujos de boca mientras ajusta la sincronización.', [
    P('Arriba de la lista de voces, elija el juego de bocas mostrado para la imagen del cursor. Además de los cuatro juegos de Papagayo, puede añadir los suyos. Las bocas son solo una <b>vista previa</b>: la exportación contiene los nombres de las formas de boca, y el aspecto final lo da el programa de animación (en xLights, el modelo de cara).'),
    Fig("mouth_shapes", 'Las 10 formas de boca (aquí el juego «Preston Blair»).'),
    Steps('<b>[[View]] → [[Mouth Sets]] → [[Create a Mouth Set Template...]]</b>: una carpeta con las 10 imágenes de «[[Mouth 1]]» y una guía.',
          'Sustituya cada imagen por su dibujo <b>conservando su nombre</b> (PNG o JPG, todas del mismo tamaño, cuadradas si es posible).',
          'Dé a la carpeta el nombre de su juego.',
          '<b>[[View]] → [[Mouth Sets]] → [[Add a Mouth Set...]]</b> y elija la carpeta. El juego aparece en la lista y se conserva para la próxima vez.'),
    Keys2([('AI', 'A, I (casa, mi)'),
          ('E', 'E (mesa)'),
          ('O', 'O (todo)'),
          ('U', 'U (luna)'),
          ('WQ', 'W, UE (bueno)'),
          ('MBP', 'M, B, P: labios cerrados'),
          ('FV', 'F, V: dientes sobre el labio'),
          ('L', 'L: lengua tras los dientes'),
          ('etc', 'las demás consonantes'),
          ('rest', 'boca en reposo')],
         head=('Imagen', 'Sonidos'), col=24),
    Warn('Imágenes que faltan', 'Una carpeta sin alguna de las 10 imágenes se rechaza, y se indican los nombres que faltan. Las imágenes se quedan en su carpeta: un dibujo retocado se vuelve a leer en el siguiente inicio. Un clic derecho en la boca abre el mismo menú.'),
]),
]
