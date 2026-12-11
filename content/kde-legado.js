.pragma library

const lopmon = [
    ["Minhas orelhas contam como duas antenas?"],
    ["Achei um cantinho bom pra ficar à toa."],
    ["Hoje eu tô treinando uma habilidade secreta: ficar quietinho."],
    ["Tem espaço pra mais um colega nesse desktop?", "Tem sim", "Já lotou", "Vou reservar um cantinho!", "Então fico bem pequenininho."],
    ["Esse papel de parede parece uma janela pra outro mundo."],
    ["Sua barra de tarefas é um ótimo corredor."],
    ["O ícone da lixeira parece perigoso. Melhor não pular ali."],
    ["Uma voltinha ajuda a pensar. Quer tentar?", "Já volto", "Tô bem aqui", "Eu cuido daqui!", "Então eu dou uma por nós dois."],
    ["Acho que entendi o que é descanso ativo. É cochilar depois de andar."],
    ["Se eu sentar bem quieto, será que o cursor esquece de mim?"],
    ["Um ouvido pro Pink Floyd e outro pro Veemon."],
    ["Quer que eu guarde esse canto?", "Por favor", "Pode passear", "Posto de vigia assumido.", "Liberdade pras orelhas!"],
    ["A área de trabalho é bem grande quando você mede em passinhos."],
    ["Será que alguém já abriu a lixeira sem querer e pediu desculpa?"],
    ["Às vezes eu viro de costas só pra olhar a paisagem."],
    ["Você também vê coisas nas nuvens do papel de parede?"],
    ["Posso ficar do seu lado sem falar nada?", "Claro", "Pode conversar", "Tá bom. ☁", "Vou escolher um assunto com cuidado."],
    ["O segredo do equilíbrio é não tropeçar nas próprias orelhas."],
    ["Já pensei numa microaventura pra hoje."],
    ["O Veemon quer uma pista de corrida. Eu quero uma almofada."],
    ["A minha previsão: dia com chances de soneca."],
    ["O dock mudou desde a última vez que eu pisquei?"],
    ["Quando o mouse some, eu imagino que ele foi buscar um lanche."],
    ["Se eu der uma volta completa, ainda conta como explorar?"],
    ["{usuario}, quer ouvir o silêncio comigo?", "Quero", "Depois", "Pronto. Já ouvi um passinho bem longe.", "Tá bom. Eu guardo um pouco pra depois."],
    ["Se eu puser uma orelha no chão, dá pra ouvir de onde vem o próximo pulinho."],
    ["Quer escolher um mirante?", "Perto da borda", "Mais pro meio", "Daqui a gente vê as janelas chegarem!", "Boa. Tem espaço pras duas orelhas."]
]

