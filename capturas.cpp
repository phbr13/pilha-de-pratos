// capturas.cpp - gera as imagens (prints) do jogo para a documentacao.
// Abre a janela do jogo, monta cada cena usando as proprias regras do jogo
// (PegouPrato, PegouPratoBufe, FimDeJogo...) e salva o quadro em prints\NN_nome.png.
// Nao toca som. Compilar:
//   g++ -std=c++14 capturas.cpp Jogo.cpp Pilha.cpp Arvore.cpp ArvoreAVL.cpp Tela.cpp Musica.cpp -o capturas.exe -lgdiplus -lgdi32 -lwinmm -static
#include "Jogo.h"
#include "Tela.h"
#include "Pilha.h"
#include "Arvore.h"
#include "ArvoreAVL.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <windows.h>

// mesmas definicoes do Jogo.cpp
enum Estado { MENU, AJUDA, PREPARAR, MOSTRAR, JOGAR, SUBIU, MONTOU, FIM, RECORDES, NOME };
enum Modo { MODO_PILHA, MODO_BUFE };
struct Prato
{
    float x;
    float y;
    int cor;
    int valor;
    bool ativo;
};

extern Estado estado;
extern Modo modo, modoTela;
extern Pilha pilha;
extern Arvore pedido, mesa;
extern ArvoreAVL recordesBufe;
extern int ordemPedido[], nosPedido, sequencia[], quantidade, nivel, pontos, vidas, erroValor, mostrados;
extern float garcomX, dicaT, erroT, vooT, entregaT, tempo;
extern char nomeDigitado[];
extern Prato pratos[];
const int N_PRATOS = 30;   // MAX_PRATOS do Jogo.cpp
void NovoJogo(Modo m);
void NovaRodada();
void PegouPrato(Prato& p);
void PegouPratoBufe(Prato& p);
void FimDeJogo(const char* porque);
void GuardarRecorde(const char* nome);

static int falhas = 0;

// O roteiro decide quais pratos o garcom pega: os que caem perto dele sao
// tirados do caminho, para nao entrar na bandeja um prato que a cena nao pediu.
static void LiberaCaminho()
{
    for (int i = 0; i < N_PRATOS; i++)
    {
        float d = pratos[i].x - garcomX;
        if (d < 0) d = -d;
        if (pratos[i].ativo && d <= 24 && pratos[i].y > 120) pratos[i].ativo = false;
    }
}

static void Quadro(float dt)
{
    LiberaCaminho();
    ProcessarEventos();
    AtualizarJogo(dt);
    ComecarQuadro();
    DesenharJogo();
    MostrarQuadro();
}

static void Rodar(float segundos)
{
    for (float t = 0; t < segundos; t += 1.0f / 60) Quadro(1.0f / 60);
}

// roda ate a condicao valer (no maximo 'limite' segundos)
#define RODAR_ATE(cond, limite) { float _t = 0; while (!(cond) && _t < (limite)) { Quadro(1.0f / 60); _t += 1.0f / 60; } }

static void Salvar(const char* nome)
{
    ProcessarEventos();
    ComecarQuadro();
    DesenharJogo();
    char caminho[128];
    snprintf(caminho, sizeof(caminho), "prints\\%s.png", nome);
    bool ok = SalvarQuadro(caminho);
    MostrarQuadro();
    printf("%s %s\n", ok ? "salvo " : "FALHOU", caminho);
    if (!ok) falhas++;
}

static Prato Um(int cor, int valor)
{
    Prato p;
    p.x = garcomX;
    p.y = 0;
    p.cor = cor;
    p.valor = valor;
    p.ativo = false;
    return p;
}

