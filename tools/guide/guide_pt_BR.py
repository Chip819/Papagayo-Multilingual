from gen import *

STRINGS = dict(
    language="Português (Brasil)", guide="Guia do usuário", contents="Sumário", practical="Guia prático",
    cover_title="Guia do usuário",
    cover_sub="Sincronização dos lábios com a voz e exportação das animações",
    cover_text="Do arquivo de áudio e do texto ao ajuste preciso das formas de boca (visemas) na linha do tempo.",
    toc_sub="Clique em um capítulo para ir até ele.",
    toc=[("01", "A janela do Papagayo"), ("02", "Abrir um som ou um projeto"), ("03", "O texto e a decomposição"),
         ("04", "Ajustar a sincronização"), ("05", "Corrigir uma palavra"), ("06", "O dicionário pessoal"),
         ("07", "Ouvir"), ("08", "A seleção In / Out"), ("09", "Zoom e deslocamento"),
         ("10", "Várias vozes"), ("11", "Quadros por segundo e exportação"),
         ("12", "Desfazer, salvar, idioma e atalhos"),
         ("13", 'Suas próprias bocas')],
    quick_title="Seu primeiro projeto em 5 etapas",
    quick=[("Abrir o som", "Ctrl+O"), ("Digitar o texto", "Uma frase por linha"),
           ("Escolher o idioma", "Decomposição fonética"), ("Sincronizar", "Conferir as palavras"),
           ("Exportar", "Formato sob o texto")],
    quick_after="Depois da sincronização automática, confira as palavras não reconhecidas e ajuste-as à mão se for preciso.",
)