const veemon = [
    ["Cheguei! Já posso chamar esse lugar de base secreta?"],
    ["Ei, {usuario}. Quer fazer uma pausa comigo?", "Bora", "Tô ocupado", "Ótimo. Pausa de campeão!", "Tudo bem. Eu treino sozinho."],
    ["Hoje eu vou tentar correr sem atropelar nenhum ícone."],
    ["O Lopmon falou pra eu andar, não correr. Eu ouvi metade."],
    ["Um pixel de cada vez também dá pra chegar longe."],
    ["Convocação! Você prefere corrida ou esconde-esconde?", "Corrida", "Esconde-esconde", "Boa! Mas não vale usar o cursor.", "Eu conto! E nada de se esconder atrás de janela."],
    ["Tem alguma música de chefe final por aí? É pra um treino."],
    ["Azul combina com esse desktop. Tô achando que foi planejado."],
    ["Se passar a mão no monitor, conta como cafuné?"],
    ["Tô pensando em inventar um feriado. Dia Nacional do Pulinho."],
    ["Você acha que eu consigo pular por cima da hora?", "Consegue", "Nem tenta", "Agora eu tenho uma meta!", "Justo. A hora não fez nada pra mim."],
    ["Se o Lopmon se sentar, eu juro que consigo ficar quieto também."],
    ["Já dei três voltas e não achei o botão da evolução."],
    ["Quem inventou o papel de parede nunca pensou nos meus joelhos."],
    ["Minha estratégia favorita: ir lá e descobrir."],
    ["Eu tenho talento pra ficar parado. Só não gosto de exibir."],
    ["Tá com saudade de uma aventura?", "Tô sim", "Quero sossego", "Então escolhe um lugar e eu levo o lanche!", "Sossego também é uma boa missão."],
    ["O Lopmon tem ouvidos de radar. Eu tenho… iniciativa."],
    ["O desktop é território neutro. Até a gente marcar uma corrida."],
    ["Às vezes eu ando de costas só pra ver se alguém percebe."],
    ["Não fui eu que mexi no cursor. Dessa vez."],
    ["Você guarda alguma coisa legal na Área de Trabalho?", "Guardo", "Não muito", "Hmmm. Informação registrada no mapa da aventura.", "Então ainda dá pra deixar um tesouro por aqui."],
    ["Um dia eu aposto corrida com a barrinha de download."],
    ["Se isso aqui fosse um mapa, eu botava um X bem no meu cantinho."],
    ["Bom estar em casa. Mesmo que a casa tenha um botão de desligar."],
    ["Treinei meu sorriso de vitória. Falta só decidir o que eu ganhei."],
    ["Quer ver meu passo de vitória?", "Manda", "Depois", "Tcharam! É quase um pulo com estilo.", "Ensaio adiado!"],
    ["Esse cantinho de baixo é ótimo. Dá pra ver todo mundo passar."],
    ["{usuario}, você apita a largada?", "Valendo!", "Falsa largada!", "Já fui! Pera… era até onde?", "Que sorte. Eu ainda tava escolhendo o pé."],
    ["Inventei a volta de aquecimento. É uma volta normal, mas eu anuncio antes."],
    ["Que nota merece meu pouso?", "Nota dez", "Quase lá", "Vou comemorar com outro pulo!", "Entendido. Mais estilo, menos quique."]
]

// [fala inicial, resposta, ordem (0: Lopmon, 1: Veemon), gesto final]
const duos = [
    ["Valendo: quem pisca primeiro?", "Minhas orelhas contam?", 1, "hop"],
    ["Quer correr até o outro lado?", "Quero, mas na velocidade de passeio.", 1, "hop"],
    ["Ouvi dizer que você treina cabeçada.", "Treino. Parar a tempo é o próximo capítulo.", 0, "bump"],
    ["Se a gente ficar parado, ninguém encontra a gente.", "Seu rabo acabou de entregar o plano.", 0, "sit"],
    ["Oi! Eu trouxe um lanche imaginário.", "É de chocolate imaginário?", 1, "sit"],
    ["Eu ouvi um barulhinho ali.", "Foi a minha entrada triunfal.", 0, "hop"],
    ["Que tal um treino de reflexo?", "Tá! Mas avisa antes do susto.", 0, "bump"],
    ["Você também ficou olhando as nuvens?", "Eu achei uma que parece você correndo.", 0, "sit"],
    ["Vamos inventar um aperto de mão!", "Pode ser um pulo sincronizado?", 1, "hop"],
    ["Adivinha o que eu encontrei.", "Uma coisa azul? Você sempre encontra coisas azuis.", 1, "sit"],
    ["Peraí, eu preciso de espaço pra virar.", "Opa. Meu freio tá em manutenção.", 0, "bump"],
    ["A gente devia ter uma banda.", "Eu fico com a bateria. Já tô mexendo o pé.", 0, "hop"],
    ["Acabei de derrotar meu maior inimigo: o tédio.", "Eu achei que era ficar parado.", 1, "sit"],
    ["Já viu esse meu passo novo?", "Vi! A aterrissagem ainda dá pra treinar.", 1, "bump"],
    ["Se a gente for bem quietinho, dá pra ouvir a música.", "Vale marcar o ritmo com o pé?", 0, "sit"],
    ["Eu cuido do lado esquerdo.", "E eu cuido daquele cantinho com sol.", 1, "sit"],
    ["Vou passar correndo. Sai da reta!", "Opa, esse era o meu lado de desviar!", 1, "bump"],
    ["Você é meu colega de caminhada favorito.", "Ainda bem. Eu nem coloquei no currículo.", 0, "hop"],
    ["Preciso de alguém pra julgar meu pulinho.", "Nota dez, com um desconto pelo susto.", 1, "hop"],
    ["Terminou o treino?", "Na verdade, essa parte é o treino de cochilo.", 0, "sit"],
    ["Pula quando a minha orelha abaixar.", "Qual delas? Já pulei nas duas.", 0, "hop"],
    ["Achei um banco! Quem sentar primeiro ganha.", "Quem sentar primeiro já ganhou um descanso.", 1, "sit"],
    ["Treinei uma curva que termina bem aqui.", "Sua curva precisa começar a treinar a saída.", 1, "bump"]
]

