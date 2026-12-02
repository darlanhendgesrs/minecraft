# Estratos V2

A V2 amplia a exploração e a construção sem perder o ciclo da V1 de coletar materiais, cruzar o vão e religar o posto. Status inicial de R09 a R18: pendente. Um PR por requisito, com evidência de teste; marcar OK depois de cumprir o aceite.

| ID | Entrega | Critério de aceite |
| --- | --- | --- |
| R09 | Travessia fluida | Medir o tempo de frame no mesmo percurso, hardware e configuração antes e depois. Alvo inicial: reduzir em 50% o tempo no percentil 95 dos frames nas travessias, se o engasgo for reproduzível. O jogador não cai através de chunks em preparação. |
| R10 | Mundo com três regiões | A mesma semente recria um bosque, uma região rochosa e um platô mineral. Todas têm acesso em uma partida nova, e a área inicial continua transitável. |
| R11 | Recursos de floresta e inventário | Cortar um tronco dá madeira, quebrar folhas pode dar mudas. Os itens aparecem no inventário e mantêm a quantidade ao salvar e carregar. |
| R12 | Fabricação e ferramentas | O jogador fabrica uma picareta e um machado por receitas próprias. Cada ferramenta reduz o tempo de coleta do material correspondente, e faltar ingredientes não consome recursos. |
| R13 | Cavernas e minério | Uma formação subterrânea acessível contém minério extraível. A mesma semente mantém a caverna no mesmo lugar e os túneis respeitam a colisão. |
| R14 | Ciclo de dia e noite | Sol, céu e iluminação mudam ao longo da partida. A posição no ciclo é restaurada ao carregar o save. |
| R15 | Criatura passiva original | Uma criatura percorre terreno válido, reage à aproximação e evita bordas; reaparece de forma previsível ao revisitar a região. |
| R16 | Sobrevivência leve | Cair ou sofrer dano reduz a vida; há uma forma de recuperação. Ao zerar a vida, o jogador volta a um ponto seguro com o inventário preservado. |
| R17 | Múltiplos mundos salvos | Criar dois mundos com sementes diferentes e alternar entre eles sem misturar terreno, inventário, horário ou progresso. O jogo reconhece o save de slot único da V1. |
| R18 | Menu inicial e primeiro percurso guiado | Pelo menu, criar ou continuar um mundo, ver controles e chegar ao primeiro posto. Uma pessoa deve conseguir concluir o percurso sem consultar o README. |

R10 amplia o bosque inicial e aproveita o sol estático como base para o ciclo de R14. Multiplayer, chefes e mundo infinito ficam para outra etapa.
