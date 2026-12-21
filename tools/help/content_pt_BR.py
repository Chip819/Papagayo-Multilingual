TITLE = "Tutorial do Papagayo"
INTRO = ("O Papagayo sincroniza os lábios de um personagem com uma voz gravada: você fornece um som e o texto falado, e ele "
         "divide o texto em <i>bocas</i> (fonemas) e as coloca na linha do tempo. Depois você ajusta a sincronia com o mouse "
         "e exporta o resultado para o seu programa de animação ou para o xLights. Este tutorial apresenta todas as "
         "funções, na ordem em que são usadas.")

CHAPTERS = [
("janela", "1. A janela do Papagayo", """
{img:main_numbered|A janela principal com um projeto aberto}
<ol>
<li><b>Os menus</b>: [[File]], [[Edit]], [[View]], [[Playback]], [[Help]].</li>
<li><b>A barra de ferramentas</b>: arquivo, reprodução, zoom e seleção (veja o capítulo 7).</li>
<li><b>A linha do tempo</b>: a onda do som, a régua em quadros, as <span style="color:#5a9a2a">frases em verde</span>,
as <span style="color:#c77a20">palavras em laranja</span> e as <span style="color:#b0507a">bocas em rosa</span>.</li>
<li><b>A boca</b> do quadro onde está o cursor.</li>
<li><b>O conjunto de bocas</b> usado na pré-visualização.</li>
<li><b>O nome da voz</b>.</li>
<li><b>A visão geral da música inteira</b>, com o cursor vermelho e a seleção.</li>
<li><b>O texto falado</b> da voz.</li>
<li><b>O idioma de decomposição</b> da voz e o botão [[Breakdown]].</li>
<li><b>A exportação</b>: o formato e o botão [[Export...]].</li>
<li><b>A lista de vozes</b> do projeto.</li>
<li><b>Os quadros por segundo</b> (FPS) do projeto.</li>
</ol>
"""),

("abrir", "2. Abrir um som ou um projeto", """
<p>Use [[File]] → [[Open]] (Ctrl+O), ou simplesmente arraste um arquivo para a janela. O Papagayo lê sons <b>WAV</b>,
<b>AIFF</b> e <b>MP3</b>, e os seus próprios projetos <b>.pgo</b>.</p>
<p>Ao abrir uma <b>música</b> (e não um projeto .pgo), o Papagayo pergunta primeiro os <b>quadros por segundo</b> do novo projeto, com as opções habituais: 20 ou 40 para xLights (intervalo de 50 ms ou 25 ms), 24 para cinema, 25 ou 30 para vídeo… A última escolha é proposta. Depois ele oferece <b>salvar o projeto</b> na hora, ao lado da música e com o mesmo nome. <b>Cancelar</b> na primeira pergunta não abre nada.</p>
<p>Para começar um novo projeto, use [[File]] → [[New Project...]] (Ctrl+N) e escolha a música: as perguntas acima vêm em seguida. Depois de salvar, o Papagayo oferece abrir um <b>arquivo de letra</b> (.txt, uma frase por linha): o texto vai direto para a voz.</p>
{img:new_fps|A pergunta dos quadros por segundo de um novo projeto}
{img:menu_file|O menu Arquivo e os projetos recentes}
<ul>
<li>[[Open Recent]]: os 10 últimos projetos. Um projeto não encontrado aparece em cinza; [[Clear List]] esvazia a lista.</li>
<li>[[Open Project Folder]]: abre a pasta do projeto no Explorador, com o arquivo .pgo selecionado.
O mesmo botão fica à direita de [[Save]] na barra de ferramentas.</li>
<li>[[Close]] (Ctrl+W): fecha o projeto (o Papagayo oferece salvar as alterações).</li>
</ul>
<h3>Um som movido ou renomeado</h3>
<p>Se o som de um projeto não está mais no lugar, o Papagayo o procura ao lado do projeto, nas subpastas e na pasta
acima. Se o encontra, sugere usá-lo; senão, [[Locate...]] permite escolhê-lo.
Depois salve o projeto para manter o novo local.</p>
{img:relink|O som foi encontrado em outro lugar}
<p class="tip">Cada música abre de novo com o mesmo zoom e no mesmo ponto em que foi fechada da última vez.
Na primeira vez, a onda inteira é exibida.</p>
"""),

("texto", "3. O texto e a decomposição", """
<p>Digite o que a voz diz em [[Spoken text:]]. <b>Cada linha vira uma frase</b> (em verde). O Papagayo divide na hora
cada palavra em bocas, no idioma escolhido abaixo do texto.</p>
{img:bottom_row|O idioma de decomposição, o botão Decompor e a exportação}
{img:voice_languages|Os idiomas de decomposição}
<ul>
<li><b>English</b>: com um dicionário de pronúncia de mais de 100.000 palavras.</li>
<li><b>Français</b>: com regras de leitura, incluindo as <b>liaisons</b> (“les‿amis” acrescenta um z a “les”).</li>
<li><b>Español</b> e <b>Italiano</b>: com regras de leitura (esses idiomas são lidos como são escritos).</li>
</ul>
<p>Alterar o texto não move o que já está sincronizado: só as frases alteradas são refeitas.
O botão [[Breakdown]] recalcula a voz inteira (a sincronia ajustada à mão se perde).</p>
{img:waveform|Frases, palavras e bocas na linha do tempo}
"""),

("sincronia", "4. Ajustar a sincronia", """
<h3>A sincronização automática</h3>
<p>O botão [[Synchronize With the Sound...]] (ao lado de [[Breakdown]], também no menu [[Edit]]) escuta a música e posiciona sozinho as frases, as palavras e as bocas onde elas são ouvidas. Funciona em inglês, francês, espanhol e italiano, conforme o idioma da voz (embaixo à esquerda).</p>
<ul>
<li>Antes de começar, o Papagayo avisa que o ajuste já feito será substituído (a pergunta pode ser desativada: [[Ask Before Synchronizing]], menu [[Edit]]).</li>
<li>Na primeira vez para um idioma, o Papagayo oferece baixar o modelo de reconhecimento de voz dele (cerca de 40 MB, uma única vez). Sem Internet, baixe-o em outro lugar e escolha [[I Already Have the .zip File...]].</li>
<li>Com uma seleção In/Out, só as frases da seleção são sincronizadas.</li>
<li>As palavras que o Papagayo não reconheceu ficam entre as vizinhas e <b>contornadas de vermelho</b>: confira-as e mova-as se precisar (o vermelho some assim que são movidas).</li>
<li>Ctrl+Z desfaz toda a sincronização.</li>
<li>Com música, o resultado é menos preciso: uma faixa só com a voz dá os melhores resultados. Marque [[Isolate the voice first (song with music; takes a while the first time)]] no aviso (ou [[Isolate the Voice Before Synchronizing]], menu [[Edit]]): o Papagayo tira primeiro o instrumental, com o modelo gratuito de isolamento de voz do Ultimate Vocal Remover (64 MB, baixado uma vez). Numa placa de vídeo (DirectX 12: NVIDIA, AMD, Intel) leva de alguns segundos a um ou dois minutos; só com o processador, vários minutos; a janela mostra onde é feito o cálculo e o tempo restante; depois a voz fica guardada ao lado da música (<i>música (voz).wav</i>) e as vezes seguintes são imediatas. O projeto mantém a música real.</li>
</ul>
{img:autosync_warning|O aviso antes de sincronizar}
{img:autosync_model|Na primeira vez: o modelo do idioma}
{img:autosync_result|O resultado}
{img:autosync_waveform|As palavras não reconhecidas, contornadas de vermelho}
<h3>Ajustar à mão</h3>
<p>Arraste frases, palavras e bocas com o mouse para colocá-las exatamente sobre o som.
Ao passar o mouse sobre uma frase ou palavra, <b>a parte que um clique pegaria fica mais escura</b>:</p>
{img:hover_start|O início: estica}
{img:hover_middle|O meio: move tudo}
{img:hover_end|O fim: estica}
<ul>
<li>Mover uma <b>frase</b> move também as suas palavras e bocas; esticar uma frase as redistribui.</li>
<li>Mover uma <b>palavra</b> move as suas bocas; uma <b>boca</b> se move sozinha.</li>
<li>Perto da borda da janela, a onda rola sozinha enquanto você arrasta.</li>
<li>A <b>metade de cima de uma palavra</b> sempre a move inteira, mesmo uma curta; a metade de baixo estica as bordas.</li>
<li>Enquanto uma frase está presa, duas finas <b>linhas verde-escuras</b> descem das pontas até a parte de baixo da onda (acima das bocas), para alinhá-la ao som.</li>
<li>Enquanto você arrasta, <b>o cursor fica no lugar</b>, sem som: coloque-o primeiro no ponto certo e depois leve a palavra até ele.</li>
<li>Se os pontos In e Out estão exatamente nas bordas das palavras, esticar a primeira ou a última palavra <b>leva a seleção junto</b>.</li>
<li><b>Clique duplo</b> numa frase, palavra ou boca: o Papagayo a reproduz e depois volta o cursor para o início dela.</li>
</ul>
<p>Depois de mover uma frase, o Papagayo pergunta se você concorda; <b>Não</b> volta tudo como estava.
Esta pergunta pode ser desativada (caixa embaixo) e reativada em [[Edit]] → [[Ask Before Moving a Phrase]].</p>
<h3>Cadeados</h3>
<p>Sincronizada ou posicionada à mão, uma frase pode ser travada: clique direito nela → [[Lock This Phrase]] (ou [[Edit]] → [[Lock the Phrases of the Selection]], Ctrl+L, para a seleção In/Out; [[Unlock the Phrases of the Selection]], Ctrl+Shift+L, os remove): um cadeado aparece no fim da frase e nada nela se move mais. Enquanto uma frase estiver travada, a sincronização não é possível: [[Unlock All Phrases]] remove os cadeados, e [[Breakdown]] também. Os cadeados são salvos com o projeto.</p>
{img:question_phrase|A pergunta depois de mover uma frase}
"""),

("palavra", "5. Corrigir uma palavra", """
<p>Clique com o <b>botão direito numa palavra</b> (em laranja) na linha do tempo:</p>
{img:word_dialog|A janela da palavra}
<ul>
<li>Corrija a grafia em [[Word:]]: as bocas são recalculadas enquanto você digita. A palavra também muda na frase
verde e no texto falado, <b>sem mover nada</b>.</li>
<li>Ajuste as bocas com os botões (AI, O, E, U, L, WQ, MBP, FV, etc, rest) ou no campo. Um botão coloca sua boca na posição do cursor (ou no lugar da boca selecionada).</li>
<li>Marque <b>Lembrar…</b> para guardar esta pronúncia no seu dicionário pessoal: ela será usada para esta palavra
em todos os seus projetos.</li>
</ul>
"""),

("dicionario", "6. O dicionário pessoal", """
<p>[[Edit]] → [[Personal Dictionary...]] mostra as suas próprias pronúncias. Elas têm prioridade sobre a decomposição
automática, em todos os projetos, para o idioma indicado.</p>
{img:dictionary|O dicionário pessoal}
<p>Adicione, altere ou remova palavras e clique em OK. A caixa embaixo aplica as alterações ao projeto aberto na hora.</p>
<p>Os <b>mesmos botões de bocas</b> da janela da palavra ficam sob a lista: um clique coloca a boca na casa [[Mouths]] da palavra escolhida, na posição do cursor. Ao digitar uma palavra nova, suas bocas são propostas, prontas para ajustar.</p>
"""),

("ouvir", "7. Ouvir", """
{img:toolbar_groups|A barra de ferramentas}
<p><b>A</b>: abrir, salvar, abrir a pasta do projeto. <b>B</b>: a reprodução. <b>C</b>: o zoom.
<b>D</b>: a seleção (capítulo 8).</p>
<table>
<tr><td class="key">[[Go to Start]]</td><td class="what">O cursor no início (tecla Home).</td></tr>
<tr><td class="key">[[Play]]</td><td class="what">Reproduz do ponto In (ou do início) até o ponto Out (ou o fim).</td></tr>
<tr><td class="key">[[Pause]]</td><td class="what">Pausa; o botão fica pressionado. Outro clique retoma do mesmo ponto.</td></tr>
<tr><td class="key">[[Stop]]</td><td class="what">Para a reprodução.</td></tr>
<tr><td class="key">[[Go to End]]</td><td class="what">O cursor no fim (tecla End).</td></tr>
<tr><td class="key">[[Loop Selection]]</td><td class="what">Repete a seleção sem parar (tecla L); o ícone fica verde.</td></tr>
<tr><td class="key">1× ▾</td><td class="what">A velocidade: 1, ¾, ½ ou ¼ (o som desacelerado mantém o tom).</td></tr>
</table>
<p><b>Um clique na onda</b> (fora das frases, palavras e bocas) coloca o cursor ali, e [[Play]] começa dali. <b>Clique e arraste</b> para ouvir o som sob o mouse; ao soltar, o cursor volta ao lugar do clique.</p>
<p>A <b>barra de espaço</b> funciona como [[Pause]]: pausa, e ao apertar de novo recomeça onde o cursor parou (ou do lugar clicado; depois de [[Stop]], do ponto In).
Os mesmos comandos estão no menu [[Playback]].</p>
{img:menu_playback|O menu Reprodução e os atalhos}
"""),

("selecao", "8. A seleção In / Out", """
<p>A <b>régua</b> no alto da linha do tempo serve para escolher a parte em que você trabalha:</p>
<ul>
<li><b>Arraste</b> na régua para selecionar (em azul); um <b>clique</b> define o ponto In,
<b>Shift+clique</b> o ponto Out.</li>
<li>Um segundo <b>clique</b>, à direita do ponto In, define ali o ponto Out. Depois de definidos In e Out, outros cliques na régua não mudam mais nada (clique direito → [[Clear Selection]] para recomeçar).</li>
<li>Um <b>clique duplo</b> dentro da seleção (na régua, ou na onda entre as caixas) dá zoom nela.</li>
<li>Os números da régua são <b>números de quadro</b> (a partir de 1). [[View]] → [[Ruler in Minutes:Seconds]] mostra tempos no lugar (onde cada quadro começa).</li>
<li>Arraste as pequenas bandeiras azuis para ajustar In e Out.</li>
<li>A reprodução fica então na seleção (e se repete se a repetição estiver ligada).</li>
</ul>
{img:ruler_selection|Uma seleção na régua}
<p><b>Botão direito na régua</b>: definir ou remover os pontos, limpar a seleção.</p>
{img:menu_ruler|O menu da régua}
<p>Os botões <b>D</b> da barra: [[Go to In Point]] (Shift+I), [[Zoom to Selection]] (Z) e
[[Go to Out Point]] (Shift+O). Um <b>clique direito em [[Zoom to Selection]]</b> também oferece limpar a seleção.
Todas essas ações podem ser desfeitas com Ctrl+Z.</p>
{img:menu_zoomsel|Clique direito no botão de zoom na seleção}
"""),

("zoom", "9. Zoom e navegação", """
<ul>
<li>Os botões <b>C</b>: [[Zoom In]], [[Zoom Out]], [[Normal Zoom]] e [[Whole Waveform]] (a música inteira na janela).</li>
<li><b>Ctrl + roda do mouse</b> sobre a onda: zoom em volta do mouse.</li>
<li>[[Zoom to Selection]] (Z): a seleção preenche a janela.</li>
</ul>
<p><b>A visão geral da música inteira</b>, à direita do nome da voz, mostra a onda inteira com uma escala em segundos,
o cursor vermelho, a seleção e uma moldura azul: a parte visível na janela grande.
<b>Arraste esta moldura</b> para se mover pela música.</p>
{img:overview|A visão geral e a moldura da parte visível}
"""),

("vozes", "10. Várias vozes", """
<p>Um projeto pode ter várias vozes (por exemplo, um diálogo entre dois personagens).
Cada voz tem o seu nome, o seu texto, o seu idioma de decomposição e a sua própria sincronia.</p>
{img:voices|A lista de vozes}
<p>[[New]] acrescenta uma voz (o Papagayo pede então o texto dela: [[Open a lyrics file (.txt)...]], [[Copy the text of the voice:]] outra voz que já tem texto, com o idioma dela, ou [[Leave it empty (type it later)]]), [[Delete]] remove a selecionada. Clique numa voz para exibi-la. [[Clone]] faz uma cópia da voz selecionada (texto, frases, palavras, bocas e suas posições), logo depois dela; [[Delete]] pede confirmação antes de remover uma voz.</p>
"""),

("exportar", "11. Quadros por segundo e exportação", """
<p>O campo <b>FPS</b> (no alto, à direita) indica o número de quadros por segundo. Ao alterá-lo, o Papagayo oferece
<b>converter a sincronia</b> (tudo fica no mesmo momento do som, recomendado) ou manter os números de quadro.</p>
{img:fps_question|Alterar os quadros por segundo}
<p>Para exportar, escolha o formato abaixo do texto e depois [[Export...]]. O <b>xLights</b> lê o arquivo .pgo diretamente.</p>
<p class="tip">Para o xLights: escolha <b>20 FPS</b> para uma sequência de 50 ms, ou <b>40 FPS</b> para uma sequência de 25 ms.
Assim as bocas caem exatamente nas células da sequência.</p>
"""),

("desfazer", "12. Desfazer, salvar, idioma e atalhos", """
<p>Tudo pode ser desfeito com [[Edit]] → [[Undo]] (Ctrl+Z) e refeito com Ctrl+Y: texto, sincronia, palavras,
pontos In/Out, quadros por segundo. O menu indica o que será desfeito.</p>
{img:menu_edit|O menu Editar}
<p>[[Save]] (Ctrl+S) salva o projeto; um asterisco * no título da janela indica alterações não salvas.</p>
<p>[[File]] → [[Auto-Save Every 5 Minutes]] (ativado por padrão): a cada 5 minutos, um projeto com alterações não salvas é salvo sozinho; uma breve mensagem na barra de status, na parte de baixo da janela, avisa. Um projeto novo que nunca foi salvo não é tocado: salve-o uma primeira vez com [[Save]].</p>
<h3>O idioma da interface</h3>
<p>[[View]] → [[Interface Language]]: automático (o idioma do Windows) ou um dos 8 idiomas.
A mudança é imediata. Ao passar o mouse sobre um idioma, o nome dele aparece no idioma atual.
Este tutorial acompanha o idioma da interface.</p>
{img:menu_view|O idioma da interface}
<h3>Atalhos de teclado</h3>
<table>
<tr><td class="key">Espaço</td><td class="what">Reproduzir / pausar</td></tr>
<tr><td class="key">Home / End</td><td class="what">Ir para o início / o fim</td></tr>
<tr><td class="key">L</td><td class="what">Repetição</td></tr>
<tr><td class="key">1 2 3 4</td><td class="what">Velocidade de reprodução: 1×, ¾×, ½×, ¼×</td></tr>
<tr><td class="key">Z</td><td class="what">Zoom na seleção</td></tr>
<tr><td class="key">Shift+I / Shift+O</td><td class="what">Ir para o ponto In / Out</td></tr>
<tr><td class="key">Ctrl + roda</td><td class="what">Zoom em volta do mouse</td></tr>
<tr><td class="key">Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W</td><td class="what">Novo projeto / Abrir / Salvar / Fechar</td></tr>
<tr><td class="key">Ctrl+Z / Ctrl+Y</td><td class="what">Desfazer / Refazer</td></tr>
<tr><td class="key">F1</td><td class="what">Este tutorial</td></tr>
</table>
"""),
]