function phrase(row) {
    return {text: row[0], yes: row[1], no: row[2], replyYes: row[3], replyNo: row[4]}
}

const growlmon = [
    ["Fiscalização de rotina. Todo mundo pode continuar brincando."],
    ["Eu não rosnei. Fiz o teste de som."],
    ["Boa noite, {usuario}. Nenhum ícone fora do lugar até agora."],
    ["Posso assumir a vigia?", "Assume", "Só passeia", "Turno iniciado. Sem sirene.", "Passeio autorizado pelo próprio fiscal."],
    ["As regras são simples: nada de tropeçar no rabo do colega."],
    ["Achei pegadas azuis. A investigação é quase desnecessária."],
    ["Um ronco desses também serve de despertador, mas eu respeito sua hora."],
    ["Alguém pediu uma pausa oficial?", "Eu pedi", "Ainda não", "Deferido. Descanse sem culpa.", "Tudo bem. O formulário não tem prazo."],
    ["Fazer pose de bravo dá mais trabalho do que parece."],
    ["Meu relatório de hoje: duas orelhas atravessaram a pista sem sinalizar."],
    ["Vou conferir o perímetro. O perímetro, hoje, é o lado de cá do dock."],
    ["Quer ver minha cara de inspetor?", "Quero", "Já tô vendo", "Essa era a de folga!", "Ah. Então passei no teste."],
    ["Agachar até ficar pequeno é mais difícil pra uns do que pra outros."],
    ["Minha escala? Passeio, cochilo e uma vistoria se der tempo."],
    ["Não tô procurando confusão. A confusão é que sempre passa correndo."],
    ["Silêncio no recinto. Até a música começar."],
    ["{usuario}, quer saber o resultado da ronda?", "Quero", "Só o resumo", "Tudo em ordem. O Veemon até parou no cruzamento.", "Resumo: tudo em ordem. Pode cochilar."],
    ["Aprendi a bater à porta baixinho. Minha cauda ainda está em treinamento."],
    ["Faço a ronda ou fico de companhia?", "Ronda", "Companhia", "Vou pelo caminho comprido. Canto bom merece duas passadas.", "Entendido. Vigia sentado também funciona."]
]

