# Estratos

Sandbox voxel original em primeira pessoa para Windows, Unreal Engine 5.8 e C++. O jogador explora ilhas de rocha suspensas, extrai materiais, constrói caminhos e conecta estações de sinal. A referência é o ciclo livre de exploração, coleta e construção do gênero. Cenário, recursos, regras de progressão e identidade visual são próprios.

## Primeiro resultado jogável

Ao clicar em Play num projeto atualizado, o jogador aparece numa ilha, anda e pula, quebra um bloco, recebe o recurso e posiciona um bloco para atravessar um vão. Pressionar K salva as mudanças e restaura a mesma ilha ao reabrir. A primeira versão é solo. Multiplayer, combate, criaturas, líquidos e mundos de escala ilimitada ficam fora desse recorte.

## Requisitos em ordem

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| R01 | OK · Armazenamento de voxels | Ler e escrever por coordenada inteira, inclusive negativa. Um bloco ausente é ar. Editar um chunk não altera o conteúdo do vizinho. Ao remover o último bloco, o chunk vazio pode ser liberado. |
| R02 | Implementado, Play pendente · Primeira ilha no Unreal | Play exibe uma ilha pequena gerada em código, com malha e colisão por chunk. Faces entre blocos sólidos adjacentes, inclusive nas bordas, não são emitidas. |
| R03 | Implementado, Play pendente · Personagem | Andar, olhar e pular em primeira pessoa. Nascer sobre superfície segura e reaparecer ao cair. |
| R04 | Implementado, Play pendente · Quebrar e construir | A mira seleciona um bloco ao alcance. Quebrar remove um bloco. Posicionar preenche a célula adjacente à face e rejeita sobreposição com o jogador. A malha e a colisão são atualizadas nos chunks afetados. |
| R05 | Implementado, Play pendente · Inventário rápido | Quebrar adiciona material. Construir gasta uma unidade. Seleção e quantidade aparecem no HUD. |
| R06 | Implementado, Play pendente · Geração por semente | Uma semente produz a mesma ilha e os mesmos recursos na mesma versão do gerador. Chunks distantes podem ser carregados e descartados conforme o jogador se move. |
| R07 | Implementado, Play pendente · Salvamento | Salvar versão do formato, semente, posição, inventário e edições. Reabrir recria o terreno e reaplica as edições, inclusive remoções. |
| R08 | Implementado, Play pendente · Progressão própria | Combinar materiais para construir um repetidor e ativar um posto distante. O HUD mostra a ligação concluída. |

## Arquitetura

- Domínio C++ contém IDs estáveis de materiais, coordenadas e armazenamento. Ar é zero. Um chunk contém 16 × 16 × 16 células. O domínio usa índices e coordenadas inteiras.
- A camada Unreal converte células para centímetros, cria a representação visual e trata entrada, colisão, feedback e salvamento. Uma malha por chunk evita um Actor por bloco. O modelo de dados é a fonte de verdade.
- Uma edição marca o chunk como sujo. Nas bordas, marca também cada vizinho face a face afetado. A geometria consulta ocupação dos vizinhos antes de emitir faces. Para o primeiro mapa, reconstrução síncrona é suficiente; medir antes de mover a geração para threads de trabalho.
- O terreno base procedural e as edições têm papéis diferentes. Carregar começa pela geração; as edições do save sobrepõem o terreno, incluindo células explicitamente transformadas em ar.
- O repositório de Última Carga é separado. R01 é validado fora da engine. De R02 em diante, o aceite inclui abrir e pressionar Play no Unreal.

## R01 entregue