PAGES = [
("01", "A janela do Papagayo", "Os principais elementos da interface com um projeto aberto.", [
    Fig("main_numbered", "Janela principal com os elementos numerados de 1 a 12."),
    Legend(("Menus", "[[File]], [[Edit]], [[View]], [[Playback]], [[Help]]."),
           ("Barra de ferramentas", "Arquivo, reprodução, zoom e seleção."),
           ("Linha do tempo", "Forma de onda, régua em quadros, frases (verde), palavras (laranja), bocas (rosa)."),
           ("Forma de boca", "A do quadro onde está o cursor."),
           ("Conjunto de bocas", "Usado na pré-visualização."),
           ("Nome da voz", "Nome da voz ativa."),
           ("Visão geral da música", "Forma de onda, cursor vermelho e seleção."),
           ("Texto falado", "Texto da voz ativa."),
           ("Decomposição fonética", "Idioma de decomposição e botão “[[Breakdown]]”."),
           ("Exportação", "Formato e botão “[[Export...]]”."),
           ("Lista de vozes", "Todas as vozes do projeto."),
           ("Quadros por segundo", "Taxa do projeto (QPS / FPS).")),
    P('<b>Arraste as barras</b> entre a forma de onda e as áreas de baixo, e entre as áreas, para mudar seus tamanhos. A disposição fica guardada; <b>[[View]] → [[Reset the Layout]]</b> a restaura. A boca pode flutuar em sua própria janela: o botão no alto à direita, ou arraste o título; traga-a de volta ao lugar (ele fica azul) ou dê um clique duplo no título.'),
]),
("02", "Abrir um som ou um projeto", "Comece a partir de um arquivo de áudio ou de um projeto salvo.", [
    P("Use <b>[[File]] → [[Open]]</b> (Ctrl+O) ou arraste um arquivo para a janela. O Papagayo lê os arquivos de "
      "áudio <b>WAV, AIFF e MP3</b>, além dos próprios projetos <b>.pgo</b>. Ao abrir uma música (e não um .pgo), "
      "ele também pergunta a taxa de quadros e oferece salvar o novo projeto."),
    H3("Criar um novo projeto"),
    Side([Steps("Escolha <b>[[File]] → [[New Project...]]</b> (Ctrl+N) e depois a música.",
                "Informe o <b>número de quadros por segundo</b>. A última escolha é sugerida.",
                "Salve o projeto. O Papagayo sugere colocá-lo ao lado da música, com o mesmo nome.",
                "Se quiser, abra um <b>arquivo de letra</b> (.txt, uma frase por linha). "
                "O texto vai direto para a voz.")],
         Fig("new_fps", "Caixa de diálogo: quadros por segundo."), 54),
    Tip("Dica: escolher a taxa",
        "Para o xLights, <b>20 QPS</b> correspondem a um intervalo de 50 ms e <b>40 QPS</b> a 25 ms. "
        "Para cinema, escolha 24 QPS; para vídeo, 25 ou 30 QPS."),
    Warn("Cancelar", "Ao abrir uma música, se você clicar em <b>Cancelar</b> na primeira caixa de diálogo, nada é aberto."),
]),
("02", "Gerenciar os arquivos do projeto", "Projetos recentes e recuperação de um arquivo de áudio movido.", [
    Fig("menu_file", "Menu “[[File]]” e lista de projetos recentes."),
    Bullets("<b>[[Open Recent]]</b>: os 10 últimos projetos. Um projeto não encontrado fica cinza; "
            "“[[Clear List]]” apaga a lista.",
            "<b>[[Open Project Folder]]</b>: abre o Explorador com o arquivo .pgo selecionado. O mesmo botão fica à "
            "direita de “[[Save]]” na barra de ferramentas.",
            "<b>[[Close]] (Ctrl+W)</b>: fecha o projeto. Se houver alterações, o Papagayo oferece salvá-las.",
            '<b>Ao iniciar</b>, o Papagayo oferece abrir o último projeto salvo. Para desativar: “Não perguntar de novo”, ou <b>[[File]] → [[Offer the Last Project at Startup]]</b>.'),
    H3("Um arquivo de áudio movido ou renomeado"),
    P("Se o arquivo de áudio não estiver mais no lugar, o Papagayo o procura ao lado do projeto, nas subpastas e na "
      "pasta acima. Se o encontrar, sugere usá-lo; senão, escolha-o você mesmo. Salve o projeto para guardar o novo local."),
    Fig("relink", "O arquivo de áudio foi encontrado em outra pasta."),
    Tip("O zoom é lembrado", "Cada música reabre com o mesmo zoom e no mesmo lugar do último fechamento. Na primeira "
        "vez, toda a forma de onda é mostrada."),
]),
("03", "O texto e a decomposição", "Preparar o texto e determinar a sequência de formas de boca.", [
    Steps("Digite as falas do personagem em <b>[[Spoken text:]]</b>. Cada linha vira uma frase (em verde).",
          "Escolha o idioma de decomposição sob o texto. O Papagayo decompõe na hora as palavras em formas de boca "
          "conforme esse idioma."),
    Fig("bottom_row", "Idioma de decomposição, botão “[[Breakdown]]” e exportação."),
    H3("Os idiomas de decomposição"),
    Side([Defs(("English", "Dicionário de pronúncia com mais de 100 000 palavras."),
               ("Français", "Regras de leitura com as ligações (liaisons): “les‿amis” acrescenta o som [z]."),
               ("Español e Italiano", "Regras de leitura (esses idiomas se leem como se escrevem)."))],
         Fig("voice_languages", "Lista de idiomas."), 78),
    Fig("waveform", "Frases, palavras e formas de boca na linha do tempo."),
    Warn("Alterar o texto", "Alterar o texto não move o que já está posicionado: só as frases alteradas são "
         "recalculadas. O botão <b>[[Breakdown]]</b> recalcula a voz inteira; o ajuste manual é perdido."),
]),
("04", "Sincronização automática", "O Papagayo analisa o som para colocar as frases, as palavras e as formas de boca no momento certo.", [
    P("Clique em <b>[[Synchronize With the Sound...]]</b> (ao lado de “[[Breakdown]]” ou no menu “[[Edit]]”). Inglês, "
      "francês, espanhol e italiano são suportados, conforme o idioma da voz ativa."),
    Bullets("Antes de começar, o Papagayo avisa que a sincronização existente será substituída. Desative esse aviso "
            "em <b>[[Edit]] → [[Ask Before Synchronizing]]</b>.",
            "No primeiro uso de um idioma, é oferecido o download de um modelo de reconhecimento de fala "
            "(cerca de 40 MB, uma única vez). Sem Internet, baixe-o em outro lugar e escolha <b>[[I Already Have the .zip File...]]</b>.",
            "Com uma seleção In/Out, só as frases da seleção são sincronizadas.",
            "As palavras não reconhecidas são colocadas entre as vizinhas e circuladas de vermelho. Confira e mova-as "
            "se for preciso; o vermelho some assim que são movidas. <b>Ctrl+Z</b> desfaz toda a sincronização."),
    Figs(("autosync_warning", "Aviso antes de sincronizar.", 56),
         ("autosync_result", "Resultado da sincronização automática.", 44)),
    Fig("autosync_waveform", "Palavras não reconhecidas, circuladas de vermelho."),
    H3("Isolar a voz de uma música"),
    P("Para melhores resultados, use uma faixa só com a voz. Marque <b>Isolar primeiro a voz</b> no aviso, ou "
      "<b>[[Isolate the Voice Before Synchronizing]]</b> em “[[Edit]]”. O Papagayo retira a música com o modelo "
      "gratuito do Ultimate Vocal Remover (64 MB, baixado uma vez)."),
    P("Com uma placa de vídeo DirectX 12 (NVIDIA, AMD, Intel), leva de alguns segundos a um ou dois minutos; só com o "
      "processador, vários minutos. A janela indica o dispositivo usado e o tempo restante. A voz é guardada ao lado "
      "da música (música (voz).wav), para não repetir o isolamento. O projeto mantém a música original."),
]),
("04", "Ajustar a sincronização à mão", "Arraste as frases, as palavras e as formas de boca para encaixá-las com precisão no som.", [
    P("Quando o mouse passa sobre uma frase ou uma palavra, a parte que um clique pegaria fica mais escura."),
    Hover(("hover_start", "Início", "Arraste a borda esquerda para ajustar o início."),
          ("hover_middle", "Centro", "Arraste o centro para mover o elemento inteiro."),
          ("hover_end", "Fim", "Arraste a borda direita para ajustar o fim.")),
    H3("Regras de deslocamento"),
    Bullets("Mover uma frase move também suas palavras e formas de boca; esticá-la as redistribui. "
            "Mover uma palavra leva suas bocas junto; uma boca se move sozinha.",
            "Perto da borda da janela, a forma de onda rola sozinha enquanto você arrasta.",
            "Uma palavra segurada pelo meio se move inteira; segurada por uma borda, essa borda se estica. Uma palavra de só duas imagens não tem meio: a metade de cima a move, a metade de baixo estica suas bordas.",
            "Enquanto uma frase é segurada, duas linhas finas verde-escuras descem de suas pontas até a base da forma "
            "de onda, para alinhá-la ao som.",
            "Durante o arraste, o cursor fica parado, sem som: coloque-o antes no lugar certo e depois leve a palavra até ele.",
            "Se In e Out coincidem com as bordas das palavras, esticar a primeira ou a última palavra também muda a seleção.",
            "Um clique duplo em uma frase, uma palavra ou uma boca toca esse trecho e depois leva o cursor de volta ao início dele."),
    P('<b>Ctrl</b> ao encolher uma frase por uma borda: quando a palavra da borda está no mínimo, ela empurra as palavras seguintes (os silêncios se fecham, depois as palavras encolhem), até o mínimo da frase; as palavras empurradas ganham moldura vermelha. <b>[[View]] → [[Magnet]]</b> (tecla <b>M</b>): as bordas esticadas ou movidas grudam no ponto In, no ponto Out e no cursor de reprodução, e os pontos In e Out nas bordas das frases; segure <b>Alt</b> para arrastar sem o ímã.'),
]),
("04", "Travar as frases", "Confirmar as alterações e proteger a sincronização pronta.", [
    P("Depois de mover uma frase, o Papagayo pede confirmação. <b>Não</b> põe tudo de volta. Desative a pergunta com "
      "a caixa de baixo, ou reative-a em <b>[[Edit]] → [[Ask Before Moving a Phrase]]</b>."),
    Fig("question_phrase", "Confirmação depois de mover ou redimensionar uma frase."),
    Bullets("Clique direito em uma frase sincronizada ou ajustada à mão → <b>[[Lock This Phrase]]</b>. Para In/Out: "
            "<b>[[Lock the Phrases of the Selection]]</b> (Ctrl+L).",
            "<b>[[Unlock the Phrases of the Selection]]</b> (Ctrl+Shift+L) retira a trava. Um cadeado no fim de uma frase "
            "indica que seus elementos não se movem mais. Os cadeados são salvos com o projeto. Uma frase travada aparece em vermelho e volta a ficar verde ao ser destravada."),
    Warn("Atenção", "Enquanto houver uma frase travada, a sincronização é impossível. <b>[[Unlock All Phrases]]</b> ou "
         "<b>[[Breakdown]]</b> retira os cadeados."),
    Sub("05", "Corrigir uma palavra"),
    P("Clique com o botão direito em uma palavra (em laranja) na linha do tempo."),
    Fig("word_dialog", "Janela de correção da palavra e de suas formas de boca."),
    Bullets("Corrija a grafia em <b>[[Word:]]</b>: as bocas são recalculadas enquanto você digita. A palavra muda "
            "também na frase verde e no texto falado, sem mover nada.",
            "Altere as bocas com os botões (AI, O, E, U, L, WQ, MBP, FV, etc, rest) ou no campo. Um botão acrescenta "
            "sua boca no cursor, ou substitui a boca selecionada.",
            "Marque <b>Lembrar…</b> para guardar essa pronúncia no seu dicionário pessoal e aplicá-la a essa palavra "
            "em todos os projetos."),
]),
("06", "O dicionário pessoal", "Reutilizar suas próprias pronúncias nos seus projetos.", [
    P("<b>[[Edit]] → [[Personal Dictionary...]]</b> mostra suas próprias pronúncias. Elas têm prioridade sobre a "
      "decomposição automática em cada projeto, para o idioma indicado."),
    Fig("dictionary", "Dicionário pessoal: idioma, palavra, formas de boca e botões de edição."),
    Steps("Acrescente, altere ou retire palavras e depois clique em <b>OK</b>.",
          "Os botões sob a lista acrescentam a forma de boca correspondente no campo <b>[[Mouths]]</b> da palavra "
          "escolhida, na posição do cursor. Para uma palavra nova, as bocas são sugeridas na hora e podem ser retocadas."),
    Tip("Aplicar as alterações", "A caixa na parte de baixo da janela aplica na hora as alterações ao projeto aberto."),
]),
("07", "Ouvir", "Controlar a reprodução, a velocidade e a posição do cursor.", [
    Fig("toolbar_groups", "A — arquivo; B — reprodução; C — zoom; D — seleção (capítulo 8)."),
    P("Grupo A: abrir, salvar, abrir a pasta do projeto. Grupo B: controles de reprodução."),
    Keys([("[[Go to Start]]", "Põe o cursor no início (tecla Home)."),
          ("[[Play]]", "Do ponto In (ou do início) ao ponto Out (ou ao fim)."),
          ("[[Pause]]", "Pausa; o botão fica pressionado. Outro clique continua do mesmo lugar."),
          ("[[Stop]]", "Para a reprodução."),
          ("[[Go to End]]", "Põe o cursor no fim (tecla End)."),
          ("[[Loop Selection]]", "Repete a seleção (L); o ícone fica verde."),
          ("1× / ¾× / ½× / ¼×", "Velocidade de reprodução; o som desacelerado mantém o tom.")]),
    Side([P("<b>Um clique na forma de onda</b> (fora das frases, palavras e bocas) põe o cursor ali. Clique em "
            "“[[Play]]” para começar desse ponto."),
          P("<b>Clique e arraste</b> para ouvir o som sob o mouse. Ao soltar, o cursor volta ao ponto do clique."),
          P("<b>A barra de espaço</b> age como “[[Pause]]”: pausa e depois continua de onde parou ou do clique. "
            "Depois de “[[Stop]]”, a reprodução recomeça no ponto In. Esses comandos também estão no menu "
            "“[[Playback]]”.")],
         Fig("menu_playback", "Menu “[[Playback]]”."), 60),
]),
("08", "A seleção In / Out", "A régua no alto da linha do tempo define a parte em que você trabalha.", [
    Fig("ruler_selection", "Seleção na régua, entre os pontos In e Out."),
    H3("Criar e ajustar a seleção"),
    Bullets("Arraste na régua para selecionar um trecho (em azul). Um clique põe o ponto In, Shift+clique põe o ponto Out.",
            "Um segundo clique à direita do ponto In põe o ponto Out. Com os dois pontos postos, outros cliques não "
            "mudam mais a seleção. Para recomeçar: clique direito → <b>[[Clear Selection]]</b>.",
            "Um clique duplo dentro da seleção (na régua ou na forma de onda entre os blocos) dá zoom nela.",
            "A régua mostra os números dos quadros a partir de 1. <b>[[View]] → [[Ruler in Minutes:Seconds]]</b> mostra "
            "em vez disso o início de cada quadro em tempo.",
            "Arraste as pequenas bandeiras azuis para ajustar In e Out. A reprodução acontece na seleção, em loop se a "
            "repetição estiver ativada."),
    Figs(("menu_ruler", "Clique direito na régua: pôr ou retirar os pontos, ou limpar a seleção."),
         ("menu_zoomsel", "Clique direito em “[[Zoom to Selection]]”: limpar a seleção.")),
    H3("Botões D da barra de ferramentas"),
    Cards(("Shift+I / Shift+O", "Ir ao ponto In / Out."), ("Z", "[[Zoom to Selection]].")),
    Tip("Desfazer", "Todas essas ações podem ser desfeitas com <b>Ctrl+Z</b>."),
]),
("09", "Zoom e deslocamento", "Controlar o zoom sem perder a posição na linha do tempo.", [
    Bullets("Botões C: <b>[[Zoom In]], [[Zoom Out]], [[Normal Zoom]], [[Whole Waveform]]</b> (a música inteira na janela).",
            "<b>Ctrl + roda do mouse</b> sobre a forma de onda: zoom em volta do ponteiro.",
            '<b>Roda do mouse</b> sobre a forma de onda: a linha do tempo rola para a direita ou para a esquerda; o cursor fica no lugar.',
            "<b>[[Zoom to Selection]] (Z)</b>: a seleção preenche a janela."),
    Fig("overview", "Visão geral da música e moldura azul da parte visível."),
    P("À direita do nome da voz, a visão geral mostra a forma de onda inteira, uma escala em segundos, o cursor "
      "vermelho, a seleção e a moldura azul. Arraste a moldura para se mover pela música."),
    Sub("10", "Várias vozes"),
    P("Um projeto pode ter várias vozes, por exemplo um diálogo entre dois personagens. Cada voz tem seu nome, seu "
      "texto, seu idioma de decomposição e sua própria sincronização."),
    Side([P("<b>[[New]]</b> acrescenta uma voz e sugere o texto: “[[Open a lyrics file (.txt)...]]”, “[[Copy the text "
            "of the voice:]]” (de outra voz, com seu idioma) ou “[[Leave it empty (type it later)]]”."),
          P("Clique em uma voz para mostrá-la."),
          P("<b>[[Clone]]</b> copia a voz selecionada (texto, frases, palavras, bocas e posições) e põe a cópia logo depois dela."),
          P("<b>[[Delete]]</b> retira a voz selecionada, após confirmação.")],
         Fig("voices", "Lista de vozes e botões de gerenciamento."), 57),
]),
("11", "Quadros por segundo e exportação", "Ajustar a taxa e passar os dados ao programa de animação.", [
    P("O campo <b>QPS / FPS</b> (no alto, à direita) indica o número de quadros por segundo. Se você o alterar, o "
      "Papagayo oferece converter a sincronização (tudo fica no mesmo momento do som, recomendado) ou manter os "
      "números dos quadros."),
    Fig("fps_question", "Alteração do número de quadros por segundo."),
    P("Para exportar, escolha o formato sob o texto e clique em <b>[[Export...]]</b>. O xLights lê diretamente o "
      "próprio arquivo .pgo."),
    Cards(("20 QPS", "xLights: intervalo de 50 ms."), ("40 QPS", "xLights: intervalo de 25 ms.")),
    P("Com esses ajustes, as formas de boca caem exatamente nas células da sequência do xLights."),
    Sub("12", "Desfazer e salvar"),
    Side([P("<b>[[Edit]] → [[Undo]] (Ctrl+Z)</b> e <b>Ctrl+Y</b>: desfazer ou refazer o texto, a sincronização, as "
            "palavras, os pontos In/Out e a taxa. O menu indica qual ação será desfeita."),
          P("<b>[[Save]] (Ctrl+S)</b> salva o projeto. Um asterisco (*) no título indica alterações não salvas."),
          P("<b>[[File]] → [[Auto-Save Every 5 Minutes]]</b> (ativado por padrão) salva as alterações a cada 5 minutos. "
            "Uma mensagem aparece na barra de status, embaixo da janela.")],
         Fig("menu_edit", "Menu “[[Edit]]”."), 60),
    Warn("Primeiro salvamento", "O salvamento automático não vale para um projeto novo nunca salvo. Salve-o uma "
         "primeira vez com <b>[[Save]]</b>."),
]),
("12", "Idioma e atalhos de teclado", "Personalizar a interface e chegar rápido aos comandos.", [
    P("<b>[[View]] → [[Interface Language]]</b>: automático (o idioma do Windows) ou um dos oito idiomas. A mudança é "
      "imediata. Passando o mouse sobre um idioma, seu nome aparece no idioma atual. Este guia segue o idioma da interface."),
    P('<b>[[View]] → [[Theme]]</b>: [[Automatic (like Windows)]], [[Light]] ou [[Dark]]. A mudança é imediata e fica guardada.'),
    P('<b>[[Help]] → [[Check for Updates...]]</b>: o Papagayo procura no GitHub uma nova versão. Ele também faz isso sozinho ao iniciar, uma vez por dia, sem mostrar nada se estiver atualizado ou sem conexão; desmarque <b>[[Help]] → [[Check for Updates at Startup]]</b> para parar. Se houver uma versão mais recente, <b>[[Download]]</b> abre sua página no navegador; <b>[[Skip This Version]]</b> não a oferece mais.'),
    Fig("menu_view", "Menu de escolha do idioma da interface."),
    H3("Atalhos de teclado"),
    Keys([("Espaço", "Reproduzir / pausar"), ("Home / End", "Ir ao início / ao fim"), ("L", "Repetição"),
          ('← / → (Shift: 1 s)', 'Quadro anterior / próximo, com o som'), ("1 / 2 / 3 / 4", "Velocidade: 1×, ¾×, ½×, ¼×"), ("Z", "Zoom na seleção"),
          ("Shift+I / Shift+O", "Ir ao ponto In / Out"), ("Ctrl + roda", "Zoom em volta do ponteiro do mouse"),
          ("Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W", "Novo projeto / abrir / salvar / fechar"),
          ("Ctrl+Z / Ctrl+Y", "Desfazer / refazer"), ("F1", "Este guia")],
         head=("Teclas", "Ação"), col=33),
]),
("13", 'Suas próprias bocas', 'Mostrar seus próprios desenhos de boca durante a sincronização.', [
    P('No alto da lista de vozes, escolha o conjunto de bocas mostrado para o quadro do cursor. Além dos quatro conjuntos do Papagayo, você pode adicionar os seus. As bocas são só uma <b>pré-visualização</b>: a exportação contém os nomes das formas de boca, e a aparência final vem do programa de animação (no xLights, o modelo de rosto).'),
    Fig("mouth_shapes", 'As 10 formas de boca (aqui o conjunto “Preston Blair”).'),
    Steps('<b>[[View]] → [[Mouth Sets]] → [[Create a Mouth Set Template...]]</b>: uma pasta com as 10 imagens de “[[Mouth 1]]” e um guia.',
          'Substitua cada imagem pelo seu desenho <b>mantendo o nome</b> (PNG ou JPG, todas do mesmo tamanho, quadradas se possível).',
          'Dê à pasta o nome do seu conjunto.',
          '<b>[[View]] → [[Mouth Sets]] → [[Add a Mouth Set...]]</b> e escolha a pasta. O conjunto aparece na lista e fica guardado para a próxima vez.'),
    Keys2([('AI', 'A, I (casa, vi)'),
          ('E', 'E (mesa)'),
          ('O', 'O (sol)'),
          ('U', 'U (lua)'),
          ('WQ', 'W, U antes de vogal (quatro)'),
          ('MBP', 'M, B, P: lábios fechados'),
          ('FV', 'F, V: dentes no lábio'),
          ('L', 'L: língua atrás dos dentes'),
          ('etc', 'as outras consoantes'),
          ('rest', 'boca em repouso')],
         head=('Imagem', 'Sons'), col=24),
    Warn('Imagens faltando', 'Uma pasta sem alguma das 10 imagens é recusada, e os nomes que faltam são mostrados. As imagens ficam na sua pasta: um desenho retocado é lido de novo na próxima abertura. Um clique direito na boca abre o mesmo menu.'),
]),
]