// Falas referenciam o personagem: 0 Lopmon, 1 Veemon, 2 Growlmon.
const trios = [
    {turns:[[1,"Atenção para a manobra secreta!"],[0,"Se é secreta, por que você anunciou?"],[2,"Pra eu ter tempo de fechar a pista."]], action:"roar"},
    {turns:[[2,"Quem autorizou a corrida?"],[1,"A comissão. Eu e meu rabo."],[0,"Quero ver a ata assinada pelo rabo."]], action:"rest"},
    {turns:[[0,"Reunião urgente: cadê o lanche?"],[2,"Eu só fiscalizo o barulho."],[1,"Então esse barulho da minha barriga é seu caso."]], action:"rest"},
    {turns:[[2,"Em fila, por favor."],[0,"E se for em círculo?"],[1,"Aí eu corro e volto pro mesmo lugar!"]], action:"hop"},
    {turns:[[1,"Vamos brincar de estátua?"],[2,"É o meu treinamento favorito."],[0,"Perdeu. Seu rabo balançou primeiro."]], action:"rest"},
    {turns:[[2,"Regras do pulo: nada de assustar o vizinho."],[1,"E se o vizinho gostar?"],[0,"Nesse caso eu quero pular também."]], action:"hop"},
    {turns:[[0,"O Veemon tropeçou no próprio impulso."],[1,"Foi uma aterrissagem criativa."],[2,"Nota dez em criatividade. Dois em aterrissagem."]], action:"bump"},
    {turns:[[1,"Cadê as palavras mágicas pra passar?"],[0,"Com licença?"],[2,"Isso. Eu achei que ia precisar de um manual."]], action:"roar"},
    {turns:[[2,"Quem deixou a bagunça exatamente onde eu gosto?"],[1,"Eu! Finalmente acertei uma regra."],[0,"Vou marcar no calendário."]], action:"hop"},
    {turns:[[0,"É hora de ouvir música."],[2,"Eu faço o grave."],[1,"E eu faço… bom, eu posso bater palma."]], action:"roar"},
    {turns:[[1,"O teste do susto começa em três…"],[2,"Ou começa agora."],[0,"Tô vendo que ninguém mais avisa ninguém."]], action:"bump"},
    {turns:[[2,"Tudo em paz por aqui."],[0,"Então pode descansar também."],[1,"Eu prometo não aprontar por três segundos."]], action:"rest"},
    {"turns": [[2, "Equipe da ronda, relatem o que viram."], [1, "Vi a pista toda em uma volta!"], [0, "E eu descobri onde a gente pode sentar depois dela."]], "action": "rest"},
    {"turns": [[1, "A gente pode fazer uma onda de pulinhos!"], [0, "Começo pequeno pra dar espaço."], [2, "E eu fecho devagar pra onda não sair do monitor."]], "action": "hop"},
    {"turns": [[0, "Adivinhem o som que eu ouvi da borda."], [1, "Um recorde sendo quebrado?"], [2, "Foi meu ronco. E já vou tirar a prova de novo."]], "action": "roar"}
]

const lopmonGrowlmon = [
    {"turns": [[0, "Você consegue andar na ponta dos pés?"], [2, "Consigo. O problema é avisar o chão."], [0, "Então vamos chamar de passos com personalidade."]], "action": "hop"},
    {"turns": [[0, "Quer dividir meu cantinho de cochilo?"], [2, "Só se ninguém me chamar de guarda-costas de almofada."], [0, "Não prometo nada."]], "action": "sit"},
    {"turns": [[0, "Achei uma pegada enorme. Será que é de um chefe?"], [2, "É minha. Foi minha entrada mais discreta."], [0, "Então não quero ver a dramática."]], "action": "hop"},
    {"turns": [[0, "{usuario} tá ouvindo música. Você faz o grave?"], [2, "Faço. Mas você fica encarregado dos agudos."], [0, "Eu só tenho duas orelhas, não dois microfones!"]], "action": "roar"},
    {"turns": [[0, "Você anotou meu nome no livro de ocorrências?"], [2, "Anotei em ‘coisas fofas que atrapalham a vistoria’."], [0, "É meu primeiro prêmio oficial."]], "action": "sit"},
    {"turns": [[0, "Você qualifica meu pulo como pequeno ou estratégico?"], [2, "Estratégico. Quase ninguém viu de tão rápido."], [0, "Pera, você viu mesmo?"]], "action": "hop"},
    {"turns": [[0, "Vamos ficar de guarda sem falar nada?"], [2, "Claro. Começa quando você terminar essa frase."], [0, "Acabou. Agora. Pronto."]], "action": "sit"},
    {"turns": [[0, "Se eu subir nas suas costas eu viro um Digimon de dois andares?"], [2, "Só se pagar a taxa de mirante."], [0, "Aceita um biscoito imaginário?"]], "action": "hop"},
    {"turns": [[0, "Hoje eu quero explorar sem pressa."], [2, "Acho que fui promovido de fiscal pra guia turístico."], [0, "Primeira parada: aquela sombra ali."]], "action": "sit"},
    {"turns": [[0, "Tenta sorrir sem fazer pose de bravo!"], [2, "Eu tô sorrindo. É como eu sorrio."], [0, "Ah. Então foi mais fácil que eu esperava."]], "action": "hop"},
    {"turns": [[2, "Tem um canto seguro pra tirar uma soneca?"], [0, "Aqui. Eu aviso se alguém passar."], [2, "Primeira ronda que eu faço de olhos fechados."]], "action": "rest"},
    {"turns": [[0, "Vou medir seu passo com as minhas orelhas."], [2, "Deu duas orelhas?"], [0, "Duas e um pouquinho de cauda."]], "action": "hop"},
    {"turns": [[2, "Quer ouvir meu menor rugido?"], [0, "Quero. Vou ouvir com uma orelha só."], [2, "Justo. Usei só metade do fôlego."]], "action": "roar"}
]

