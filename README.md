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
| R08 | Progressão própria | Combinar materiais para construir um repetidor e ativar um posto distante. O HUD mostra a ligação concluída. |

## Arquitetura

- Domínio C++ contém IDs estáveis de materiais, coordenadas e armazenamento. Ar é zero. Um chunk contém 16 × 16 × 16 células. O domínio usa índices e coordenadas inteiras.
- A camada Unreal converte células para centímetros, cria a representação visual e trata entrada, colisão, feedback e salvamento. Uma malha por chunk evita um Actor por bloco. O modelo de dados é a fonte de verdade.
- Uma edição marca o chunk como sujo. Nas bordas, marca também cada vizinho face a face afetado. A geometria consulta ocupação dos vizinhos antes de emitir faces. Para o primeiro mapa, reconstrução síncrona é suficiente; medir antes de mover a geração para threads de trabalho.
- O terreno base procedural e as edições têm papéis diferentes. Carregar começa pela geração; as edições do save sobrepõem o terreno, incluindo células explicitamente transformadas em ar.
- Cada requisito entra em uma branch e em um PR contra a main do novo jogo. O repositório de Última Carga é separado. R01 é validado fora da engine; de R02 em diante o aceite inclui abrir e pressionar Play no Unreal.

## R01 entregue

Núcleo C++ e teste executável. Em um terminal com GCC ou Clang:

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/voxel_world_test.cpp -o /tmp/voxel_world_test
/tmp/voxel_world_test
```

## R02 no Unreal 5.8

Abra Estratos.uproject, aceite a compilação e pressione Play. Clique na janela de jogo e use WASD, mouse e Espaço para explorar a primeira ilha. O teste voxel_faces_test.cpp cobre faces internas e fronteiras entre chunks. A compilação do editor e a colisão ainda precisam ser verificadas no Unreal.
