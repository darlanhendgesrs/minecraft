# Próximos 150 requisitos do Estratos

Continuação dos 50 itens no README. Os IDs correspondem ao [backlog mestre](https://chatgpt.com/share/6b101ce0-2eac-83eb-a8ff-09067d9bd3c3). Todos os itens abaixo começam como **pendentes**. Os lotes ordenam dependências; dentro de cada lote, o critério de aceite define o que será testado antes de marcar OK.

## Lote 11 · Voxel Engine

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F026 | Orientação de blocos | Blocos direcionais adotam a face escolhida e mantêm a orientação ao carregar. |
| F027 | Blocos transparentes | Uma janela permite ver a cena atrás dela sem ocultar as faces opacas necessárias. |
| F028 | Blocos semitransparentes | Dois blocos com transparência parcial se compõem corretamente em uma vista de referência. |
| F029 | Blocos com gravidade | Ao perder o suporte, o bloco cai e se estabiliza na primeira superfície válida. |
| F030 | Formas não cúbicas | Uma forma de meio bloco desenha e ocupa apenas o volume definido. |
| F031 | Colisão por tipo | O personagem colide com a forma cadastrada e atravessa elementos sem colisão. |
| F032 | Estado de bloco | Um bloco interativo troca de estado e mantém esse estado ao reabrir o mundo. |
| F034 | Resistência a explosões | A simulação remove blocos frágeis em um raio de teste e preserva os resistentes. |
| F035 | Atualização de vizinhos | Uma mudança acorda os vizinhos relevantes uma vez e termina sem ciclo infinito. |
| F047 | Trabalho paralelo | Dois jobs independentes progridem em paralelo e um resultado obsoleto é descartado. |

## Lote 12 · Living World — relevo e biomas

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F011 | Vales | A semente gera depressões navegáveis entre regiões mais altas. |
| F012 | Rios | Um curso de água gerado segue um trajeto contínuo no trecho de teste. |
| F013 | Lagos | Água fica contida numa depressão do terreno sem preencher regiões desconectadas. |
| F014 | Oceanos | Uma região oceânica tem costa contínua e fundo próprio. |
| F016 | Ravinas | Uma fenda estreita aparece no local previsto pela semente e tem colisão consistente. |
| F051 | Campos abertos | Um bioma plano tem vegetação esparsa e espaço para construir. |
| F054 | Bosque de casca clara | O bioma gera árvores originais de tronco claro e mantém a mesma distribuição por semente. |
| F056 | Deserto | O bioma tem solo seco e flora própria, sem árvores do bosque. |
| F057 | Savana | Vegetação espaçada e terreno seco distinguem a região no Play. |
| F059 | Pântano | Solo e vegetação se distribuem perto da água segundo regras do bioma. |

## Lote 13 · Living World — vegetação e céu

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F073 | Variações de árvore | Uma amostra da mesma espécie contém ao menos duas alturas ou copas distintas reproduzíveis. |
| F076 | Fungos | Fungos originais aparecem em áreas úmidas ou sombreadas e podem ser coletados. |
| F077 | Plantas de deserto | Plantas resistentes à seca aparecem apenas nos solos compatíveis. |
| F078 | Trepadeiras | Trepadeiras ficam presas ao suporte e se soltam quando ele é removido. |
| F080 | Queda de folhas | Copas sem conexão a um tronco desaparecem gradualmente sem afetar árvores vizinhas válidas. |
| F083 | Lua | A lua aparece no período noturno e segue uma trajetória no céu. |
| F084 | Fases lunares | O aspecto da lua muda conforme os dias e o ciclo é restaurado no save. |
| F085 | Estrelas | As estrelas aparecem após o crepúsculo e desaparecem de dia. |
| F088 | Alvorada e crepúsculo | A cor da luz muda de forma gradual nos dois momentos. |
| F089 | Neblina | A distância em que a neblina aparece muda de acordo com a região e permanece legível em movimento. |

## Lote 14 · Living World — clima e fluidos

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F090 | Chuva | O tempo chuvoso produz precipitação ao ar livre sem chover sob teto sólido. |
| F091 | Tempestade | Um estado de tempestade altera visibilidade e precipitação e pode voltar à condição normal. |
| F092 | Raios e trovões | Eventos de relâmpago e trovão são sincronizados e respeitam o volume configurado. |
| F093 | Neve | A precipitação de neve aparece em regiões frias e respeita a cobertura. |
| F094 | Luz por voxel | Uma fonte atualiza a luz ao redor quando um obstáculo é colocado ou removido. |
| F095 | Luz artificial | Uma luminária colocável ilumina à noite e deixa de iluminar ao ser removida. |
| F196 | Água | Blocos de água são identificados por colisão e aparência separadas do solo. |
| F198 | Propagação de fluidos | O fluxo se espalha até o limite previsto, sem ultrapassar paredes. |
| F199 | Fluxo por gravidade | O líquido desce primeiro quando há espaço abaixo. |
| F200 | Correntes | Uma corrente exerce força na direção do fluxo sobre o personagem na água. |

## Lote 15 · Player Interaction — locomoção e inventário

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F097 | Câmera em terceira pessoa | Alternar câmera preserva o controle e limita a aproximação diante de paredes. |
| F102 | Natação | O personagem entra em estado de natação na água e sai ao voltar à terra. |
| F103 | Mergulho | O jogador sobe e desce na água sem prender a câmera na superfície. |
| F104 | Escalada de escadas | Uma escada permite subir e descer sem atravessar o bloco de apoio. |
| F105 | Escalada em trepadeiras | Uma trepadeira com suporte permite escalada e perde a função ao se soltar. |
| F107 | Espaços baixos | O jogador atravessa aberturas compatíveis com a cápsula agachada. |
| F110 | Animação de interação | Quebrar e colocar blocos produzem feedback visual da mão ou ferramenta. |
| F119 | Transferência rápida | O atalho move o que cabe para o contêiner e conserva o excedente. |
| F121 | Mão secundária | Equipar um item auxiliar preserva a ferramenta principal e o save. |
| F125 | Contêineres | Dois contêineres conservam conteúdos independentes ao reabrir o mundo. |

## Lote 16 · Player Interaction — construir e coletar

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F182 | Degraus | Peças inclinadas permitem subir sem pular e respeitam a orientação salva. |
| F183 | Lajes | Meias peças podem ocupar posições definidas sem sobrepor volumes. |
| F184 | Portas | Abrir permite passagem, fechar bloqueia; o estado é salvo. |
| F185 | Alçapões | A peça abre na orientação correta e alterna a colisão. |
| F186 | Cercas | Tramos vizinhos se conectam e impedem passagem de criaturas terrestres. |
| F187 | Portões | O portão se conecta à cerca e libera passagem apenas quando aberto. |
| F188 | Muros | Peças de muro se conectam aos vizinhos previstos e mantêm a colisão nas juntas. |
| F189 | Painéis de vidro | Painéis se conectam e exibem o cenário atrás com bloqueio de passagem. |
| F134 | Partículas de mineração | A aparência das partículas corresponde ao material e para ao interromper a ação. |
| F135 | Som de mineração | Dois materiais distintos produzem sons originais diferentes no momento do acerto. |

## Lote 17 · Survival — ferramentas e fabricação

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F131 | Nível mínimo de ferramenta | Um minério difícil só fornece recurso quando a ferramenta atinge o nível necessário. |
| F133 | Tabelas de recursos | A mesma semente e ação reproduzem o resultado da distribuição configurada. |
| F136 | Fabricação no inventário | Uma interface compacta fabrica uma receita simples sem bancada. |
| F137 | Bancada de fabricação | Receitas maiores são habilitadas somente quando o jogador usa a bancada original. |
| F138 | Receitas por posição | Mover um ingrediente para uma posição inválida impede a fabricação sem gastar itens. |
| F139 | Receitas sem posição fixa | A mesma combinação funciona em ordens diferentes. |
| F141 | Fabricação em quantidade | Fabricar várias unidades consome a quantidade correta e respeita a capacidade. |
| F153 | Pá | A pá acelera a coleta de solo adequado em relação à mão. |
| F154 | Enxada | A enxada prepara solo cultivável e não altera pedra. |
| F165 | Reparo | O reparo restaura durabilidade, aplica o custo previsto e não duplica ferramentas. |

## Lote 18 · Survival — riscos e recuperação

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F168 | Saturação alimentar | Dois alimentos com a mesma recuperação imediata podem sustentar o jogador por tempos diferentes. |
| F169 | Energia por atividade | No mesmo percurso, correr consome mais energia que caminhar. |
| F172 | Dano de queda | Uma queda curta é segura e uma queda acima do limite reduz vida. |
| F173 | Afogamento | Permanecer submerso após esgotar o ar reduz a vida. |
| F174 | Oxigênio | O indicador diminui submerso e recupera ao respirar. |
| F175 | Dano por fogo | Contato com calor definido inicia dano temporário, que pode ser interrompido. |
| F177 | Dano por frio | Tempo em ambiente frio sem proteção causa dano após o aviso. |
| F178 | Morte | Chegar a zero vida encerra as ações e abre o estado de derrota. |
| F179 | Renascimento | Ao reaparecer, o jogador nasce num local seguro e configurável. |
| F190 | Descanso | Um ponto de descanso só pode ser usado em condições válidas e atualiza o renascimento. |

## Lote 19 · Living Entities — fauna

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F206 | Herbívoro da pradaria | Uma espécie original pasta em terreno válido e evita colisões. |
| F209 | Ave terrestre | Uma ave original faz trajetos curtos e muda o ritmo ao detectar perigo. |
| F214 | Fauna pequena | Uma criatura pequena tem alcance de detecção e fuga próprios. |
| F217 | Peixes | Peixes permanecem em água e recuperam um trajeto quando um bloco os bloqueia. |
| F240 | Campo de visão | Um alvo fora do cone visual não é detectado por visão. |
| F241 | Percepção sonora | Um evento de som detectável altera o estado da criatura dentro do alcance. |
| F246 | Comportamento em grupo | Três criaturas mantêm coesão sem ocupar a mesma posição. |
| F276 | Alimentar animais | A espécie aceita seu alimento definido e consome apenas uma unidade. |
| F277 | Reprodução | Duas criaturas elegíveis produzem um filhote após o intervalo configurado. |
| F278 | Filhotes | Um filhote tem comportamento e tamanho próprios e mantém a idade ao salvar. |

## Lote 20 · Living Entities — ameaças e combate

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F221 | Inimigo noturno terrestre | Uma criatura original surge nas condições noturnas definidas e pode ser evitada. |
| F222 | Inimigo à distância | Uma criatura original usa projéteis com alcance e intervalo verificáveis. |
| F224 | Criatura escaladora | Uma criatura original persegue pelo obstáculo previsto sem atravessá-lo. |
| F242 | Perseguição | Um inimigo segue o alvo detectado e abandona a perseguição após perder contato. |
| F243 | Ataque de criatura corpo a corpo | O ataque aplica dano apenas quando o alvo está ao alcance. |
| F244 | Ataque de criatura à distância | O ataque respeita linha de visão e intervalo. |
| F247 | Surgimento baseado em luz | Uma área iluminada bloqueia o nascimento quando a regra exige escuridão. |
| F252 | Ataque à distância do jogador | O disparo consome munição e erra quando a mira está fora do alvo. |
| F253 | Projéteis | O projétil respeita trajetória e colisão e só resolve um impacto. |
| F255 | Recuo | Um impacto elegível desloca o alvo sem atravessar obstáculos. |

## Lote 21 · World Expansion — agricultura

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F261 | Preparar solo | Solo válido muda para estado cultivável com a ferramenta. |
| F262 | Plantar sementes | Plantar consome a semente somente quando há espaço e solo válidos. |
| F263 | Estágios de cultivo | A planta progride por estágios salvos, respeitando o tempo da simulação. |
| F264 | Irrigação | Solo perto de água mantém umidade e apresenta diferença no crescimento. |
| F265 | Adubo | Aplicar adubo válido acelera o crescimento e consome uma unidade. |
| F266 | Cultivo de cereal | Uma cultura original é plantada, amadurece e pode ser colhida. |
| F267 | Cultivo de raiz | Uma segunda cultura tem rendimento e tempo diferentes. |
| F274 | Colheita | Colher cedo e colher no ponto produzem resultados distintos segundo a regra. |
| F275 | Polinização | Uma criatura polinizadora aumenta o crescimento em plantas próximas compatíveis. |
| F279 | Crescimento de animais | O filhote se torna adulto quando completa o período configurado, inclusive após carregar. |

## Lote 22 · World Expansion — estruturas e comércio

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F286 | Assentamentos | A semente posiciona um assentamento original navegável sem cortar o terreno existente de modo inválido. |
| F289 | Galerias abandonadas | Galerias originais são acessíveis e mantêm o mesmo traçado na mesma semente. |
| F290 | Salas subterrâneas | Encontrar uma sala original com acesso e recompensa definidos. |
| F298 | Conjuntos subterrâneos | Várias salas conectadas mantêm rotas navegáveis e colisão coerente. |
| F300 | Acampamentos | Um acampamento original aparece em terreno válido e não é duplicado ao revisitar. |
| F301 | Habitantes | Habitantes originais aparecem nas áreas destinadas a eles e mantêm a identidade. |
| F302 | Ofícios | O ofício influencia o comportamento e as ofertas de um habitante. |
| F303 | Estação de trabalho de NPC | O habitante reserva e usa a estação sem duplicar o vínculo. |
| F304 | Troca | Confirmar uma troca transfere exatamente os recursos anunciados. |
| F305 | Recurso de troca | O saldo de troca é independente dos recursos de construção e persiste no save. |

## Lote 23 · World Expansion — exploração, transporte e áudio

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F373 | Relógio | O item ou HUD indica a fase do dia e coincide com o sol. |
| F374 | Mapa de ponto de interesse | Uma indicação leva a um ponto de interesse gerado, com distância coerente. |
| F376 | Contêiner com saque | O conteúdo é gerado uma vez e permanece reduzido após ser recolhido. |
| F379 | Recursos raros | A semente produz ao menos um depósito verificável, sem tornar todo depósito raro. |
| F380 | Marcos de exploração | A primeira descoberta registra o marco uma vez e mantém o registro ao carregar. |
| F351 | Embarcação simples | Entrar e sair de uma embarcação é possível enquanto ela permanece em água válida. |
| F359 | Planador | O personagem reduz a velocidade de queda ao planar e encerra o voo ao tocar o solo. |
| F381 | Música ambiente | Faixas originais alternam entre exploração e pausa com volume configurável. |
| F382 | Passos por superfície | Caminhar em dois materiais dispara tipos de passo distintos. |
| F389 | Áudio espacial | O som muda de volume e posição percebida conforme o jogador se desloca. |

## Lote 24 · Advanced Gameplay — automação

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F331 | Rede de energia | Uma fonte ativa um consumidor conectado e desativa quando a conexão é rompida. |
| F332 | Condutores | Condutores vizinhos transportam sinal apenas pelas conexões válidas. |
| F333 | Nível de sinal | O nível se propaga segundo as regras do circuito e é exibido para diagnóstico. |
| F334 | Interruptor | O estado ligado ou desligado permanece após reabrir o mundo. |
| F335 | Botão temporário | Pressionar envia um pulso e ele termina no intervalo configurado. |
| F336 | Sensor de pressão | Um corpo elegível ativa o sensor; retirar o peso desliga. |
| F338 | Repetição de sinal | O repetidor restaura o nível em uma direção, com atraso previsível. |
| F340 | Portas lógicas | A saída reproduz a tabela verdade da porta escolhida. |
| F347 | Lâmpada controlada | Acende e apaga quando recebe os sinais previstos. |
| F348 | Relógio de circuito | Gera pulsos periódicos e pode ser desabilitado sem deixar um pulso preso. |

## Lote 25 · Multiplayer & Extensibility — base cooperativa

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| F422 | Sessão online | Dois clientes entram no mesmo mundo e visualizam um ao outro. |
| F423 | Servidor dedicado | Uma sessão aceita jogadores sem uma instância com interface gráfica. |
| F424 | Sessão privada | Uma sessão restringida recusa quem não tem acesso. |
| F425 | Lista de servidores | Entradas refletem disponibilidade e permitem tentar conexão. |
| F426 | Replicação de jogadores | O segundo cliente observa movimento consistente nas ações básicas. |
| F427 | Replicação de blocos | Uma edição autorizada chega aos dois clientes na mesma célula. |
| F428 | Replicação de criaturas | O servidor define o estado da criatura e os clientes convergem. |
| F429 | Replicação de inventário | Coleta, gasto e troca recebem confirmação do servidor sem duplicação. |
| F431 | Permissões de sessão | Um visitante sem permissão não consegue alterar blocos protegidos. |
| F434 | Cooperação no objetivo | Dois jogadores concluem juntos um objetivo e o progresso é consistente. |
