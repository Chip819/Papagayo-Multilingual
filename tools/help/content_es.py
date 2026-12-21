TITLE = "Tutorial de Papagayo"
INTRO = ("Papagayo sincroniza los labios de un personaje con una voz grabada: usted le da un sonido y el texto hablado, "
         "y él divide el texto en <i>bocas</i> (fonemas) y las coloca en la línea de tiempo. Después ajusta la "
         "sincronización con el ratón y exporta el resultado a su programa de animación o a xLights. Este tutorial "
         "presenta todas las funciones, en el orden en que se usan.")

CHAPTERS = [
("ventana", "1. La ventana de Papagayo", """
{img:main_numbered|La ventana principal con un proyecto abierto}
<ol>
<li><b>Los menús</b>: [[File]], [[Edit]], [[View]], [[Playback]], [[Help]].</li>
<li><b>La barra de herramientas</b>: archivo, reproducción, zoom y selección (ver el capítulo 7).</li>
<li><b>La línea de tiempo</b>: la onda del sonido, la regla en fotogramas, las <span style="color:#5a9a2a">frases en verde</span>,
las <span style="color:#c77a20">palabras en naranja</span> y las <span style="color:#b0507a">bocas en rosa</span>.</li>
<li><b>La boca</b> del fotograma donde está el cursor.</li>
<li><b>El juego de bocas</b> usado para la vista previa.</li>
<li><b>El nombre de la voz</b>.</li>
<li><b>La vista general de toda la canción</b>, con el cursor rojo y la selección.</li>
<li><b>El texto hablado</b> de la voz.</li>
<li><b>El idioma de desglose</b> de la voz y el botón [[Breakdown]].</li>
<li><b>La exportación</b>: el formato y el botón [[Export...]].</li>
<li><b>La lista de voces</b> del proyecto.</li>
<li><b>Los fotogramas por segundo</b> (FPS) del proyecto.</li>
</ol>
"""),

("abrir", "2. Abrir un sonido o un proyecto", """
<p>Use [[File]] → [[Open]] (Ctrl+O), o simplemente arrastre un archivo a la ventana. Papagayo lee sonidos <b>WAV</b>,
<b>AIFF</b> y <b>MP3</b>, y sus propios proyectos <b>.pgo</b>.</p>
<p>Al abrir una <b>canción</b> (y no un proyecto .pgo), Papagayo pregunta primero las <b>imágenes por segundo</b> del proyecto nuevo, con las opciones habituales: 20 o 40 para xLights (intervalo de 50 ms o 25 ms), 24 para cine, 25 o 30 para vídeo… Se propone la última elección. Luego ofrece <b>guardar el proyecto</b> enseguida, junto a la canción y con el mismo nombre. <b>Cancelar</b> en la primera pregunta no abre nada.</p>
<p>Para empezar un proyecto nuevo, use [[File]] → [[New Project...]] (Ctrl+N) y elija la canción: siguen las preguntas de arriba. Después de guardar, Papagayo propone abrir un <b>archivo de letra</b> (.txt, una frase por línea): su texto va directamente a la voz.</p>
{img:new_fps|La pregunta de las imágenes por segundo de un proyecto nuevo}
{img:menu_file|El menú Archivo y sus proyectos recientes}
<ul>
<li>[[Open Recent]]: los 10 últimos proyectos. Un proyecto que no se encuentra aparece en gris; [[Clear List]] vacía la lista.</li>
<li>[[Open Project Folder]]: abre la carpeta del proyecto en el Explorador, con el archivo .pgo seleccionado.
El mismo botón está a la derecha de [[Save]] en la barra de herramientas.</li>
<li>[[Close]] (Ctrl+W): cierra el proyecto (Papagayo ofrece guardar los cambios).</li>
</ul>
<h3>Un sonido movido o renombrado</h3>
<p>Si el sonido de un proyecto ya no está en su sitio, Papagayo lo busca junto al proyecto, en sus subcarpetas y en la
carpeta superior. Si lo encuentra, le propone usarlo; si no, [[Locate...]] le permite elegirlo.
Guarde después el proyecto para conservar la nueva ubicación.</p>
{img:relink|El sonido se encontró en otro lugar}
<p class="tip">Cada canción se vuelve a abrir con el mismo zoom y en el mismo lugar que al cerrarla.
La primera vez se muestra la onda completa.</p>
"""),

("texto", "3. El texto y el desglose", """
<p>Escriba lo que dice la voz en [[Spoken text:]]. <b>Cada línea se convierte en una frase</b> (en verde). Papagayo
divide enseguida cada palabra en bocas, en el idioma elegido debajo del texto.</p>
{img:bottom_row|El idioma de desglose, el botón Desglosar y la exportación}
{img:voice_languages|Los idiomas de desglose}
<ul>
<li><b>English</b>: con un diccionario de pronunciación de más de 100 000 palabras.</li>
<li><b>Français</b>: con reglas de lectura, incluidas las <b>liaisons</b> («les‿amis» añade una z a «les»).</li>
<li><b>Español</b> e <b>Italiano</b>: con reglas de lectura (estos idiomas se leen como se escriben).</li>
</ul>
<p>Cambiar el texto no mueve lo que ya está sincronizado: solo se rehacen las frases que cambiaron.
El botón [[Breakdown]] vuelve a calcular toda la voz (se pierde la sincronización ajustada a mano).</p>
{img:waveform|Frases, palabras y bocas en la línea de tiempo}
"""),

("sincronizacion", "4. Ajustar la sincronización", """
<h3>La sincronización automática</h3>
<p>El botón [[Synchronize With the Sound...]] (junto a [[Breakdown]], también en el menú [[Edit]]) escucha la canción y coloca solo las frases, las palabras y las bocas donde se oyen. Funciona en inglés, francés, español e italiano, según el idioma de la voz (abajo a la izquierda).</p>
<ul>
<li>Antes de empezar, Papagayo avisa de que la sincronización hecha se reemplazará (la pregunta se puede desactivar: [[Ask Before Synchronizing]], menú [[Edit]]).</li>
<li>La primera vez para un idioma, Papagayo propone descargar su modelo de reconocimiento de voz (unos 40 MB, una sola vez). Sin Internet, descárguelo en otro lugar y elija [[I Already Have the .zip File...]].</li>
<li>Con una selección In/Out, solo se sincronizan las frases de la selección.</li>
<li>Las palabras que Papagayo no reconoció se colocan entre sus vecinas y quedan <b>rodeadas de rojo</b>: revíselas y muévalas si hace falta (el rojo desaparece en cuanto se mueven).</li>
<li>Ctrl+Z deshace toda la sincronización.</li>
<li>Con música, el resultado es menos preciso: una pista de la voz sola da los mejores resultados. Marque [[Isolate the voice first (song with music; takes a while the first time)]] en el aviso (o [[Isolate the Voice Before Synchronizing]], menú [[Edit]]): Papagayo quita primero la música, con el modelo gratuito de aislamiento de voz de Ultimate Vocal Remover (64 MB, se descarga una vez). En una tarjeta gráfica (DirectX 12: NVIDIA, AMD, Intel) tarda de unos segundos a uno o dos minutos; solo con el procesador, varios minutos; la ventana indica dónde se calcula y el tiempo restante; después la voz se guarda junto a la canción (<i>canción (voz).wav</i>) y las veces siguientes son inmediatas. El proyecto conserva la canción real.</li>
</ul>
{img:autosync_warning|El aviso antes de sincronizar}
{img:autosync_model|La primera vez: el modelo del idioma}
{img:autosync_result|El resultado}
{img:autosync_waveform|Las palabras no reconocidas, rodeadas de rojo}
<h3>Ajustar a mano</h3>
<p>Arrastre frases, palabras y bocas con el ratón para colocarlas exactamente sobre el sonido.
Al pasar el ratón sobre una frase o una palabra, <b>la parte que agarraría un clic se oscurece</b>:</p>
{img:hover_start|El inicio: se estira}
{img:hover_middle|El centro: se mueve todo}
{img:hover_end|El final: se estira}
<ul>
<li>Mover una <b>frase</b> también mueve sus palabras y bocas; estirar una frase las vuelve a repartir.</li>
<li>Mover una <b>palabra</b> mueve sus bocas; una <b>boca</b> se mueve sola.</li>
<li>Cerca del borde de la ventana, la onda se desplaza sola mientras arrastra.</li>
<li>La <b>mitad superior de una palabra</b> siempre la mueve entera, incluso una corta; su mitad inferior estira sus bordes.</li>
<li>Mientras se sujeta una frase, dos finas <b>líneas verde oscuro</b> bajan desde sus extremos hasta el fondo de la onda (encima de las bocas), para alinearla con el sonido.</li>
<li>Mientras arrastra, <b>el cursor se queda en su sitio</b>, sin sonido: colóquelo primero en el lugar correcto y luego lleve la palabra hasta él.</li>
<li>Si los puntos In y Out están justo en los bordes de las palabras, estirar la primera o la última palabra <b>lleva la selección con ella</b>.</li>
<li><b>Doble clic</b> en una frase, palabra o boca: Papagayo la reproduce y luego vuelve a poner el cursor en su inicio.</li>
</ul>
<p>Después de mover una frase, Papagayo pregunta si está de acuerdo; <b>No</b> lo deja todo como estaba.
Esta pregunta se puede desactivar (casilla de abajo) y volver a activar con [[Edit]] → [[Ask Before Moving a Phrase]].</p>
<h3>Los candados</h3>
<p>Sincronizada o colocada a mano, una frase puede bloquearse: clic derecho en ella → [[Lock This Phrase]] (o [[Edit]] → [[Lock the Phrases of the Selection]], Ctrl+L, para la selección In/Out; [[Unlock the Phrases of the Selection]], Ctrl+Mayús+L, los quita): aparece un candado al final de la frase y ya nada se mueve en ella. Mientras una frase esté bloqueada, no se puede sincronizar: [[Unlock All Phrases]] quita los candados, y [[Breakdown]] también. Los candados se guardan con el proyecto.</p>
{img:question_phrase|La pregunta después de mover una frase}
"""),

("palabra", "5. Corregir una palabra", """
<p>Haga <b>clic derecho en una palabra</b> (en naranja) en la línea de tiempo:</p>
{img:word_dialog|La ventana de la palabra}
<ul>
<li>Corrija la ortografía en [[Word:]]: sus bocas se recalculan mientras escribe. La palabra también cambia en la
frase verde y en el texto hablado, <b>sin mover nada</b>.</li>
<li>Ajuste las bocas con los botones (AI, O, E, U, L, WQ, MBP, FV, etc, rest) o en el campo. Un botón pone su boca en la posición del cursor (o en lugar de la boca seleccionada).</li>
<li>Marque <b>Recordar…</b> para guardar esta pronunciación en su diccionario personal: se usará para esta palabra
en todos sus proyectos.</li>
</ul>
"""),

("diccionario", "6. El diccionario personal", """
<p>[[Edit]] → [[Personal Dictionary...]] muestra sus propias pronunciaciones. Tienen prioridad sobre el desglose
automático, en todos los proyectos, para el idioma indicado.</p>
{img:dictionary|El diccionario personal}
<p>Añada, cambie o quite palabras y pulse OK. La casilla de abajo aplica los cambios al proyecto abierto enseguida.</p>
<p>Los <b>mismos botones de bocas</b> que en la ventana de la palabra están bajo la lista: un clic pone la boca en la casilla [[Mouths]] de la palabra elegida, en la posición del cursor. Al escribir una palabra nueva, se proponen sus bocas, listas para ajustar.</p>
"""),

("escuchar", "7. Escuchar", """
{img:toolbar_groups|La barra de herramientas}
<p><b>A</b>: abrir, guardar, abrir la carpeta del proyecto. <b>B</b>: la reproducción. <b>C</b>: el zoom.
<b>D</b>: la selección (capítulo 8).</p>
<table>
<tr><td class="key">[[Go to Start]]</td><td class="what">El cursor al inicio (tecla Inicio).</td></tr>
<tr><td class="key">[[Play]]</td><td class="what">Reproduce desde el punto In (o el inicio) hasta el punto Out (o el final).</td></tr>
<tr><td class="key">[[Pause]]</td><td class="what">Pausa; el botón queda pulsado. Otro clic reanuda en el mismo lugar.</td></tr>
<tr><td class="key">[[Stop]]</td><td class="what">Detiene la reproducción.</td></tr>
<tr><td class="key">[[Go to End]]</td><td class="what">El cursor al final (tecla Fin).</td></tr>
<tr><td class="key">[[Loop Selection]]</td><td class="what">Repite la selección sin parar (tecla L); el icono se vuelve verde.</td></tr>
<tr><td class="key">1× ▾</td><td class="what">La velocidad: 1, ¾, ½ o ¼ (el sonido ralentizado conserva su tono).</td></tr>
</table>
<p><b>Un clic en la onda</b> (fuera de las frases, palabras y bocas) coloca allí el cursor, y [[Play]] arranca desde ahí. <b>Haga clic y arrastre</b> para oír el sonido bajo el ratón; al soltar, el cursor vuelve al lugar del clic.</p>
<p>La <b>barra espaciadora</b> funciona como [[Pause]]: pausa, y al pulsarla de nuevo arranca donde se detuvo el cursor (o desde el lugar del clic; tras [[Stop]], desde el punto In).
Los mismos comandos están en el menú [[Playback]].</p>
{img:menu_playback|El menú Reproducción y sus atajos}
"""),

("seleccion", "8. La selección In / Out", """
<p>La <b>regla</b> en la parte superior de la línea de tiempo sirve para elegir la parte en la que trabaja:</p>
<ul>
<li><b>Arrastre</b> en la regla para seleccionar (en azul); un <b>clic</b> pone el punto In,
<b>Mayús+clic</b> el punto Out.</li>
<li>Un segundo <b>clic</b>, a la derecha del punto In, pone el punto Out en ese lugar. Una vez puestos In y Out, los demás clics en la regla ya no cambian nada (clic derecho → [[Clear Selection]] para empezar de nuevo).</li>
<li>Un <b>doble clic</b> dentro de la selección (en la regla, o en la onda entre las cajas) hace zoom sobre ella.</li>
<li>Los números de la regla son <b>números de fotograma</b> (desde 1). [[View]] → [[Ruler in Minutes:Seconds]] muestra tiempos en su lugar (donde empieza cada fotograma).</li>
<li>Arrastre las pequeñas banderas azules para ajustar In y Out.</li>
<li>La reproducción se queda entonces en la selección (y se repite si la repetición está activada).</li>
</ul>
{img:ruler_selection|Una selección en la regla}
<p><b>Clic derecho en la regla</b>: poner o quitar los puntos, borrar la selección.</p>
{img:menu_ruler|El menú de la regla}
<p>Los botones <b>D</b> de la barra: [[Go to In Point]] (Mayús+I), [[Zoom to Selection]] (Z) e
[[Go to Out Point]] (Mayús+O). Un <b>clic derecho en [[Zoom to Selection]]</b> también permite borrar la selección.
Todas estas acciones se deshacen con Ctrl+Z.</p>
{img:menu_zoomsel|Clic derecho en el botón de zoom a la selección}
"""),

("zoom", "9. Zoom y desplazamiento", """
<ul>
<li>Los botones <b>C</b>: [[Zoom In]], [[Zoom Out]], [[Normal Zoom]] y [[Whole Waveform]] (toda la canción en la ventana).</li>
<li><b>Ctrl + rueda del ratón</b> sobre la onda: zoom alrededor del ratón.</li>
<li>[[Zoom to Selection]] (Z): la selección llena la ventana.</li>
</ul>
<p><b>La vista general de toda la canción</b>, a la derecha del nombre de la voz, muestra la onda completa con una escala
en segundos, el cursor rojo, la selección y un marco azul: la parte visible en la ventana grande.
<b>Arrastre este marco</b> para moverse por la canción.</p>
{img:overview|La vista general y el marco de la parte visible}
"""),

("voces", "10. Varias voces", """
<p>Un proyecto puede tener varias voces (por ejemplo, un diálogo entre dos personajes).
Cada voz tiene su nombre, su texto, su idioma de desglose y su propia sincronización.</p>
{img:voices|La lista de voces}
<p>[[New]] añade una voz (Papagayo pide entonces su texto: [[Open a lyrics file (.txt)...]], [[Copy the text of the voice:]] otra voz que ya tiene texto, con su idioma, o [[Leave it empty (type it later)]]), [[Delete]] quita la seleccionada. Haga clic en una voz para mostrarla. [[Clone]] hace una copia de la voz seleccionada (texto, frases, palabras, bocas y sus posiciones), justo después de ella; [[Delete]] pide confirmación antes de quitar una voz.</p>
"""),

("exportar", "11. Fotogramas por segundo y exportación", """
<p>El campo <b>FPS</b> (arriba a la derecha) indica el número de fotogramas por segundo. Al cambiarlo, Papagayo propone
<b>convertir la sincronización</b> (todo queda en el mismo momento del sonido, recomendado) o mantener los números de fotograma.</p>
{img:fps_question|Cambiar los fotogramas por segundo}
<p>Para exportar, elija el formato debajo del texto y luego [[Export...]]. <b>xLights</b> lee directamente el archivo .pgo.</p>
<p class="tip">Para xLights: elija <b>20 FPS</b> para una secuencia de 50 ms, o <b>40 FPS</b> para una secuencia de 25 ms.
Así las bocas caen exactamente en las casillas de la secuencia.</p>
"""),

("deshacer", "12. Deshacer, guardar, idioma y atajos", """
<p>Todo se deshace con [[Edit]] → [[Undo]] (Ctrl+Z) y se rehace con Ctrl+Y: texto, sincronización, palabras,
puntos In/Out, fotogramas por segundo. El menú indica lo que se deshará.</p>
{img:menu_edit|El menú Editar}
<p>[[Save]] (Ctrl+S) guarda el proyecto; un asterisco * en el título de la ventana indica cambios sin guardar.</p>
<p>[[File]] → [[Auto-Save Every 5 Minutes]] (activado por defecto): cada 5 minutos, un proyecto con cambios sin guardar se guarda solo; un breve mensaje en la barra de estado, abajo de la ventana, lo indica. Un proyecto nuevo que nunca se ha guardado no se toca: guárdelo una primera vez con [[Save]].</p>
<h3>El idioma de la interfaz</h3>
<p>[[View]] → [[Interface Language]]: automático (el idioma de Windows) o uno de los 8 idiomas.
El cambio es inmediato. Al pasar el ratón sobre un idioma, su nombre aparece en el idioma actual.
Este tutorial sigue el idioma de la interfaz.</p>
{img:menu_view|El idioma de la interfaz}
<h3>Atajos de teclado</h3>
<table>
<tr><td class="key">Espacio</td><td class="what">Reproducir / pausa</td></tr>
<tr><td class="key">Inicio / Fin</td><td class="what">Ir al inicio / al final</td></tr>
<tr><td class="key">L</td><td class="what">Repetición</td></tr>
<tr><td class="key">1 2 3 4</td><td class="what">Velocidad de reproducción: 1×, ¾×, ½×, ¼×</td></tr>
<tr><td class="key">Z</td><td class="what">Zoom a la selección</td></tr>
<tr><td class="key">Mayús+I / Mayús+O</td><td class="what">Ir al punto In / Out</td></tr>
<tr><td class="key">Ctrl + rueda</td><td class="what">Zoom alrededor del ratón</td></tr>
<tr><td class="key">Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W</td><td class="what">Proyecto nuevo / Abrir / Guardar / Cerrar</td></tr>
<tr><td class="key">Ctrl+Z / Ctrl+Y</td><td class="what">Deshacer / Rehacer</td></tr>
<tr><td class="key">F1</td><td class="what">Este tutorial</td></tr>
</table>
"""),
]
