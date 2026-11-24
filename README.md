# 🍽️ Pilha de Pratos

Jogo 2D em C++ ambientado no **Restaurante Universitário (RU) da UFSCar**. Um garçom pega no ar os pratos que caem, e um chefe bravo cobra que tudo seja entregue do jeito certo. Cada modo do jogo é construído em cima de uma estrutura de dados.

Projeto da disciplina **Algoritmos e Estruturas de Dados 1** (UFSCar), feito em três fases: a primeira estrutura (Pilha), a segunda estrutura (Árvore Binária de Busca) e a versão final do jogo.

<p align="center">
  <img src="docs/prints/01_menu.png" width="640" alt="Menu do jogo">
</p>

**[▶ Teaser no YouTube](https://youtu.be/dplMUETV40o)** · **[Baixar o executável (Windows)](https://drive.google.com/file/d/1UkMqv2YO5q2QrnGihI2MaYhEZ6k8aUHo/view?usp=drive_link)** · **[Documentação da entrega (PDF)](docs/Pilha_de_Pratos_Entrega_Final.pdf)**

---

## Sumário

- [Os dois modos](#os-dois-modos)
- [Como jogar](#como-jogar)
- [Como compilar](#como-compilar)
- [As estruturas de dados](#as-estruturas-de-dados)
- [Organização do código](#organização-do-código)
- [O que entrou na versão final](#o-que-entrou-na-versão-final)
- [Dificuldades no caminho](#dificuldades-no-caminho)
- [Equipe](#equipe)

---

## Os dois modos

### Modo Pilha (Fase 1)

Uma cortina mostra a ordem em que o chefe quer receber os pratos coloridos. Todo prato pego vai para o **topo** da bandeja, e o chefe também recebe **pelo topo**. Por isso o jogador precisa empilhar de trás para frente: o primeiro prato pedido tem que ser o último a entrar.

| A cortina mostra o pedido | A bandeja sendo montada | A entrega, prato a prato |
|:-:|:-:|:-:|
| ![Cortina](docs/prints/02_pilha_cortina.png) | ![Bandeja](docs/prints/03_pilha_bandeja.png) | ![Entrega](docs/prints/04_pilha_entrega.png) |

### Modo Bufê da Árvore (Fase 2)

Os pratos têm números, e o chefe pede uma **Árvore Binária de Busca** montada na mesa. Cada prato pego é inserido pela regra da ABB: menor à esquerda, maior à direita. Como a forma da árvore depende da ordem de inserção, o jogador precisa pegar a raiz primeiro e sempre o pai antes dos filhos.

| Prato no lugar certo | Prato fora de ordem | Dica (ESPAÇO) |
|:-:|:-:|:-:|
| ![Certo](docs/prints/05_bufe_certo.png) | ![Erro](docs/prints/06_bufe_erro.png) | ![Dica](docs/prints/07_bufe_dica.png) |

Os dois modos têm 3 vidas, tempo limite e dificuldade que sobe a cada nível. Cada modo tem seu próprio Top 10, e quem entra no ranking digita o nome.

| Entrou no Top 10 | Recordes |
|:-:|:-:|
| ![Nome](docs/prints/08_nome.png) | ![Recordes](docs/prints/09_recordes.png) |

---

## Como jogar

**Jeito mais fácil:** baixe o [executável](https://drive.google.com/file/d/1UkMqv2YO5q2QrnGihI2MaYhEZ6k8aUHo/view?usp=drive_link), extraia o `.zip` e abra o `pilha.exe` (a pasta `imagens` precisa ficar ao lado dele). Se o Windows avisar que protegeu o computador, clique em *Mais informações* → *Executar assim mesmo* — o programa não tem assinatura digital.

| Tecla | O que faz |
|---|---|
| `ENTER` | Modo Pilha |
| `B` | Modo Bufê da Árvore |
| `←` `→` ou `A` `D` | Mover o garçom |
| `ESPAÇO` | Pilha: descarta o prato do topo · Bufê: mostra a dica |
| `H` | Como jogar |
| `R` | Recordes |
| `M` | Liga/desliga o som |
| `-` `+` | Volume (fica salvo entre partidas) |
| `ESC` | Voltar / sair |

O menu também funciona com o mouse.

---

## Como compilar

O jogo roda no **Windows** e não usa nenhuma biblioteca de jogos: só a API do Windows (Win32), o GDI+ para desenhar e a `winmm` para o som — todas já vêm no sistema.

Com o g++ do [MSYS2 / MinGW-w64](https://www.msys2.org/):

```bash
g++ -std=c++14 main.cpp Jogo.cpp Pilha.cpp Arvore.cpp ArvoreAVL.cpp Tela.cpp Musica.cpp -o pilha.exe -lgdiplus -lgdi32 -lwinmm -static
./pilha.exe
```

Ou dê dois cliques em `rodar.bat`, que compila e abre o jogo.

### Testes

Os TADs têm programas de teste próprios, sem interface gráfica (rodam em qualquer sistema):

```bash
g++ -std=c++14 teste_arvore.cpp Arvore.cpp -o teste_arvore && ./teste_arvore
g++ -std=c++14 teste_avl.cpp ArvoreAVL.cpp Arvore.cpp -o teste_avl && ./teste_avl
```

### Prints

`capturas.cpp` gera as imagens de `docs/prints`: abre o jogo, monta cada cena com as próprias regras do jogo e salva a janela em PNG.

```bash
g++ -std=c++14 capturas.cpp Jogo.cpp Pilha.cpp Arvore.cpp ArvoreAVL.cpp Tela.cpp Musica.cpp -o capturas.exe -lgdiplus -lgdi32 -lwinmm -static
./capturas.exe
```

---

## As estruturas de dados

A ideia que guiou o projeto: **uma estrutura de dados só é indispensável quando a restrição dela vira a regra do jogo.**

### Pilha — `Pilha.h` / `Pilha.cpp`

Lista encadeada: cada nó guarda a cor do prato (`valor`) e aponta para o nó de baixo (`next`). A pilha guarda só o ponteiro `topo` e o `tamanho`.

<p align="center"><img src="docs/diagramas/pilha.png" width="560" alt="Pilha encadeada"></p>

| Operação | Onde o jogo usa |
|---|---|
| `Empilhar(cor)` | Todo prato que cai na bandeja |
| `Desempilhar()` | ESPAÇO descarta o topo; na entrega, o topo vai para o chefe |
| `Topo()` | Na entrega, compara o topo com o prato que o chefe pediu |
| `Tamanho()` | Pilha cheia começa a entrega; altura da bandeja na tela |
| `EstaVazia()`, `Limpar()` | Fim da entrega; pedido recusado (a pilha desaba); novo nível |

**Por que pilha:** o chefe recebe pelo topo, então os pratos saem na ordem inversa da que entraram. E um erro no meio da pilha só se corrige descartando todos os pratos de cima.

### Árvore Binária de Busca — `Arvore.h` / `Arvore.cpp`

O modo Bufê usa duas ABBs: `pedido` (a árvore que o chefe quer) e `mesa` (a que o jogador monta). O jogo usa a propriedade de que **os mesmos valores, inseridos em ordens diferentes, formam árvores diferentes**.

<p align="center"><img src="docs/diagramas/abb.png" width="640" alt="Três ordens, três formas"></p>

| Operação | Onde o jogo usa |
|---|---|
| `Insere(X)` | Cada prato pego; sorteio do pedido |
| `ContidaEm(outra)` | Confere se o prato parou no mesmo lugar que no pedido |
| `MesmaForma(outra)` | Confere se a mesa ficou igual ao pedido (fim do nível) |
| `Remove(X)` | Tira da mesa o prato que caiu no lugar errado |
| `Pai(X)` | Dica e mensagem de erro ("o 84 precisava vir antes do 43") |
| `PreOrdem(v)` | Lista dos pratos do pedido, com a raiz primeiro |

`ContidaEm` percorre as duas árvores ao mesmo tempo, com quatro casos: a mesa não tem nó ali (nada a conferir); a mesa tem e o pedido não (lugar que não existe); valores diferentes (parou no lugar de outro); valores iguais (confere as subárvores). Num pedido de 6 pratos há 720 ordens de pegar os pratos, e só 20 montam a árvore pedida.

### Recordes

O Top 10 de cada modo fica numa Árvore AVL (`ArvoreAVL.h` / `ArvoreAVL.cpp`), com a chave (pontos, ordem da partida) para que empates não se percam. É um detalhe da versão final: as estruturas centrais do jogo são a Pilha e a ABB.

---

## Organização do código

<p align="center"><img src="docs/diagramas/arq.png" width="640" alt="Unidades de software"></p>

| Arquivo | O que faz |
|---|---|
| `Pilha.*` | TAD Pilha (lista encadeada) |
| `Arvore.*` | TAD Árvore Binária de Busca |
| `ArvoreAVL.*` | TAD Árvore AVL dos recordes |
| `Jogo.*` | Regras dos dois modos, níveis, pontuação, vidas, tempo e desenho das telas |
| `Tela.*` | Janela do Windows, teclado, mouse e desenho (GDI+) |
| `Musica.*` | Música e efeitos gerados por código, numa thread própria (waveOut) |
| `main.cpp` | Laço principal: eventos → regras → desenho |
| `teste_*.cpp` | Testes dos TADs |
| `capturas.cpp` | Gera os prints da documentação |
| `imagens/` | Sprites e cenários em pixel art |

O `Jogo.cpp` nunca mexe nos ponteiros das estruturas nem chama o Windows diretamente: só usa as operações públicas dos TADs e funções simples da `Tela`.

---

## O que entrou na versão final

- **Som:** música e efeitos sonoros gerados pelo próprio código; a música acelera e ganha camadas conforme o nível sobe. Volume ajustável e salvo.
- **Menu e telas:** menu com mouse ou teclado; Como jogar, Recordes e Fim de jogo no mesmo estilo.
- **Visual:** pratos redesenhados, brilhos, pontos e tempo subindo na tela, corações que quebram.
- **Equilíbrio:** prato certo devolve 1 s; depois de um erro o tempo volta a pelo menos 60% e a sequência aparece de novo; o tempo que sobra vira pontos.
- **Recordes com nome:** quem entra no Top 10 digita o nome, e pontuações empatadas não somem mais do ranking.

## Dificuldades no caminho

- **Justificar a pilha:** nas primeiras ideias, um vetor faria o mesmo papel. A pilha só ficou necessária quando o chefe passou a receber pelo topo.
- **Justificar a árvore:** a primeira versão da Fase 2 usava a ABB só nos recordes, e com 10 pontuações uma lista resolveria. Por isso a árvore foi para dentro do jogo, no modo Bufê.
- **Empate nos recordes:** a ABB recusa valores repetidos, e uma partida empatada sumia do ranking.
- **Juntar as versões:** cada integrante mexeu numa cópia do jogo, e as versões foram unidas aos poucos.

---

## Equipe

Bacharelado em Ciência da Computação — UFSCar, ingresso 2026.

| Nome | RA |
|---|---|
| Bruno Silvestre Rodrigues | 858041 |
| Kauã Souza Siqueira | 858047 |
| Guilherme do Prado Sampaio | 858045 |
| Pedro Henrique Borges da Costa | 858027 |