Núcleo C++ e teste executável. Em um terminal com GCC ou Clang:

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/voxel_world_test.cpp -o /tmp/voxel_world_test
/tmp/voxel_world_test
```

## R02 no Unreal 5.8

Abra Estratos.uproject, aceite a compilação e pressione Play. Clique na janela de jogo e use WASD, mouse e Espaço para explorar a primeira ilha. O teste voxel_faces_test.cpp cobre faces internas e fronteiras entre chunks. A compilação do editor e a colisão ainda precisam ser verificadas no Unreal.

## Teste de aceite da V1 no Unreal

1. Abra Estratos.uproject, compile e pressione Play. Clique no jogo para capturar o mouse.
2. Use WASD para mover, mouse para olhar e Espaço para pular. A mira fica no centro.
3. Quebre dois cristais com o botão esquerdo e pressione C para fabricar um repetidor.
4. Selecione rocha com 1 ou cristal com 2. Mire na face na borda da ilha e use o botão direito para estender uma ponte.
5. Atravesse e pressione E junto ao posto. Confira a luz verde e a mensagem de vitória.
6. Pressione K, encerre o Play e inicie novamente. Confira posição, inventário, a ponte, as remoções e a luz verde.

O save local EstratosV1 é carregado no início. Para repetir do zero, feche a partida e remova o save local da pasta Saved/SaveGames.

## Caminho pelo backlog mestre

O [backlog mestre do Estratos](https://chatgpt.com/share/6b101ce0-2eac-83eb-a8ff-09067d9bd3c3) é o catálogo de longo prazo. Os IDs `F001–F450` identificam funcionalidades. Os IDs `R01–R18` identificam entregas do projeto e podem agrupar várias funcionalidades. Lotes de até dez itens seguem a ordem das dependências.

## Ordem de implementação

| Ordem | Fase | Escopo |
| --- | --- | --- |
| 01 | Voxel Engine | Chunks, meshes, blocos e performance. |
| 02 | Living World | Biomas, árvores, montanhas, sol e iluminação. |
| 03 | Player Interaction | Mineração, construção e inventário. |
| 04 | Survival | Crafting, ferramentas, vida e alimentação. |
| 05 | Living Entities | Animais, monstros, IA e combate. |
| 06 | World Expansion | Estruturas, agricultura, exploração e NPCs. |
| 07 | Advanced Gameplay | Automação, encantamentos e dimensões. |
| 08 | Multiplayer & Extensibility | Servidores, personalização e extensões. |

## Acompanhamento do desenvolvimento

**2,9% · 13/450 funcionalidades contabilizadas · 0/33 módulos concluídos.**

O código da V1 já cobre partes do backlog mestre e será conferido na fase correspondente. Um ID `Fxxx` entra no contador depois de cumprir seu aceite, com evidência registrada. Uma implementação parcial fica visível sem contar como concluída. A porcentagem geral é calculada sobre 450 funcionalidades, e cada um dos 33 módulos só é marcado como concluído quando todos os seus itens forem aceitos.

**Fase atual: 02 · Living World.** O primeiro lote abaixo registra o trabalho da fase 01. Os demais lotes seguem a sequência acima. Os requisitos `R01–R18` continuam como histórico de entregas e referência de testes.

### Lote 01 · Voxel Engine e fluidez

| Ordem | ID mestre | Trabalho e aceite | Status |
| --- | --- | --- | --- |
| 1 | F004 | Conferir coordenadas de chunks, incluindo fronteiras negativas. Preservar os testes da V1 como referência. | OK · teste de armazenamento |
| 2 | F036 | Medir o custo de gerar e aplicar uma malha por chunk ao caminhar e editar blocos. Registrar a referência do R09. | Instrumentado, medição pendente |
| 3 | F037 | Confirmar que vizinhos sólidos ocultam faces, inclusive entre chunks. Usar os testes como proteção das próximas otimizações. | OK · testes de faces e de cobertura |
| 4 | F045 | Reprocessar apenas os chunks afetados por edições reais. Editar no centro atualiza um chunk; editar numa borda também atualiza o vizinho afetado. | OK · Play confirmado |
| 5 | F046 | Priorizar os chunks próximos, com um limite de trabalho por frame. A travessia mantém o chão sob o jogador. | OK · Play confirmado |
| 6 | F049 | Calcular os dados de malha em segundo plano e aplicá-los na thread de jogo. Uma edição nova invalida resultados antigos. | OK · Play confirmado |
| 7 | F050 | Medir e reduzir o custo da colisão. Clicar para editar e caminhar na sequência não causa queda através do terreno. | OK · Play confirmado; medição pendente |
| 8 | F005 | Carregar chunks ao se aproximar; atravessar uma borda várias vezes não duplica trabalho nem atores. | OK · Play confirmado |
| 9 | F006 | Descarregar chunks distantes; retornar à região preserva todas as edições. | OK · Play confirmado |
| 10 | F038 | Medir a oportunidade de juntar faces equivalentes. Validar o resultado com formas de referência e comparação da contagem de triângulos. | OK · Play confirmado |

O primeiro passo é repetir o percurso que engasgou, com a mesma semente, configuração e máquina. Comparar o tempo de frame, em especial p95, e observar os picos nas fronteiras. Se a lentidão estiver fora do caminho de chunks, ajustar a ordem do lote com base na medição.

### Evidência do lote 01

Build e Play confirmados pelo Darlan no Unreal 5.8 em 02/12/2026. A comparação de p95 continua pendente; nenhum ganho de tempo de frame foi quantificado.

- O teste de malha confirma a mesma cobertura, orientação de faces e separação por material, inclusive em chunks negativos e nas fronteiras. Uma placa homogênea de 16 × 16 × 1 blocos emite 6 quads em vez de 576 faces unitárias (12 em vez de 1.152 triângulos).
- Chunks sem faces ficam registrados até uma edição alterar a região ou uma face vizinha. Isso evita refazer a mesma busca ao atravessar uma fronteira.
- A travessia prepara os chunks próximos imediatamente e monta no máximo um chunk distante por frame. A faixa de retenção é maior que a de carregamento para evitar refazer o trabalho ao voltar pela mesma borda. Ao descarregar, somente a malha e a colisão saem de cena; os voxels editados continuam no mundo.
- A malha de um chunk distante é calculada em segundo plano usando uma cópia local de sua região e dos vizinhos face a face. Edições e geração de fronteira invalidam resultados antigos. Chunks próximos mantêm montagem síncrona para disponibilizar colisão.
- Uma reconstrução prepara as seções antes de registrar a malha. O chunk anterior conserva a colisão até a malha substituta estar registrada. Se a edição realmente esvaziar o chunk visível, a colisão antiga é removida. A captura expõe `Estratos_PrepareCollisionSection` e `Estratos_RegisterChunkMesh` para separar preparação de registro.
- No Unreal Insights, grave uma captura de CPU e compare o mesmo percurso. Procure os eventos `Estratos_UpdateVisibleChunks`, `Estratos_BuildChunkQuads` e `Estratos_ApplyChunkMeshAndCollision`. A redução de triângulos é confirmada pelo teste C++; a comparação de tempo de frame ainda está pendente.

### Geração ao explorar

O mundo inicial tem duas ilhas. O terreno em expansão começa atrás do posto de sinal, a leste. Ao avançar nessa direção, novas colunas são geradas a partir da semente e das coordenadas. As edições do save, incluindo remoções, têm prioridade sobre os blocos gerados.

F001 e F002: OK · geração e semente validadas pelos testes C++ e pela execução confirmada no Unreal. F003 fica parcial: a expansão atual vai para leste. O teste C++ cobre a faixa inicial preservada e a geração independente da ordem de visita. No editor, atravesse até o posto, siga para leste e verifique se o terreno continua aparecendo enquanto caminha. Edite um bloco na expansão, salve com K e reinicie para verificar a persistência.

F007: pré-geração em segundo plano implementada; Play confirmado, captura do worker pendente. A tarefa antecipa as colunas a leste e calcula apenas dados de blocos. O jogo aplica esses dados e respeita edições na thread principal. Se ainda não houver resultado ao chegar, gera a coluna próxima imediatamente para manter o terreno acessível. Os eventos `Estratos_PrefetchFrontier` e `Estratos_GenerateFrontier` permitem medir cada parte. A expansão é lateral e os dados gerados continuam em memória mesmo depois de as malhas saírem de cena.

### Fase 02 · Living World

- F071 · Bosque inicial: OK. No Play do Unreal 5.8, Darlan confirmou troncos e copas, caminho central e cristais acessíveis, e quebra de blocos com atualização da colisão.
- Céu e sol estáticos: Play aprovado para céu, disco solar e iluminação. O ciclo dinâmico e o clima continuam pendentes. A intensidade do preenchimento do commit `92e22d5` fica sem aceite visual separado até confirmação específica.
- Regressão da expansão: Play confirmou terreno novo e caminhável a leste do posto.
- R10 · Regiões na expansão: Play aprovado. Um mundo novo tem campo verde a partir de X=24, crista rochosa a partir de X=48 e platô com mais cristais a partir de X=80. A faixa central sobe em degraus de um bloco. Os testes cobrem as três regiões e a geração fora de ordem.
- Saves existentes mantêm a revisão original do terreno. Para ver as três regiões, inicie sem o slot local `EstratosV1`. Se quiser preservar seu mundo atual, mova o save para uma pasta de backup antes desse teste.
- R14 · Dia e noite e salvamento do horário: Play aprovado. F081 e F082 aceitos. Um dia dura quatro minutos. O sol cruza o céu e a iluminação muda com o horário. K salva a fase do dia junto com o mundo; saves antigos começam de manhã.
- R13 · Caverna e minério: acesso à caverna e mineração de cristais confirmados por Darlan no Play. Em um mundo novo, siga a leste até o platô e procure a descida ao lado da faixa central (entrada X=89, Y=3–5). A galeria tem minério azul nas paredes. Fabrique uma picareta com L e use-a para extrair cristal do minério.
- A caverna pertence à revisão 3 do terreno. Saves das revisões 1 e 2 mantêm a geometria anterior.

**Entrega de relevo e céu (revisão 5).** Mundos novos ganham planícies a leste em X=112, colinas em X=144 e montanhas em X=208. As transições têm desníveis de até um bloco nas rotas pelo relevo. Abaixo de Z=-3 há uma camada de ardósia com depósitos de cristal mais frequentes em profundidade. Nuvens se deslocam sobre a área explorada. Mundos existentes mantêm sua revisão.

**Vegetação (revisão 6).** Mundos novos têm bosques de casca clara nas planícies e coníferas nas colinas. A faixa central continua livre. Troncos e folhas usam o sistema existente de mineração e coleta. Saves anteriores mantêm sua vegetação.

**Vegetação rasteira (revisão 7).** Grama e flores crescem nas planícies a leste a partir de X=112. São decorativas, ficam fora da colisão e dão lugar a blocos construídos pelo jogador.

**Vales (revisão 8).** A região montanhosa ganha um vale seco que abre gradualmente a partir de X=224, com o centro entre Y=32 e Y=39 conforme a semente. A rota central continua livre e saves anteriores preservam o relevo.

**Rios e lagos (revisão 9).** O vale a leste ganha um rio a partir de X=248 e um lago conectado em X=320. A água tem uma malha própria sem colisão e permite construir no local. Ao minerar uma abertura ao lado ou abaixo da água, ela ocupa a abertura e cai até oito células vazias, parando no primeiro bloco ocupado. A água resultante é gravada no save. A corrente do canal empurra o jogador para leste quando ele pisa na água. Ela perde força perto do centro do lago. A drenagem segue pendente. Saves anteriores preservam o vale seco.

**Oceano e ravina (revisão 10).** A costa oeste começa em X=-72 e o fundo do oceano desce gradualmente. Uma ravina seca com até sete blocos de profundidade corta as montanhas entre X=224 e X=288, centrada entre Y=-31 e Y=-24 conforme a semente. A revisão preserva o rio e o lago.

**Biomas a leste (revisão 11).** Além das montanhas, mundos novos ganham campos abertos (X=384), dunas de areia (X=448), savana com grama seca (X=512) e pântano com turfa e poças rasas (X=576). A fauna dessas regiões continua no backlog.

**Plantas do deserto e fungos (revisão 12).** Cactos decorativos crescem na areia seca e cogumelos aparecem na turfa acima da água. Ambos deixam livre a passagem e a construção.

**Céu noturno.** Estrelas aparecem após o pôr do sol e a lua cruza o céu à noite. A fase lunar avança ao amanhecer, completa um ciclo em oito dias do jogo e é gravada com K. Saves antigos começam com lua cheia.

**Alvorada, crepúsculo e neblina.** A luz solar fica mais quente perto do horizonte. Em mundos com pântano, a neblina aumenta gradualmente nos primeiros 12 blocos após X=576 e fica mais densa à noite.

**Chuva e tempestades.** A sessão começa com tempo limpo. A chuva começa por volta de 37–48 segundos após entrar, ganha vento e reduz a luz durante a tempestade. Um teto bloqueia a chuva visível ao personagem. O ciclo meteorológico recomeça ao entrar na partida.

**Relâmpagos e trovões.** Durante a tempestade, três clarões breves iluminam a tela e cada um é seguido de um trovão sintetizado após cerca de um segundo.

**Neve nas montanhas (revisão 13).** Os picos a leste ganham cobertura de neve a partir de Z=9. Durante a precipitação, a chuva dá lugar a flocos nas áreas altas. A neve no solo é gerada com o mundo.

**Iluminação dos cristais.** Cada chunk carregado pode usar um cristal exposto para iluminar os blocos próximos. Isso também vale para cristais colocados pelo jogador. Ao remover a fonte ou descarregar o chunk, a luz correspondente é removida.

**Diagnóstico de luz por voxel.** Com `-EstratosDebug`, o evento `voxel_light` registra níveis de 0 a 5 ao se aproximar de cristais. O alcance é calculado pelos caminhos livres entre blocos, inclusive entre chunks. O nível também tinge as faces visíveis de azul conforme a intensidade. Faces com níveis diferentes são renderizadas separadamente. A aparência e o desempenho no Unreal 5.8 seguem pendentes.

**Variações de árvores (revisão 14).** Em mundos novos, árvores de casca clara podem ter tronco mais alto e copa mais larga. Pinheiros também variam em altura. A forma de cada árvore é determinada pela semente e pela posição. Saves anteriores preservam os bosques originais.

**Play da fase.** Em um mundo novo, siga a leste com a bússola, passe pela caverna e avance até as montanhas. Depois siga para X=256, Y=32–39 para encontrar o rio no fundo do vale e continue até X=320 para ver o lago. Confira a grama, as flores, as duas espécies de árvores e as mudanças no relevo, procure cristal na camada profunda e observe as nuvens durante o ciclo diurno. A validação visual no Unreal 5.8 está pendente. Os testes C++ cobrem continuidade do relevo, depósitos e compatibilidade da revisão anterior.

### Mapa de exploração

F371 · Mapa em M, Play pendente. O mapa mostra em verde os chunks sobre os quais o jogador já esteve no chão. O marcador amarelo mostra o chunk atual e leste fica à direita. O mapa se ajusta à extensão explorada. Pressione K para salvar as descobertas; saves anteriores começam sem histórico. O mapa é uma visão de exploração por região e não mostra o relevo em detalhe.

F372 · Orientação, Play pendente. O HUD mostra o rumo (incluindo leste e nordeste), posição em blocos e instrução para virar em direção ao destino. N alterna entre o posto, a caverna e o acampamento, conforme a revisão do mundo. No mapa, norte fica para cima e leste para a direita.

### Auditoria automatizada no Unreal 5.8

Feche o editor para liberar o build e rode no PowerShell, na pasta do projeto:

```powershell
powershell -NoProfile -File .\Tools\Test-Estratos.ps1
```

O script compila e inicia uma partida de teste sem janela de jogo renderizada. Para reaproveitar um build Development já atualizado, use `-SkipBuild`. O cenário `frontier_walk` usa semente fixa e ignora o save pessoal. Ele posiciona o personagem em uma área de teste e usa a movimentação normal para caminhar a leste. Verifica se o chão sustenta o personagem, se ele cruza a borda do chunk, se a expansão gera a coluna seguinte e se o mapa registra a visita.

O script mostra as linhas `ESTRATOS_AUDIT` com comandos, verificações e resultado. O log completo, com o commit no nome, fica em `Saved/Logs/EstratosAudit-*.log`. Timeout, falha de build, saída com erro ou ausência de PASS resultam em falha. O primeiro cenário audita movimento, colisão, geração e descoberta no mapa. Aparência, luz e legibilidade do HUD continuam sujeitos a teste visual.

**Primeira execução no Unreal 5.8:** `frontier_walk` deu PASS no commit `95346c5`, com seed 1729 e revisão 3. O personagem foi de X=29 até X=40, cruzou para o chunk X=32, permaneceu no chão, gerou a coluna seguinte e registrou a visita no mapa. O cenário valida esse percurso; ainda não cobre persistência do mapa, orientação pela bússola ou medição de tempo de frame.

### Eventos de diagnóstico

Adicione `-DebugEvents` ao comando da auditoria para gravar detalhes no mesmo arquivo:

```powershell
powershell -NoProfile -File .\Tools\Test-Estratos.ps1 -DebugEvents
```

Para uma partida manual, inclua `-EstratosDebug` nos argumentos de execução do Unreal ou do alvo no Visual Studio. Filtre por `LogEstratosDebug` no Output Log ou no arquivo em `Saved/Logs`. O diagnóstico fica desligado por padrão. O log registra fronteiras, geração, malhas e descarregamento de chunks, edições e bloqueios comuns, mapa, destino, fabricação, posto e save. Cada evento tem dados para reconstruir a sequência, como coordenadas, material anterior e novo, ou resultado. Não há registro de tecla a cada frame. Os marcadores `ESTRATOS_AUDIT` continuam indicando o resultado independente do modo de diagnóstico.

### Recursos da floresta

R11 · Coleta e inventário, Play pendente. Quebrar um tronco dá uma madeira. Folhas têm chance determinística de dar uma muda, definida pela semente e pela posição do bloco. Madeira e mudas aparecem no HUD e são preservadas ao salvar com K e reabrir. Saves anteriores começam com zero dos dois recursos. Plantio e uso da madeira estão no lote de ferramentas abaixo.

Para validar, quebre um tronco, colete ao menos uma muda e salve. Reinicie o Play e confira as quantidades e os blocos removidos. Com `-EstratosDebug`, filtre `event=block_drop`, `event=save_write` e `event=save_load` para acompanhar os saldos.

### Lote de exploração e ferramentas

Estes dez itens estão implementados. O teste C++ cobre receitas, eficiência e a geometria de árvores plantadas. A compilação e o Play no Unreal 5.8 ainda precisam ser validados.

| ID mestre | Entrega para verificar no Play |
| --- | --- |
| F079 | Mire no topo de rocha ou grama e pressione G. Uma muda é consumida; se houver espaço, a árvore cresce em 12 segundos enquanto a região estiver próxima. |
| F111 | I abre o inventário com rocha, cristal, madeira, mudas e ferramentas. |
| F113 | 1, 2 e 3 selecionam rocha, cristal e madeira. O botão direito coloca o bloco selecionado. |
| F114 | A roda do mouse percorre os mesmos materiais nos dois sentidos. |
| F120 | 5, 6 e 7 equipam mão, machado e picareta. Ferramentas devem ser fabricadas primeiro. |
| F124 | O inventário mostra os usos e as propriedades do material selecionado. |
| F128 | Segurar o botão esquerdo extrai o bloco após o tempo do material; soltar ou mudar a mira cancela o progresso anterior. |
| F130 | Machado acelera troncos; picareta acelera rocha e cristal. |
| F151 | L fabrica uma picareta por 1 madeira e 2 rochas. |
| F152 | J fabrica um machado por 2 madeiras e 1 rocha. |

K salva as ferramentas, o equipamento, o material selecionado, as mudas em crescimento e a geometria editada. Falta de ingredientes ou ferramenta já fabricada não desconta recursos. Com diagnóstico ligado, filtre `event=tool_craft`, `event=tool_equip`, `event=mining_start`, `event=sapling_plant` e `event=sapling_grow`. O cenário automatizado atual continua cobrindo a caminhada; este lote não acrescenta um cenário de Play automatizado.

### Próximos 50 requisitos

Os itens abaixo são a fila de implementação. F003 já está implementado para mundos novos e aguarda seu Play no Unreal. Os demais itens deste bloco seguem pendentes.

#### Lote 1 · Voxel Engine e escala

| ID | Entrega |
| --- | --- |
| F003 | Expansão além do eixo leste · código publicado, Play pendente |
| F039 | Texturas por material |
| F040 | Visibilidade por câmera |
| F041 | Oclusão |
| F042 | Detalhe por distância |
| F043 | Distância de renderização |
| F044 | Distância de simulação |
| F022 | Catálogo de blocos · código publicado, Play pendente |
| F023 | Propriedades de blocos · código publicado, Play pendente |
| F033 | Dureza configurável · código publicado, Play pendente |

#### Lote 2 · Living World

| ID | Entrega |
| --- | --- |
| F008 | Montanhas · implementado, Play pendente |
| F009 | Colinas · implementado, Play pendente |
| F010 | Planícies · implementado, Play pendente |
| F018 | Camadas geológicas · implementado, Play pendente |
| F019 | Minério por profundidade · implementado, Play pendente |
| F020 | Transições de biomas · implementado, Play pendente |
| F072 | Espécies de árvores · implementado, Play pendente |
| F074 | Grama de superfície · implementado, Play pendente |
| F075 | Flores · implementado, Play pendente |
| F086 | Nuvens · implementado, Play pendente |

#### Lote 3 · Player Interaction

| ID | Entrega |
| --- | --- |
| F099 | Corrida · código publicado, Play pendente |
| F101 | Agachamento · código publicado, Play pendente |
| F112 | Barra de nove slots |
| F115 | Pilhas de itens |
| F116 | Limites por pilha |
| F117 | Arrastar itens |
| F118 | Dividir pilha |
| F122 | Soltar itens |
| F123 | Recolher itens |
| F129 | Feedback de mineração |

#### Lote 4 · Survival

| ID | Entrega |
| --- | --- |
| F140 | Livro de receitas |
| F142 | Estação térmica |
| F143 | Combustível |
| F144 | Refinar minério |
| F145 | Cozinhar alimentos |
| F164 | Durabilidade · ferramentas têm usos e registram desgaste no save, Play pendente |
| F166 | Vida · HUD, dano e recuperação, Play pendente |
| F167 | Fome · gasto por atividade e dano por inanição, Play pendente |
| F170 | Alimentação |
| F171 | Regeneração |

#### Lote 5 · Living Entities

| ID | Entrega |
| --- | --- |
| F220 | Fauna associada à região |
| F236 | Movimento autônomo |
| F237 | Navegação sobre voxels |
| F238 | Obstáculos e bordas |
| F239 | Detecção de jogador |
| F245 | Fuga |
| F248 | Surgimento por bioma |
| F249 | Descarregamento de entidades |
| F251 | Ataque corpo a corpo |
| F258 | Intervalo de ataques |

### Continuação do backlog

Depois dos 50 itens acima, veja os [próximos 150 requisitos](docs/REQUISITOS_PROXIMOS_150.md), em 15 lotes. Esses itens estão planejados e não entram no contador de funcionalidades concluídas.

### Catálogo de blocos

F022, F023 e F033: IDs do save ficam explícitos e a mesma definição em C++ reúne cor, solidez, recurso, dureza e ferramenta preferida. As cores, os tempos e os recursos dos blocos existentes foram mantidos. Testes C++ aprovados; Play no Unreal pendente.

### Movimento

Segure Shift e avance para correr. Segure Ctrl para agachar. O personagem anda mais devagar e a câmera baixa. Se não houver espaço acima, soltar Ctrl mantém o personagem agachado até sair do obstáculo. Com `-EstratosDebug`, filtre `event=locomotion` para ver as mudanças de estado.

### Fluxo de implementação

1. Escolher o próximo item na fila e implementar as dependências necessárias.
2. Implementar em mudanças pequenas e publicar commits diretamente na `main`.
3. Rodar os testes C++ aplicáveis. Para mudanças que afetam o jogo, validar a compilação e o Play no Unreal 5.8.
4. Atualizar o status no README. Marcar **OK** após validar o aceite e registrar a evidência; quando depender do editor, anotar **Play pendente**.


### Expansão em quatro direções

Mundos novos usam a revisão 4. A partir da ilha inicial, o terreno continua também para norte, sul e oeste. A expansão a leste e o vão original até o posto são preservados. Os saves das revisões 1 a 3 continuam com o terreno anterior.


### Pacote de locomoção e sobrevivência

- Na água, use WASD para nadar, Espaço para subir e Ctrl para mergulhar. O HUD mostra vida e oxigênio. Após 12 segundos submerso, começa o dano por afogamento. Voltar à superfície recupera o ar.
- Quedas acima de quatro blocos causam dano ao tocar o chão. Em áreas altas, 15 segundos exposto à neve forte começam a causar dano por frio. Abrigo e tempo seco reduzem a exposição.
- A morte interrompe a movimentação. Após um segundo, o personagem volta ao ponto inicial com vida e ar cheios e mantém o inventário. Vida, ar e exposição são estados da sessão.
- No Play, valide a natação e o mergulho no lago em X=320, a recuperação de ar na superfície, o dano por queda em chão seco, o frio durante a neve e o retorno ao ponto inicial.

### Pacote de fabricação e ferramentas

- Abra o inventário com **I**. **P** transforma uma madeira em quatro tábuas. **Shift+P** usa toda a madeira disponível. Selecione tábuas com **4** e coloque com o botão direito. Minere as tábuas para recuperá-las.
- **B** fabrica a pá (1 madeira + 1 rocha). Equipe com **8** para escavar areia e neve mais rápido.
- **H** fabrica a enxada (2 madeiras + 2 rochas). Equipe com **9**, mire no topo de grama ou turfa e pressione **T** para preparar o solo.
- **L** fabrica a picareta (1 madeira + 2 rochas). Equipe com **7** para coletar minério azul na caverna. Cristais da superfície continuam disponíveis à mão.
- No Play, confira a produção simples e em lote, coloque e recolha tábuas, compare a pá com a mão e salve com **K** para verificar o inventário e as edições ao reabrir.


### Bancada, durabilidade e reparo

No inventário (**I**), pressione **U** para fabricar uma bancada por quatro tábuas. Selecione com **0** e coloque com o botão direito. Ferramentas novas têm 64 usos. Minerar com a ferramenta equipada ou preparar solo com a enxada consome um uso. Perto de uma bancada instalada, equipe a ferramenta e pressione **R** para restaurar os usos por uma rocha.

No Play, fabrique e coloque a bancada, gaste alguns usos, pressione **R** longe e perto dela e verifique a contagem no inventário. Salve com **K** e reabra para conferir o desgaste e a bancada. Ferramentas de saves anteriores à mudança começam com todos os usos.

### Alimentação, energia e descanso

- Algumas folhas de árvores de copa larga rendem bagas ao serem mineradas. Confira o saldo em **I** e pressione **F** para comer. As bagas repõem alimento e saturação. A saturação absorve o gasto antes da fome.
- Correr e nadar gastam energia mais rápido. A corrida fica indisponível com energia baixa. Parar em solo seco recupera energia mais rápido e regenera vida se o alimento estiver acima de 75%, o ar estiver cheio e o personagem estiver aquecido.
- O save guarda as bagas. Vida, alimento, saturação e energia são estados da sessão e voltam aos valores iniciais ao renascer.
- No Play, colete bagas no bosque, corra até esgotar a energia inicial, pare para recuperar e coma com **F**. Confira os valores no HUD e o saldo no inventário.

### Cultivo de bagas

Equipe a enxada com **9**, mire no topo de grama ou turfa e pressione **T** para preparar o solo. Com uma baga no inventário, mantenha a mira no topo do canteiro e pressione **Y** para plantar. A planta passa por três estágios. Quando ficar vermelha, pressione **Y** novamente para colher três bagas.

O crescimento base leva 36 segundos com o chunk visível, ou 18 segundos com água até duas células do canteiro na mesma altura. Durante o dia e sem chuva, uma flor rosa a até três passos horizontais na mesma altura aumenta o ritmo das bagas em 50%. O bônus combina com a irrigação. Pressione **Y** no canteiro em crescimento para conferir se a polinização está ativa. O estágio e o tempo restante são incluídos no save com **K**. Para testar no Play, plante dois canteiros, um perto da água e outro longe, compare os estágios e colha depois de reabrir o save.


### Cereal e adubo

Prepare grama com a enxada (**T**) para obter um grão. Mire no canteiro e pressione **X** para plantar. O cereal fica dourado após 48 segundos com o chunk visível, ou 24 segundos com irrigação. Pressione **X** novamente para colher três grãos. **Shift+F** come um grão, e **F** continua comendo bagas. Os grãos ficam no save.

Pressione **Q** mirando no topo de um canteiro em crescimento para gastar uma muda como adubo e reduzir em 12 segundos o tempo de crescimento restante. Funciona com cereal e bagas. No Play, plante cereal em dois canteiros, aplique adubo em um, compare os estágios e teste a colheita e o consumo.


### Cultivo de raízes

Prepare a turfa do pântano com a enxada (**T**) para obter a primeira raiz. Use **Z** mirando no topo de um canteiro para plantar. As raízes amadurecem em 60 segundos com o chunk visível, ou em 30 segundos com irrigação. **Q** aplica adubo. Quando aparecer a raiz laranja, use **Z** para colher quatro unidades. **V** come uma raiz. O estoque e os canteiros ficam no save.


### Acampamento de exploração

Em mundos da revisão 15, procure dois abrigos nos campos a leste, entre **X=403 e X=423**. A semente coloca o acampamento em **Y=8** ou **Y=-8**. Um abrigo tem uma bancada de reparo e o outro tem um cristal exposto. Os blocos podem ser minerados ou alterados e seguem as regras normais do save. Mundos das revisões anteriores mantêm o terreno original.


### Comerciante do acampamento

Pressione **N** até selecionar **Acampamento** e siga a indicação do HUD até o primeiro abrigo, perto de **X=405**. No mapa (**M**), o marcador aparece enquanto o acampamento está selecionado ou depois que você visita o chunk. Ao se aproximar do comerciante junto à bancada, pressione **E** para trocar **1 cristal por 3 bagas**. A troca só é oferecida enquanto houver uma bancada no lugar original. Use **K** para salvar os novos saldos.


### Galeria abandonada

Mundos da revisão 16 têm uma galeria atrás da caverna, com piso de ardósia, apoios de madeira e duas salas laterais. Use **N** para encontrar a entrada da caverna em **X=89, Y=4**, desça e siga a leste pelo corredor até **X=133**. Há minério azul nas salas perto de **X=116** e **X=129**. Leve uma picareta. Saves anteriores preservam a caverna original.


### Relógio, mapa e suprimentos da galeria

O relógio do HUD acompanha o ciclo do mundo. Em mundos da revisão 16 ou posterior, pressione **N** até selecionar **Galeria**. O ponto aparece no mapa (**M**) enquanto estiver selecionado ou após você visitar o chunk.

Na revisão 17, a segunda sala tem um baú de suprimentos em **X=131, Y=7**. Mire nele e pressione **E** para recolher dois cristais e quatro bagas. Pressione **K** para salvar os itens e o baú aberto. Saves anteriores preservam a geração original.


### Assentamento dos campos

A revisão 18 acrescenta duas casas e uma praça junto ao caminho de ardósia em **X=438–446, Y=-32 a 15**, a leste do acampamento. A praça tem uma bancada de reparo e um cristal exposto. As construções são geradas por lotes e podem ser editadas como os demais blocos. Mundos anteriores mantêm seu terreno.


### Circuitos de automação

Pressione **O** para alternar entre as peças e use o botão direito para instalar por **1 rocha**. Encoste as peças pelas faces. **E** alterna o interruptor, dispara o botão por dois segundos ou consulta o sinal da peça. O sensor liga quando o jogador pisa nele, e o relógio alterna entre três segundos ligado e três desligado.

O sinal vai de 0 a 15, com perda de um nível por condutor. O repetidor recebe do oeste e envia sinal 15 para leste. A porta **E** recebe do oeste e do norte e só transmite para leste com as duas entradas ligadas. A lâmpada acende ao receber sinal. As peças e os interruptores ficam no save. O pulso do botão e a fase do relógio são estados da sessão.

No Play, conecte um interruptor, dois condutores e uma lâmpada. Depois acrescente um repetidor e uma porta **E** e confira as direções e as entradas usando a bússola.

### Âmbar da galeria

Em mundos da revisão 19, procure dois blocos alaranjados na segunda sala da galeria em **X=127–128, Y=9, Z=0**. Minere com picareta. No acampamento, **Shift+E** troca um âmbar por 12 bagas. **K** salva o saldo e o minério extraído.


### Planador

Abra o inventário com **I** e pressione **;** para fabricar um planador por quatro tábuas e duas madeiras. Durante uma queda, segure **Alt** para planar na direção da câmera. Soltar **Alt** retoma a queda normal. O planador fica no save. No Play, experimente a partir de uma encosta e compare um pouso planando com uma queda após soltar Alt.

### Passos por superfície

Os passos vêm da posição dos pés, com atenuação pela distância. Pedra, madeira, solo e neve têm timbres distintos, e a frequência dos passos acompanha a velocidade. No Play, caminhe sobre ardósia e tábuas, depois compare com areia e neve. Pare ou pule para conferir a interrupção dos passos.

### Som de mineração

Ao concluir a extração, o impacto sai da face quebrada. Minérios e cristais soam mais agudos, madeira tem um golpe mais grave e os demais materiais seguem o timbre da superfície. Soltar o botão antes de concluir a extração preserva o bloco e não toca o som de quebra.

### Fragmentos de mineração

Ao concluir a extração, pequenos fragmentos da cor do bloco saem da face atingida, giram e caem antes de desaparecer. Eles não têm colisão nem alteram o inventário. No Play, compare madeira e minério e solte o botão antes de quebrar para conferir que o efeito só aparece após a extração.

### Música ambiente

A primeira frase instrumental toca cerca de 12 segundos após entrar, e as seguintes tocam em intervalos de 54 segundos. A melodia muda conforme a luz do dia no início de cada frase.

### Retorno visual de interação

Ao segurar o botão esquerdo em um bloco que pode ser minerado, a ferramenta faz um movimento na tela e uma barra junto à mira mostra o avanço. Soltar o botão ou perder o alvo interrompe o efeito. Ao colocar um bloco com o botão direito, a mira pulsa em verde.

### Queda de folhas

Ao cortar troncos ou folhas, as folhas conectadas próximas caem se perderem o caminho até um tronco. O suporte alcança até cinco faces conectadas. A copa que permanece ligada à madeira continua no lugar. As folhas que caem automaticamente não entram no inventário, e sua remoção é gravada com **K**.