int main()
{
    CreateDirectoryA("prints", NULL);
    IniciarTela("Pilha de Pratos", TELA_LARGURA, TELA_ALTURA);
    srand(2026);
    IniciarJogo();

    // 1. menu
    Rodar(1.0f);
    Salvar("01_menu");

    // 2. modo Pilha: a cortina mostra a ordem do chefe
    NovoJogo(MODO_PILHA);
    nivel = 2;
    NovaRodada();
    RODAR_ATE(estado == MOSTRAR && mostrados == quantidade, 8);
    Rodar(0.6f);
    Salvar("02_pilha_cortina");

    // 3. modo Pilha: bandeja com os primeiros pratos certos (de tras para frente)
    RODAR_ATE(estado == JOGAR, 10);
    Rodar(2.2f);
    garcomX = 190;
    Prato p1 = Um(sequencia[quantidade - 1], 0);
    PegouPrato(p1);
    Rodar(0.5f);
    Prato p2 = Um(sequencia[quantidade - 2], 0);
    PegouPrato(p2);
    Rodar(0.35f);
    Salvar("03_pilha_bandeja");

    // 4. modo Pilha: entrega ao chefe, prato a prato, pelo topo
    while (estado == JOGAR && pilha.Tamanho() < quantidade)
    {
        Prato p = Um(sequencia[quantidade - 1 - pilha.Tamanho()], 0);
        PegouPrato(p);
        Rodar(0.25f);
    }
    RODAR_ATE(estado == SUBIU && pilha.Tamanho() <= quantidade - 2 && entregaT > 0.45f, 6);
    Salvar("04_pilha_entrega");

    // 5. modo Bufe: raiz e primeiro filho no lugar certo
    NovoJogo(MODO_BUFE);
    nivel = 3;
    NovaRodada();
    RODAR_ATE(estado == JOGAR, 10);
    Rodar(2.0f);
    garcomX = 230;
    Prato b1 = Um(0, ordemPedido[0]);
    PegouPratoBufe(b1);
    Rodar(1.0f);
    Prato b2 = Um(0, ordemPedido[1]);
    PegouPratoBufe(b2);
    Rodar(1.0f);
    Salvar("05_bufe_certo");

    // 6. modo Bufe: um prato cujo pai ainda nao esta na mesa (fora de ordem)
    int fora = -1;
    for (int i = nosPedido - 1; i >= 0 && fora == -1; i--)
    {
        int X = ordemPedido[i];
        if (!mesa.EstaNaArvore(X) && !mesa.EstaNaArvore(pedido.Pai(X))) fora = X;
    }
    if (fora != -1)
    {
        Prato b3 = Um(0, fora);
        PegouPratoBufe(b3);
        Rodar(0.35f);
        Salvar("06_bufe_erro");
    }
    else
    {
        printf("FALHOU 06_bufe_erro (nenhum prato fora de ordem)\n");
        falhas++;
    }

    // 7. modo Bufe: dica (ESPACO) mostrando os pratos que cabem agora
    RODAR_ATE(erroT <= 0, 5);
    Rodar(0.8f);
    dicaT = 2.5f;
    Rodar(0.5f);
    Salvar("07_bufe_dica");

    // 8. fim de partida que entra no Top 10: o jogador digita o nome
    recordesBufe.Destroi();
    recordesBufe.Insere(320, 1, "Pedro");
    recordesBufe.Insere(540, 2, "Guilherme");
    recordesBufe.Insere(610, 2, "Bruno");
    recordesBufe.Insere(780, 3, "Kau\xE3");
    recordesBufe.Insere(950, 3, "Bruno");
    recordesBufe.Insere(1120, 4, "Pedro");
    recordesBufe.Insere(1300, 4, "Guilherme");
    pontos = 1840;
    FimDeJogo("O tempo acabou.");
    Rodar(0.5f);
    strcpy(nomeDigitado, "Kau\xE3");
    Rodar(0.3f);
    Salvar("08_nome");

    // 9. recordes: o Top 10 e a AVL desenhada
    GuardarRecorde(nomeDigitado);
    modoTela = MODO_BUFE;
    estado = RECORDES;
    Rodar(0.6f);
    Salvar("09_recordes");

    FecharTela();
    printf("%s\n", falhas == 0 ? "Pronto: 9 imagens na pasta prints." : "Alguma imagem falhou.");
    return falhas;
}