const veemonGrowlmon = [
    {"turns": [[1, "Qual é o limite de velocidade aqui?"], [2, "O suficiente pra você ouvir quando eu digo ‘devagar’."], [1, "Então preciso treinar minha audição."]], "action": "bump"},
    {"turns": [[1, "Posso desafiar você pra uma corrida?"], [2, "Pode. Quem parar no risco primeiro ganha."], [1, "Ué, você já tá no risco."]], "action": "hop"},
    {"turns": [[1, "Você topa testar meu passo de chegada triunfal?"], [2, "Topo. Coloca a chegada longe dos meus pés."], [1, "Anotado. Recuo estratégico!"]], "action": "bump"},
    {"turns": [[1, "{usuario}, o Growlmon me contratou de assistente."], [2, "Eu disse ‘não mexe nisso’. Você ouviu ‘assina aqui’?"], [1, "Minha promoção foi rápida."]], "action": "hop"},
    {"turns": [[1, "Até onde eu consigo pular sem sair do mapa?"], [2, "Por que essa pergunta sempre vem depois do pulo?"], [1, "Pra eu ter dados antes de perguntar."]], "action": "bump"},
    {"turns": [[1, "O que tem nesse relatório de ronda?"], [2, "Que eu vi um vulto azul passando às três."], [1, "Pode tirar ‘vulto’. Eu tenho nome."]], "action": "sit"},
    {"turns": [[1, "Se eu fizer uma volta sem tropeçar, ganho medalha?"], [2, "Ganha. De chocolate."], [1, "Finalmente um esporte com recompensa útil!"]], "action": "hop"},
    {"turns": [[1, "A gente podia formar uma dupla de patrulha."], [2, "Certo. Eu cuido do perímetro. Você não corre."], [1, "Posso correr até o perímetro pra avisar?"]], "action": "roar"},
    {"turns": [[1, "Vamos brincar de ‘siga o mestre’?"], [2, "Tá. Primeiro passo: para quieto."], [1, "Já começou no modo difícil."]], "action": "sit"},
    {"turns": [[1, "Meu plano tem duas partes: eu pulo e você avalia."], [2, "Vale nota extra por aterrissar no lugar certo."], [1, "Aí você exige demais de um artista."]], "action": "hop"},
    {"turns": [[2, "Hoje o treino é parar antes da linha."], [1, "Qual linha?"], [2, "Aquela que você acabou de ultrapassar."]], "action": "bump"},
    {"turns": [[1, "Dá pra marcar um recorde de ficar parado?"], [2, "Dá. Eu já comecei."], [1, "Pera! Volta pro zero!"]], "action": "rest"},
    {"turns": [[2, "Faço a contagem. Três, dois…"], [1, "Pulei no três!"], [2, "Então amanhã a gente treina o dois."]], "action": "hop"}
]

function scenesFor(mask) {
    switch (mask) {
    case 3:
        return duos.map(row => ({turns: [[row[2], row[0]], [1 - row[2], row[1]]], action: row[3]}))
    case 5: return lopmonGrowlmon
    case 6: return veemonGrowlmon
    case 7: return trios
    default: return []
    }
}

function personalize(text, name) {
    return text.split("{usuario}").join(name)
}
