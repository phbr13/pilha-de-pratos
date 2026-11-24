// Jogo.cpp - regras, niveis, pontuacao e desenho do Pilha de Pratos
// Dois modos: Pilha (Fase 1) e Bufe da Arvore (Fase 2, a ABB e a propria regra do jogo)
#include "Jogo.h"
#include "Pilha.h"
#include "Arvore.h"
#include "ArvoreAVL.h"
#include "Tela.h"
#include "Musica.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cmath>


const int LARGURA = 480;
const int ALTURA = 270;
const int CHAO = 262;
const int BARRA_CIMA = 26;
const int BARRA_BAIXO = 22;
const int BANDEJA = CHAO - 100 + 40;     // altura da bandeja do garcom
const int MAX_PRATOS = 30;

// ----- cores (0xRRGGBB) -----
const unsigned int COR_PRATO[4] = { 0x3B76F4, 0xE5383B, 0xFFD23F, 0xFF70B8 };
const unsigned int COR_BRILHO[4] = { 0x8FB2FF, 0xFF8C8E, 0xFFF0A0, 0xFFB8DC };
const unsigned int OURO = 0xF4B92A;
const unsigned int BRANCO = 0xFFFFFF;
const unsigned int CREME = 0xFBF1DC;
const unsigned int VERDE = 0x8FE388;
const unsigned int ROXO = 0x241833;

// ----- estados do jogo -----
enum Estado { MENU, AJUDA, PREPARAR, MOSTRAR, JOGAR, SUBIU, MONTOU, FIM, RECORDES, NOME };
enum Modo { MODO_PILHA, MODO_BUFE };

struct Prato
{
    float x;
    float y;
    int cor;
    int valor;          // numero do prato (so no modo Bufe)
    bool ativo;
};

Pilha pilha;                   // a PILHA: pratos que o garcom ja pegou (modo Pilha)
Modo modo = MODO_PILHA;        // modo da partida atual

// ----- modo Bufe: as duas ARVORES que sao o proprio jogo -----
Arvore pedido;                 // a ABB que o chefe quer ver na mesa (o objetivo do nivel)
Arvore mesa;                   // a ABB montada pelo jogador: cada prato pego e INSERIDO nela
const int MAX_NOS = 16;
int ordemPedido[MAX_NOS];      // os valores do pedido em Pre-Ordem
int nosPedido = 0;             // quantos pratos tem o pedido
int erroValor = -1;            // prato que caiu no lugar errado (mostrado em vermelho e depois removido)
float erroT = 0;
float dicaT = 0;               // tempo que a dica (ESPACO) fica na tela
int vooValor = -1;             // prato voando da bandeja ate o seu no na mesa
float vooT = 1, vooX0 = 0, vooY0 = 0;

// ----- recordes: uma ARVORE AVL por modo (versao final) -----
ArvoreAVL recordes;            // a AVL: as melhores pontuacoes do modo Pilha
ArvoreAVL recordesBufe;        // a AVL: as melhores pontuacoes do modo Bufe
int ultimaOrdem = -1;          // a Ordem (chave de desempate) da ultima partida que entrou no Top 10
int posicaoUltima = -1;        // em que lugar ela ficou (1 a 10), ou -1
char nomeDigitado[TAM_NOME] = "";   // o nome sendo digitado na tela NOME
float nomeT = 0;               // tempo na tela NOME (as primeiras teclas sao ignoradas)
const int MAX_RECORDES = 10;
const char* ARQUIVO_RECORDES = "recordes.txt";
const char* ARQUIVO_RECORDES_BUFE = "recordes_bufe.txt";
const char* ARQUIVO_VOLUME = "volume.txt";
Modo modoTela = MODO_PILHA;    // de qual modo sao os recordes / a ajuda que estao na tela
Modo modoUltima = MODO_PILHA;  // modo da ultima partida
bool setaAntes = false;        // para perceber o quadro em que a seta foi apertada
int ultimaPontuacao = 0;       // pontos da ultima partida (destacada na tela de recordes)
bool novoRecorde = false;
int sequencia[8];              // a ordem que o chefe quer receber (sequencia[0] e o primeiro a ser entregue)
Estado estado = MENU;
Prato pratos[MAX_PRATOS];

int nivel = 1, pontos = 0, vidas = 3;
int quantidade = 0;            // quantos pratos tem a pilha deste nivel
int mostrados = 0;             // quantos pratos ja apareceram na cortina
bool repetindo = false;        // a sequencia esta sendo mostrada de novo depois de um erro (o tempo do nivel nao zera)
int volumeNivel = 10;          // volume geral de 0 a 10 (teclas - e +, ou clique nas barrinhas)
float garcomX = 240;
float tempoFase = 0, tempo = 0, tempoMax = 1, proximoPrato = 0, cortina = 0;

// ----- sistema de tempo -----
const float TEMPO_PISO = 0.6f;             // ao errar, o jogador volta com pelo menos 60% do tempo do nivel
const float TEMPO_BONUS_PRATO = 1.0f;      // cada prato certo devolve 1 segundo (nunca passa do tempo do nivel)
const float TEMPO_SOBRA_PROXIMO = 0.25f;   // 25% do tempo que sobrou passa para o proximo nivel
const float TEMPO_EXTRA_MAX = 8.0f;        // limite do tempo que passa para o proximo nivel
const int PONTOS_POR_SEGUNDO = 10;         // cada segundo que sobrou vale pontos
float tempoExtra = 0;                      // tempo herdado do nivel anterior (entra no proximo nivel)
char mensagem[80] = "";

// entrega dos pratos ao chefe, no fim de cada nivel
float proximaEntrega = 0;      // quando sai o proximo prato da bandeja
float entregaT = 1;            // animacao do prato que esta indo ate o chefe (0 a 1; 1 = parado)
float entregaDeX = 0, entregaDeY = 0;
int corEntrega = 0;            // cor do prato que esta sendo entregue

// pratos descartados com ESPACO: saem da bandeja e caem para o lado oposto ao do chefe
struct Descarte { bool ativo; float x0, y0, t; int cor; float dir; };
const int MAX_DESCARTES = 6;
Descarte descartes[MAX_DESCARTES];
int bonusEntrega = 0;          // pontos de bonus ja ganhos nesta entrega
unsigned int corMensagem = BRANCO;
char motivo[80] = "";
bool querSair = false;

// ----- visual extra: particulas, textos que sobem, coracoes e placar animados -----
struct Particula { bool ativa; float x, y, vx, vy, t, dur; unsigned int cor; int tam; };
const int MAX_PARTICULAS = 90;
Particula particulas[MAX_PARTICULAS];
struct Flutuante { bool ativo; float x, y, t; char texto[12]; unsigned int cor; };
const int MAX_FLUTUANTES = 8;
Flutuante flutuantes[MAX_FLUTUANTES];
float relogio = 0;             // segundos desde que o jogo abriu (anima brilhos e pulsos)
int pontosMostrados = 0;       // o placar "sobe" ate o valor real
int pontosAnt = 0;
float pontosPulo = 0;          // o placar da um pulinho quando ganha pontos
int vidasAnt = 3;
int perdaIdx = -1;             // coracao que acabou de quebrar
float perdaT = 0;
float flashT = 0;              // clarao vermelho quando perde vida
unsigned int semVisual = 12345;

int imgGarcom = -1, imgChefe = -1, imgFundo = -1, imgMenu = -1, imgMenuVazio = -1;

// ----- menu interativo (medidas em pixels da janela, que e o dobro do tamanho do jogo) -----
const int MENU_ITENS = 5;
const int MENU_Y0 = 304;                 // centro da primeira opcao
const int MENU_PASSO = 46;               // distancia entre uma opcao e a proxima
const int MENU_BARRA_X = 210, MENU_BARRA_L = 540, MENU_BARRA_A = 40;
const char* MENU_TEXTOS[MENU_ITENS] =
{
    "ENTER  -  Modo Pilha",
    "B  -  Modo Buf\xEA da \xC1rvore",
    "H  -  Como jogar",
    "R  -  Recordes",
    "ESC  -  Sair"
};
int menuSel = 0;                         // opcao selecionada (0 = Modo Pilha)
int fimSel = 0;                          // botao selecionado na tela de fim de jogo
float bloqueioClique = 0;                // logo depois de trocar de tela o clique e ignorado (evita clique duplo sem querer)
Estado estadoAnt = MENU;
int menuMouseX = -1, menuMouseY = -1;    // onde o mouse estava no quadro anterior

float Aleatorio()
{
    return (float)rand() / (float)RAND_MAX;
}

void Mensagem(const char* texto, unsigned int cor)
{
    snprintf(mensagem, sizeof(mensagem), "%s", texto);
    corMensagem = cor;
}

// ------------------------------------------------------------
//  EFEITOS (so visual e som: nao mexem nas regras)
// ------------------------------------------------------------
float AleatorioVisual()                    // sorteio proprio: nao interfere nos sorteios do jogo
{
    semVisual = semVisual * 1664525u + 1013904223u;
    return (float)((semVisual >> 8) & 0xFFFF) / 65535.0f;
}

unsigned int Mistura(unsigned int a, unsigned int b, float t)   // t = 0 devolve a, t = 1 devolve b
{
    int r = (int)(((a >> 16) & 255) * (1 - t) + ((b >> 16) & 255) * t);
    int g = (int)(((a >> 8) & 255) * (1 - t) + ((b >> 8) & 255) * t);
    int bl = (int)((a & 255) * (1 - t) + (b & 255) * t);
    return ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)bl;
}

// uma explosao de faiscas
void Brilho(float x, float y, unsigned int cor, int quantas, float forca)
{
    for (int k = 0; k < quantas; k++)
    {
        for (int i = 0; i < MAX_PARTICULAS; i++)
        {
            if (particulas[i].ativa) continue;
            particulas[i].ativa = true;
            particulas[i].x = x;
            particulas[i].y = y;
            particulas[i].vx = (AleatorioVisual() - 0.5f) * forca * 2;
            particulas[i].vy = -AleatorioVisual() * forca - forca * 0.3f;
            particulas[i].t = 0;
            particulas[i].dur = 0.4f + AleatorioVisual() * 0.35f;
            particulas[i].cor = (AleatorioVisual() < 0.35f) ? 0xFFFFFF : cor;
            particulas[i].tam = (AleatorioVisual() < 0.4f) ? 3 : 2;
            break;
        }
    }
}

void NovoFlutuante(float x, float y, const char* texto, unsigned int cor)
{
    for (int i = 0; i < MAX_FLUTUANTES; i++)
    {
        if (flutuantes[i].ativo) continue;
        flutuantes[i].ativo = true;
        flutuantes[i].x = x;
        flutuantes[i].y = y;
        flutuantes[i].t = 0;
        flutuantes[i].cor = cor;
        snprintf(flutuantes[i].texto, sizeof(flutuantes[i].texto), "%s", texto);
        return;
    }
}

// ------------------------------------------------------------
//  SISTEMA DE TEMPO
// ------------------------------------------------------------

// Errou e perdeu uma vida: o tempo nao pode ficar abaixo de 60% do tempo do nivel,
// senao quem erra no fim do nivel nao tem como tentar de novo
void RestauraTempoMinimo()
{
    float piso = tempoMax * TEMPO_PISO;
    if (tempo < piso) tempo = piso;
}

// Prato certo: devolve 1 segundo (limitado ao tempo do nivel)
void GanhaTempoPrato(float x)
{
    if (tempo >= tempoMax) return;
    tempo += TEMPO_BONUS_PRATO;
    if (tempo > tempoMax) tempo = tempoMax;
    NovoFlutuante(x, (float)(CHAO - 128), "+1s", 0x8FD9FF);
}

// Nivel completo: guarda 25% do tempo que sobrou para o proximo nivel
void GuardaSobraDeTempo()
{
    tempoExtra = (tempo > 0) ? tempo * TEMPO_SOBRA_PROXIMO : 0;
    if (tempoExtra > TEMPO_EXTRA_MAX) tempoExtra = TEMPO_EXTRA_MAX;
}

// Soma o tempo herdado ao tempo base do nivel que esta comecando
void AplicaTempoExtra()
{
    tempo += (float)(int)tempoExtra;
    tempoExtra = 0;
    tempoMax = tempo;
}

// A musica acompanha a dificuldade: o nivel manda, e dentro do nivel a tensao sobe com o relogio
void AtualizaMusica()
{
    float alvo = 0, volume = 0.8f;
    if (estado == FIM || estado == NOME)
    {
        volume = 0.45f;
    }
    else if (estado != MENU && estado != AJUDA && estado != RECORDES)
    {
        alvo = (nivel - 1) / 8.0f;
        if (estado == JOGAR && tempoMax > 0)
        {
            alvo += 0.08f * (1 - tempo / tempoMax);
            if (tempo < 5) alvo += 0.10f;
        }
    }
    MusicaIntensidade(alvo);
    MusicaVolume(volume);
}

void AtualizaEfeitos(float dt)
{
    relogio += dt;

    for (int i = 0; i < MAX_PARTICULAS; i++)
    {
        if (!particulas[i].ativa) continue;
        particulas[i].t += dt;
        particulas[i].vy += 260 * dt;
        particulas[i].x += particulas[i].vx * dt;
        particulas[i].y += particulas[i].vy * dt;
        if (particulas[i].t >= particulas[i].dur) particulas[i].ativa = false;
    }
    for (int i = 0; i < MAX_FLUTUANTES; i++)
    {
        if (!flutuantes[i].ativo) continue;
        flutuantes[i].t += dt;
        flutuantes[i].y -= 26 * dt;
        if (flutuantes[i].t > 0.9f) flutuantes[i].ativo = false;
    }

    // placar: ganhou pontos -> texto "+N" sobe da cabeca do garcom e o numero sobe aos poucos
    if (pontos < pontosAnt || pontos < pontosMostrados)
    {
        pontosMostrados = pontos;
    }
    else if (pontos > pontosAnt)
    {
        char t[12];
        int ganho = pontos - pontosAnt;
        snprintf(t, sizeof(t), "+%d", ganho);
        NovoFlutuante(garcomX, (float)(CHAO - 112), t, ganho == 50 ? VERDE : OURO);
        pontosPulo = 0.25f;
    }
    pontosAnt = pontos;
    if (pontosMostrados < pontos)
    {
        int passo = (int)((pontos - pontosMostrados) * dt * 8);
        if (passo < 1) passo = 1;
        pontosMostrados += passo;
        if (pontosMostrados > pontos) pontosMostrados = pontos;
    }
    if (pontosPulo > 0) pontosPulo -= dt;

    // vidas: o coracao quebra, a tela pisca e toca o baque
    if (vidas < vidasAnt)
    {
        perdaIdx = vidas;
        perdaT = 0.7f;
        flashT = 0.35f;
        Brilho((float)(LARGURA - 72 + vidas * 22 + 9), (float)(12 - BARRA_CIMA), 0xE5383B, 16, 70);
        TocarEfeito(SFX_ERRO);
    }
    vidasAnt = vidas;
    if (perdaT > 0) perdaT -= dt;
    if (flashT > 0) flashT -= dt;

    AtualizaMusica();
}

// ------------------------------------------------------------
//  REGRAS
// ------------------------------------------------------------
ArvoreAVL& RecordesDoModo(Modo m)
{
    if (m == MODO_BUFE) return recordesBufe;
    return recordes;
}

// ------------------------------------------------------------
//  MODO BUFE: o pedido e a mesa sao ABBs
// ------------------------------------------------------------

// Sorteia o pedido do chefe: valores diferentes inseridos numa ordem aleatoria.
// A FORMA da arvore depende dessa ordem, e e essa forma que o jogador precisa reproduzir.
void GerarPedido()
{
    int n = 3 + nivel;
    if (n > 9) n = 9;
    for (int tentativa = 0; tentativa < 300; tentativa++)
    {
        pedido.Destroi();
        while (pedido.Quantidade() < n)
        {
            pedido.Insere(10 + rand() % 90, 0);   // INSERE recusa repetidos: so entram valores novos
        }
        if (pedido.Altura() <= 4) break;          // ALTURA: a arvore precisa caber no painel
    }
    nosPedido = pedido.PreOrdem(ordemPedido);     // PRE-ORDEM: os valores, raiz primeiro
}

// O prato X cabe na mesa agora? Precisa estar no pedido, ainda nao estar na mesa e
// o pai dele (no pedido) ja precisa estar na mesa. A raiz so cabe com a mesa vazia.
bool CabeAgora(int X)
{
    if (!pedido.EstaNaArvore(X) || mesa.EstaNaArvore(X)) return false;
    int pai = pedido.Pai(X);
    if (pai == -1) return mesa.Vazia();
    return mesa.EstaNaArvore(pai);
}

// Sorteia o numero de um prato que vai cair
int SorteiaValor()
{
    float r = Aleatorio();
    int candidatos[MAX_NOS];
    int c = 0;
    if (r < 0.5f)                                  // 50%: um prato que cabe agora
    {
        for (int i = 0; i < nosPedido; i++)
            if (CabeAgora(ordemPedido[i])) candidatos[c++] = ordemPedido[i];
    }
    else if (r < 0.82f)                            // 32%: qualquer prato do pedido que falta
    {
        for (int i = 0; i < nosPedido; i++)
            if (!mesa.EstaNaArvore(ordemPedido[i])) candidatos[c++] = ordemPedido[i];
    }
    else if (r < 0.92f)                            // 10%: um prato que ja esta na mesa
    {
        for (int i = 0; i < nosPedido; i++)
            if (mesa.EstaNaArvore(ordemPedido[i])) candidatos[c++] = ordemPedido[i];
    }
    if (c > 0) return candidatos[rand() % c];

    int v;                                         // senao: um prato que nao esta no pedido
    do v = 10 + rand() % 90; while (pedido.EstaNaArvore(v));
    return v;
}

// Um prato caiu na bandeja: ele vai direto para a mesa, pela regra da ABB
void PegouPratoBufe(Prato& p)
{
    int X = p.valor;
    char texto[80];

    if (!mesa.Insere(X, nivel))                    // INSERE devolve falso: X ja esta na mesa
    {
        snprintf(texto, sizeof(texto), "O %d ja esta na mesa. Prato devolvido.", X);
        Mensagem(texto, CREME);
        return;
    }

    if (mesa.ContidaEm(pedido))                    // o no novo caiu no mesmo lugar que no pedido
    {
        pontos += 50;
        GanhaTempoPrato(garcomX);                  // prato certo: +1 s
        vooValor = X;
        vooT = 0;
        vooX0 = garcomX;
        vooY0 = (float)BANDEJA;
        TocarEfeito(SFX_PEGOU, mesa.Quantidade());
        Brilho(garcomX, (float)BANDEJA - 4, OURO, 9, 55);
        snprintf(texto, sizeof(texto), "O %d foi para o lugar certo! +50", X);
        Mensagem(texto, VERDE);

        if (mesa.MesmaForma(pedido))               // a mesa ficou igual ao pedido: nivel completo
        {
            int extra = nivel * 100 + (int)tempo * PONTOS_POR_SEGUNDO;
            pontos += extra;
            GuardaSobraDeTempo();                  // parte da sobra passa para o proximo nivel
            snprintf(texto, sizeof(texto), "Arvore completa! +%d pontos", extra);
            Mensagem(texto, VERDE);
            estado = MONTOU;
            tempoFase = 0;
            TocarEfeito(SFX_NIVEL);
            Brilho(garcomX, (float)BANDEJA - 10, VERDE, 24, 90);
            for (int i = 0; i < MAX_PRATOS; i++) pratos[i].ativo = false;
        }
        return;
    }

    // caiu no lugar errado: fica vermelho por um instante e depois e REMOVIDO da mesa
    erroValor = X;
    erroT = 1.1f;
    vidas--;
    RestauraTempoMinimo();                         // errou: o tempo volta a pelo menos 60%
    if (!pedido.EstaNaArvore(X))
    {
        snprintf(texto, sizeof(texto), "O %d nao faz parte do pedido!", X);
    }
    else
    {
        // procura o ancestral mais alto que ainda falta na mesa: era ele que vinha antes
        int falta = -1;
        int a = pedido.Pai(X);
        while (a != -1 && !mesa.EstaNaArvore(a))
        {
            falta = a;
            a = pedido.Pai(a);
        }
        snprintf(texto, sizeof(texto), "Lugar errado! O %d precisava vir antes do %d.", falta, X);
    }
    Mensagem(texto, 0xFF8A80);
}

// Posicao de cada no ao desenhar uma arvore num painel
void PosicoesNoPainel(Arvore& a, NoDesenho nos[], int n, int px, int py, int largura, int altura, int x[], int y[])
{
    int h = a.Altura();
    int passoY = (h > 1) ? (altura - 34) / (h - 1) : 0;
    if (passoY > 22) passoY = 22;
    for (int i = 0; i < n; i++)
    {
        x[i] = px + (2 * nos[i].coluna + 1) * largura / (2 * n);
        y[i] = py + 26 + nos[i].linha * passoY;
    }
}

const int PAINEL_Y = 4, PAINEL_L = 206, PAINEL_A = 104;
const int PEDIDO_X = 4, MESA_X = 216;

// onde esta o no X no painel da mesa (para o prato voar ate la)
bool PosicaoNaMesa(int X, float& px, float& py)
{
    NoDesenho nos[MAX_NOS];
    int x[MAX_NOS], y[MAX_NOS];
    int n = mesa.ParaDesenho(nos);
    PosicoesNoPainel(mesa, nos, n, MESA_X, PAINEL_Y, PAINEL_L, PAINEL_A, x, y);
    for (int i = 0; i < n; i++)
    {
        if (nos[i].Info == X)
        {
            px = (float)x[i];
            py = (float)y[i];
            return true;
        }
    }
    return false;
}

void NovaRodada()
{
    repetindo = false;
    if (modo == MODO_BUFE)
    {
        GerarPedido();
        mesa.Destroi();                  // DESTROI: a mesa comeca vazia em todo nivel
        pilha.Limpar();
        for (int i = 0; i < MAX_PRATOS; i++) pratos[i].ativo = false;
        for (int i = 0; i < MAX_DESCARTES; i++) descartes[i].ativo = false;
        erroValor = -1;
        erroT = 0;
        dicaT = 0;
        vooValor = -1;
        vooT = 1;
        quantidade = nosPedido;
        estado = PREPARAR;
        tempoFase = 0;
        char texto[80];
        snprintf(texto, sizeof(texto), "Nivel %d: monte a arvore do pedido!", nivel);
        Mensagem(texto, CREME);
        return;
    }

    quantidade = 2 + nivel;
    if (quantidade > 8) quantidade = 8;
    for (int i = 0; i < quantidade; i++)
    {
        sequencia[i] = rand() % 4;
    }
    pilha.Limpar();                      // a pilha comeca vazia em todo nivel
    for (int i = 0; i < MAX_PRATOS; i++) pratos[i].ativo = false;
    mostrados = 0;
    entregaT = 1;
    for (int i = 0; i < MAX_DESCARTES; i++) descartes[i].ativo = false;
    estado = PREPARAR;
    tempoFase = 0;

    char texto[80];
    snprintf(texto, sizeof(texto), "Nivel %d: prepare-se!", nivel);
    Mensagem(texto, CREME);
}

void NovoJogo(Modo m)
{
    modo = m;
    nivel = 1;
    pontos = 0;
    vidas = 3;
    garcomX = 240;
    tempoExtra = 0;
    NovaRodada();
}

// Coloca a partida na AVL de recordes; so as 10 melhores ficam.
// Chamada depois que o jogador digita o nome (so quando a partida entra no Top 10).
void GuardarRecorde(const char* nome)
{
    ArvoreAVL& recordes = RecordesDoModo(modo);
    novoRecorde = recordes.Vazia() || pontos > recordes.MaiorPontos();   // MAIOR: o no mais a direita
    ultimaOrdem = recordes.Insere(pontos, nivel, nome);                  // INSERE: e rebalanceia, se preciso
    if (recordes.Quantidade() > MAX_RECORDES)
    {
        recordes.RemoveMenor();                                         // REMOVE o menor (o no mais a esquerda)
    }
    posicaoUltima = recordes.Posicao(ultimaOrdem);
    recordes.Salvar(modo == MODO_BUFE ? ARQUIVO_RECORDES_BUFE : ARQUIVO_RECORDES);
}

// Tela NOME: o jogador entrou no Top 10 e digita o nome (ate 10 letras)
void AtualizaNome(float dt)
{
    nomeT += dt;
    char letras[32];
    int n = LetrasDigitadas(letras, 32);
    if (nomeT < 0.4f) n = 0;                       // ignora teclas que ainda estavam apertadas na partida
    for (int i = 0; i < n; i++)
    {
        int tam = (int)strlen(nomeDigitado);
        unsigned char c = (unsigned char)letras[i];
        if (c == 8)                                // BACKSPACE
        {
            if (tam > 0) nomeDigitado[tam - 1] = '\0';
        }
        else if (tam < TAM_NOME - 1 && !(c == ' ' && tam == 0) &&
                 ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c >= 0xC0))
        {
            nomeDigitado[tam] = (char)c;
            nomeDigitado[tam + 1] = '\0';
        }
    }
    if (nomeT < 0.4f) return;
    if (ApertouEnter())
    {
        int tam = (int)strlen(nomeDigitado);
        while (tam > 0 && nomeDigitado[tam - 1] == ' ') nomeDigitado[--tam] = '\0';
        GuardarRecorde(nomeDigitado);              // nome vazio vira "Garcom"
        estado = FIM;
        fimSel = 0;
    }
    else if (ApertouEsc())
    {
        GuardarRecorde("");                        // pulou: salva sem nome
        estado = FIM;
        fimSel = 0;
    }
}

void FimDeJogo(const char* porque)
{
    ultimaPontuacao = pontos;
    modoUltima = modo;
    novoRecorde = false;
    ultimaOrdem = -1;
    posicaoUltima = -1;
    TocarEfeito(SFX_FIM);
    snprintf(motivo, sizeof(motivo), "%s", porque);
    if (RecordesDoModo(modo).EntrariaNoTop(pontos, MAX_RECORDES))
    {
        estado = NOME;                             // entrou no Top 10: primeiro pede o nome
        nomeT = 0;
        nomeDigitado[0] = '\0';          // cada jogador escreve o proprio nome
    }
    else estado = FIM;
    fimSel = 0;
    for (int i = 0; i < MAX_PRATOS; i++) pratos[i].ativo = false;
    vooT = 1;
    dicaT = 0;
    Mensagem("", BRANCO);
}

// Chamada quando um prato cai na bandeja: TODO prato pego entra na pilha, certo ou errado.
// A ordem so e conferida na entrega, quando o chefe recebe os pratos pelo TOPO.
void PegouPrato(Prato& p)
{
    bool certo = (p.cor == sequencia[quantidade - 1 - pilha.Tamanho()]);   // e o prato que o chefe vai querer aqui?
    pilha.Empilhar((Cor)p.cor);          // EMPILHAR: o prato vai para o topo da bandeja
    if (certo) GanhaTempoPrato(garcomX); // prato certo: +1 s
    TocarEfeito(SFX_PEGOU, pilha.Tamanho());
    Brilho(garcomX, (float)(BANDEJA - pilha.Tamanho() * 4), COR_BRILHO[p.cor], 8, 55);

    if (pilha.Tamanho() == quantidade)   // TAMANHO: pilha cheia, comeca a entrega ao chefe
    {
        estado = SUBIU;
        tempoFase = 0;
        proximaEntrega = 0.5f;
        bonusEntrega = 0;
        for (int i = 0; i < MAX_PRATOS; i++) pratos[i].ativo = false;
        Mensagem("Entregando os pratos...", VERDE);
    }
}

// Tecla ESPACO: descarta o prato do topo (so o topo pode sair) e custa tempo
void DescartarTopo()
{
    if (pilha.EstaVazia()) return;       // ESTAVAZIA: nao ha o que descartar
    float y0 = (float)(BANDEJA - pilha.Tamanho() * 4);   // altura do topo, antes de sair
    Cor cor = pilha.Desempilhar();       // DESEMPILHAR: o prato do topo sai da bandeja
    tempo -= 1.5f;
    TocarEfeito(SFX_DESCARTE);
    Mensagem("Prato do topo descartado! -1,5 s", CREME);

    // animacao: o prato sai da bandeja e cai para o lado oposto ao do chefe
    for (int i = 0; i < MAX_DESCARTES; i++)
    {
        if (!descartes[i].ativo)
        {
            descartes[i] = { true, garcomX, y0, 0.0f, (int)cor, (garcomX > 110) ? -1.0f : 1.0f };
            break;
        }
    }
}

// move os pratos descartados: sobem um pouco, caem e quebram no chao
void AtualizaDescartes(float dt)
{
    for (int i = 0; i < MAX_DESCARTES; i++)
    {
        if (!descartes[i].ativo) continue;
        descartes[i].t += dt / 0.7f;
        float t = descartes[i].t;
        float y = descartes[i].y0 - 45 * t + 170 * t * t;
        if (t >= 1 || y > CHAO - 4) descartes[i].ativo = false;
    }
}

void IniciarJogo()
{
    srand((unsigned)time(NULL));
    for (int i = 0; i < MAX_PRATOS; i++) pratos[i].ativo = false;
    imgGarcom = CarregarImagem("imagens\\garcom_0.png");
    imgChefe = CarregarImagem("imagens\\chefe_0.png");
    imgFundo = CarregarImagem("imagens\\fundo.jpg");
    imgMenu = CarregarImagem("imagens\\menu_fundo.jpg");
    imgMenuVazio = CarregarImagem("imagens\\menu_fundo_vazio.jpg");   // o mesmo cenario, sem o titulo (outras telas)

    FILE* fv = fopen(ARQUIVO_VOLUME, "r");          // volume escolhido na ultima vez
    int salvo = 10;
    if (fv != NULL)
    {
        if (fscanf(fv, "%d", &salvo) != 1) salvo = 10;
        fclose(fv);
    }
    if (salvo < 0) salvo = 0;
    if (salvo > 10) salvo = 10;
    volumeNivel = salvo;
    MusicaVolumeMestre(powf(salvo / 10.0f, 1.6f));

    recordes.Carregar(ARQUIVO_RECORDES);
    while (recordes.Quantidade() > MAX_RECORDES) recordes.RemoveMenor();
    recordesBufe.Carregar(ARQUIVO_RECORDES_BUFE);
    while (recordesBufe.Quantidade() > MAX_RECORDES) recordesBufe.RemoveMenor();
}

bool QuerSair()
{
    return querSair;
}

// Atualiza a parte em que os pratos caem
void AtualizaPratos(float dt)
{
    tempo -= dt;
    if (tempo <= 0)
    {
        FimDeJogo("O tempo acabou.");
        return;
    }

    // nasce um prato novo (45% das vezes e a cor que o jogador precisa empilhar agora:
    // a pilha e montada de tras para frente, pois o chefe recebe pelo topo)
    proximoPrato -= dt;
    if (proximoPrato <= 0)
    {
        proximoPrato = 1.05f - nivel * 0.06f;
        if (proximoPrato < 0.4f) proximoPrato = 0.4f;
        if (modo == MODO_BUFE)
        {
            proximoPrato = 1.2f - nivel * 0.05f;
            if (proximoPrato < 0.6f) proximoPrato = 0.6f;
        }

        for (int i = 0; i < MAX_PRATOS; i++)
        {
            if (!pratos[i].ativo)
            {
                pratos[i].ativo = true;
                pratos[i].x = 22 + Aleatorio() * (LARGURA - 44);
                pratos[i].y = -8;
                if (modo == MODO_BUFE)
                {
                    pratos[i].valor = SorteiaValor();
                    pratos[i].cor = 0;
                }
                else if (Aleatorio() < 0.45f) pratos[i].cor = sequencia[quantidade - 1 - pilha.Tamanho()];
                else pratos[i].cor = rand() % 4;
                break;
            }
        }
    }

    float velocidade = 52.0f + nivel * 14;
    if (velocidade > 215) velocidade = 215;
    if (modo == MODO_BUFE)
    {
        velocidade = 46.0f + nivel * 8;
        if (velocidade > 150) velocidade = 150;
    }

    for (int i = 0; i < MAX_PRATOS; i++)
    {
        if (!pratos[i].ativo) continue;

        float antes = pratos[i].y + 5;
        pratos[i].y += velocidade * dt;

        int topo = BANDEJA - pilha.Tamanho() * 4;     // altura do topo da pilha
        float distancia = pratos[i].x - garcomX;
        if (distancia < 0) distancia = -distancia;

        if (modo == MODO_BUFE && erroT > 0)
        {
            // enquanto o prato errado esta na mesa, a bandeja nao pega outros
        }
        else if (antes <= topo + 1 && pratos[i].y + 5 >= topo && distancia <= 17)
        {
            pratos[i].ativo = false;
            if (modo == MODO_BUFE) PegouPratoBufe(pratos[i]);
            else PegouPrato(pratos[i]);
            if (estado != JOGAR) return;
        }
        else if (pratos[i].y > CHAO - 4)
        {
            pratos[i].ativo = false;                  // caiu no chao
        }
    }
}

// qual opcao do menu esta debaixo do mouse (-1 = nenhuma)
int ItemDoMenuSobMouse()
{
    int mx = MouseX(), my = MouseY();
    for (int i = 0; i < MENU_ITENS; i++)
    {
        int topo = MENU_Y0 + i * MENU_PASSO - MENU_BARRA_A / 2;
        if (mx >= MENU_BARRA_X && mx < MENU_BARRA_X + MENU_BARRA_L && my >= topo && my < topo + MENU_BARRA_A) return i;
    }
    return -1;
}

void EscolheItemDoMenu(int item)
{
    if (item == 0) NovoJogo(MODO_PILHA);
    else if (item == 1) NovoJogo(MODO_BUFE);
    else if (item == 2)
    {
        estado = AJUDA;
        modoTela = MODO_PILHA;
    }
    else if (item == 3)
    {
        estado = RECORDES;
        modoTela = modoUltima;
    }
    else querSair = true;
}

// ----- constantes e entrada das telas no estilo do menu (Como jogar, Recordes, Fim) -----
const unsigned int MN_LARANJA = 0xFF6A13;        // laranja do titulo e das bordas
const unsigned int MN_LARANJA_ESC = 0xE8540A;    // laranja do texto selecionado
const unsigned int MN_TEXTO = 0x2B1A14;          // marrom escuro do texto
const unsigned int MN_SOMBRA = 0x7A3410;         // sombra do titulo
const unsigned int MN_BORDA = 0xE9CDB5;          // borda clara dos botoes e paineis
const unsigned int MN_DESTAQUE = 0xFFE3CC;       // fundo do botao selecionado
const unsigned int MN_VERDE = 0x2E9E3A;

const int PN_X = 165, PN_Y = 104, PN_L = 615, PN_A = 330;        // painel central (entre a janela e o balcao)
const int PILULA_Y = 118, PILULA_L = 200, PILULA_A = 36;         // seletor de modo (Pilha / Bufe)
const int PILULA1_X = 270, PILULA2_X = 490;
const int VOLTAR_X = 330, VOLTAR_Y = 458, VOLTAR_L = 300, VOLTAR_A = 40;
const int FIM_ITENS = 3;
const int FIM_BX = 260, FIM_BL = 440, FIM_BA = 40, FIM_Y0 = 330, FIM_PASSO = 46;
const char* FIM_TEXTOS[FIM_ITENS] = { "ENTER  -  Jogar de novo", "R  -  Recordes", "ESC  -  Menu" };
int fimMouseX = -1, fimMouseY = -1;

bool NoRetangulo(int x, int y, int largura, int altura)
{
    int mx = MouseX(), my = MouseY();
    return mx >= x && mx < x + largura && my >= y && my < y + altura;
}

// clique nas pilulas e no botao Voltar (Como jogar e Recordes)
bool CursorEmBotaoDeTela()
{
    return NoRetangulo(PILULA1_X, PILULA_Y, PILULA_L, PILULA_A) || NoRetangulo(PILULA2_X, PILULA_Y, PILULA_L, PILULA_A) ||
           NoRetangulo(VOLTAR_X, VOLTAR_Y, VOLTAR_L, VOLTAR_A);
}

int ItemDoFimSobMouse()
{
    for (int i = 0; i < FIM_ITENS; i++)
    {
        if (NoRetangulo(FIM_BX, FIM_Y0 + i * FIM_PASSO - FIM_BA / 2, FIM_BL, FIM_BA)) return i;
    }
    return -1;
}

void EscolheItemDoFim(int item)
{
    if (item == 0) NovoJogo(modo);
    else if (item == 1)
    {
        estado = RECORDES;
        modoTela = modoUltima;
    }
    else estado = MENU;
}

// ----- volume geral -----
const int VOL_X = 10, VOL_Y = 10, VOL_L = 200, VOL_A = 36;      // controle de volume nas telas em alta resolucao

void MudarVolume(int n)
{
    if (n < 0) n = 0;
    if (n > 10) n = 10;
    bool mudou = (n != volumeNivel);
    volumeNivel = n;
    MusicaVolumeMestre(powf(n / 10.0f, 1.6f));
    if (mudou)
    {
        TocarEfeito(SFX_PEGOU, 3);               // um "plim" para ouvir o novo volume
        FILE* f = fopen(ARQUIVO_VOLUME, "w");
        if (f != NULL)
        {
            fprintf(f, "%d\n", n);
            fclose(f);
        }
    }
}

bool TelaDoJogo()
{
    return estado != MENU && estado != AJUDA && estado != RECORDES && estado != FIM && estado != NOME;
}

// nivel de volume (0 a 10) sob o mouse, ou -1. Na partida o controle fica na barra de cima (5 barrinhas).
int VolumeSobMouse()
{
    int mx = MouseX(), my = MouseY();
    if (TelaDoJogo())
    {
        if (mx >= 228 && mx < 296 && my >= 6 && my < 46)
        {
            int i = (mx - 232) / 12;
            if (i < 0) i = 0;
            if (i > 4) i = 4;
            return (i + 1) * 2;
        }
        return -1;
    }
    if (mx >= VOL_X && mx < VOL_X + VOL_L && my >= VOL_Y && my < VOL_Y + VOL_A)
    {
        int i = (mx - (VOL_X + 76)) / 12;
        if (i < 0) return 0;
        if (i > 9) i = 9;
        return i + 1;
    }
    return -1;
}

// o clique do mouse so vale se a tela nao acabou de mudar
bool CliqueValido()
{
    return ClicouMouse() && bloqueioClique <= 0;
}

void AtualizarJogo(float dt)
{
    if (estado != estadoAnt)
    {
        estadoAnt = estado;
        bloqueioClique = 0.3f;
    }
    if (bloqueioClique > 0) bloqueioClique -= dt;
    AtualizaDescartes(dt);
    AtualizaEfeitos(dt);
    if (estado == NOME)                            // digitando o nome: as letras nao sao atalhos
    {
        AtualizaNome(dt);
        return;
    }
    if (ApertouMudo()) MusicaAlternarMudo();
    if (ApertouVolumeMenos()) MudarVolume(volumeNivel - 1);
    if (ApertouVolumeMais()) MudarVolume(volumeNivel + 1);
    if (CliqueValido())
    {
        int v = VolumeSobMouse();
        if (v >= 0) MudarVolume(v);
    }
    bool seta = Esquerda() || Direita();
    bool trocou = seta && !setaAntes;              // a seta foi apertada neste quadro
    setaAntes = seta;

    // ----- telas com menu -----
    if (estado == MENU)
    {
        int sobre = ItemDoMenuSobMouse();
        if (MouseX() != menuMouseX || MouseY() != menuMouseY)    // o mouse so escolhe quando se mexe
        {
            menuMouseX = MouseX();
            menuMouseY = MouseY();
            if (sobre >= 0) menuSel = sobre;
        }
        if (ApertouCima()) menuSel = (menuSel + MENU_ITENS - 1) % MENU_ITENS;
        if (ApertouBaixo()) menuSel = (menuSel + 1) % MENU_ITENS;

        if (CliqueValido() && sobre >= 0) EscolheItemDoMenu(sobre);
        else if (ApertouEnter()) EscolheItemDoMenu(menuSel);
        else if (ApertouBufe()) EscolheItemDoMenu(1);
        else if (ApertouAjuda()) EscolheItemDoMenu(2);
        else if (ApertouRecordes()) EscolheItemDoMenu(3);
        else if (ApertouEsc()) querSair = true;
        return;
    }
    if (estado == AJUDA || estado == RECORDES)
    {
        if (trocou) modoTela = (modoTela == MODO_PILHA) ? MODO_BUFE : MODO_PILHA;
        if (CliqueValido())
        {
            if (NoRetangulo(PILULA1_X, PILULA_Y, PILULA_L, PILULA_A)) modoTela = MODO_PILHA;
            else if (NoRetangulo(PILULA2_X, PILULA_Y, PILULA_L, PILULA_A)) modoTela = MODO_BUFE;
            else if (NoRetangulo(VOLTAR_X, VOLTAR_Y, VOLTAR_L, VOLTAR_A)) estado = MENU;
        }
        if (ApertouEnter() || ApertouEsc() || ApertouAjuda() || ApertouRecordes()) estado = MENU;
        return;
    }
    if (estado == FIM)
    {
        int sobre = ItemDoFimSobMouse();
        if (MouseX() != fimMouseX || MouseY() != fimMouseY)      // o mouse so escolhe quando se mexe
        {
            fimMouseX = MouseX();
            fimMouseY = MouseY();
            if (sobre >= 0) fimSel = sobre;
        }
        if (ApertouCima()) fimSel = (fimSel + FIM_ITENS - 1) % FIM_ITENS;
        if (ApertouBaixo()) fimSel = (fimSel + 1) % FIM_ITENS;

        if (CliqueValido() && sobre >= 0) EscolheItemDoFim(sobre);
        else if (ApertouEnter()) EscolheItemDoFim(fimSel);
        else if (ApertouRecordes()) EscolheItemDoFim(1);
        else if (ApertouEsc()) EscolheItemDoFim(2);
        return;
    }

    // ----- jogo -----
    if (ApertouEsc())
    {
        estado = MENU;
        return;
    }
    tempoFase += dt;

    // mover o garcom
    if (Direita()) garcomX += 190 * dt;
    if (Esquerda()) garcomX -= 190 * dt;
    if (garcomX < 30) garcomX = 30;
    if (garcomX > LARGURA - 48) garcomX = LARGURA - 48;

    // a cortina abre enquanto a sequencia e mostrada
    float quer = (estado == MOSTRAR) ? 1.0f : 0.0f;
    float passo = dt * 6;
    if (passo > 1) passo = 1;
    cortina += (quer - cortina) * passo;

    if (modo == MODO_BUFE)
    {
        if (vooT < 1) vooT += dt / 0.35f;
        if (dicaT > 0) dicaT -= dt;
        if (erroT > 0)
        {
            erroT -= dt;
            if (erroT <= 0)
            {
                mesa.Remove(erroValor);            // REMOVE: o prato errado sai da mesa (era um no terminal)
                erroValor = -1;
                if (vidas <= 0)
                {
                    FimDeJogo("Acabaram as vidas.");
                    return;
                }
            }
        }

        if (estado == PREPARAR)
        {
            if (tempoFase > 1.6f)
            {
                estado = JOGAR;
                tempoFase = 0;
                proximoPrato = 0.6f;
                int limite = nivel < 10 ? nivel : 10;
                tempo = (float)(int)(nosPedido * 4.5f + 10 - limite * 0.5f);
                AplicaTempoExtra();                // soma o tempo herdado do nivel anterior (e define tempoMax)
                Mensagem("Pegue a raiz primeiro, depois os filhos!", CREME);
            }
        }
        else if (estado == MONTOU)
        {
            if (tempoFase > 1.8f)
            {
                nivel++;
                NovaRodada();
            }
        }
        else if (estado == JOGAR)
        {
            if (ApertouEspaco() && dicaT <= 0)     // dica: mostra quais pratos cabem agora
            {
                dicaT = 2.5f;
                tempo -= 2;
                Mensagem("Dica: os pratos verdes cabem agora (-2 s)", CREME);
            }
            if (erroT <= 0 || vidas > 0) AtualizaPratos(dt);
        }
        return;
    }

    if (estado == PREPARAR)
    {
        if (tempoFase > 0.9f)
        {
            estado = MOSTRAR;
            tempoFase = 0;
            Mensagem("O chefe pega pelo topo: comece pelo prato de cima!", CREME);
        }
    }
    else if (estado == MOSTRAR)
    {
        mostrados = (int)((tempoFase - 0.7f) / 0.4f) + 1;
        if (tempoFase < 0.7f) mostrados = 0;
        if (mostrados > quantidade) mostrados = quantidade;

        float espera = quantidade * 0.55f;
        if (espera < 1.6f) espera = 1.6f;
        if (tempoFase > 0.7f + quantidade * 0.4f + espera)
        {
            estado = JOGAR;
            tempoFase = 0;
            mostrados = 0;
            proximoPrato = 0.9f;
            if (repetindo)
            {
                repetindo = false;                  // segue com o tempo que sobrou
                Mensagem("Agora tente de novo!", CREME);
            }
            else
            {
                int limite = nivel < 10 ? nivel : 10;
                tempo = (float)(int)(quantidade * 3.2f + 9 - limite * 0.4f + 0.5f);
                AplicaTempoExtra();                 // soma o tempo herdado do nivel anterior (e define tempoMax)
                Mensagem("Pegue os pratos na ordem certa!", CREME);
            }
        }
    }
    else if (estado == SUBIU)
    {
        if (entregaT < 1)
        {
            entregaT += dt / 0.3f;
            if (entregaT >= 1)                          // o prato chegou ate o chefe
            {
                Brilho((float)(LARGURA - 56), 40, OURO, 10, 60);
                TocarEfeito(SFX_ENTREGA);
            }
        }

        if (!pilha.EstaVazia())
        {
            // a cada 0.3s o prato do TOPO da bandeja e entregue ao chefe (+100 pontos).
            // Como a pilha so deixa tirar o do topo, os pratos saem na ordem inversa
            // da que foram pegos: o ultimo que entrou e o primeiro a ser entregue.
            if (tempoFase >= proximaEntrega)
            {
                // TOPO mostra o prato que vai sair; o chefe so aceita se for o que ele pediu
                if (pilha.Topo() != sequencia[quantidade - pilha.Tamanho()])
                {
                    vidas--;                        // o chefe recusa o pedido
                    pilha.Limpar();                 // a pilha desaba
                    entregaT = 1;
                    if (vidas <= 0)
                    {
                        FimDeJogo("Acabaram as vidas.");
                        return;
                    }
                    RestauraTempoMinimo();          // o tempo volta a pelo menos 60% do nivel
                    estado = MOSTRAR;               // depois de perder a vida, a sequencia aparece de novo na cortina
                    repetindo = true;               // e o nivel continua com o tempo que sobrou
                    tempoFase = 0;
                    mostrados = 0;
                    Mensagem("Pedido recusado! Tempo restaurado. Veja a ordem.", 0xFF8A80);
                    return;
                }
                entregaDeX = garcomX;
                entregaDeY = (float)(BANDEJA - pilha.Tamanho() * 4);
                corEntrega = pilha.Desempilhar();   // DESEMPILHAR: tira o prato do topo
                entregaT = 0;
                pontos += 100;
                bonusEntrega += 100;
                proximaEntrega = tempoFase + 0.3f;

                if (pilha.EstaVazia())              // ESTAVAZIA: entregou todos
                {
                    int extra = nivel * 50;         // bonus pelo nivel
                    pontos += extra;
                    bonusEntrega += extra;
                    int sobra = (tempo > 0) ? (int)tempo : 0;          // segundos que sobraram valem pontos
                    pontos += sobra * PONTOS_POR_SEGUNDO;
                    bonusEntrega += sobra * PONTOS_POR_SEGUNDO;
                    GuardaSobraDeTempo();                              // e 25% deles passam para o proximo nivel
                    char texto[80];
                    if (tempoExtra >= 1) snprintf(texto, sizeof(texto), "Perfeito! +%d pontos (+%d s no proximo nivel)", bonusEntrega, (int)tempoExtra);
                    else snprintf(texto, sizeof(texto), "Perfeito! +%d pontos", bonusEntrega);
                    Mensagem(texto, VERDE);
                    TocarEfeito(SFX_NIVEL);
                    Brilho((float)(LARGURA - 56), 40, VERDE, 24, 90);
                    tempoFase = 0;                  // pequena pausa antes do proximo nivel
                }
            }
        }
        else if (tempoFase > 1.2f)
        {
            nivel++;
            NovaRodada();
        }
    }
    else if (estado == JOGAR)
    {
        if (ApertouEspaco()) DescartarTopo();
        AtualizaPratos(dt);
    }
}

// ------------------------------------------------------------
//  DESENHO
// ------------------------------------------------------------
void DesenharPrato(float x, float y, int cor, int largura)
{
    int px = (int)x, py = (int)y;
    int rx = largura / 2;
    int ry = largura / 6 + 1;
    unsigned int c = COR_PRATO[cor];
    unsigned int claro = COR_BRILHO[cor];
    unsigned int escuro = Mistura(c, 0x000000, 0.40f);
    unsigned int medio = Mistura(c, 0x000000, 0.18f);

    Elipse(px, py + 2, rx + 1, ry + 1, 0x120A1C);        // contorno e sombra
    Elipse(px, py + 1, rx, ry, escuro);                  // espessura (a parte de baixo do prato)
    Elipse(px, py, rx, ry - 1, c);                       // a borda
    int cx = rx * 6 / 10, cy = (ry - 1) * 5 / 9;
    if (cy < 1) cy = 1;
    Elipse(px, py, cx, cy, medio);                       // o fundo do prato
    Elipse(px, py + 1, cx / 2 + 1, 1, Mistura(c, claro, 0.35f));

    // brilho que desliza pela borda enquanto o prato cai
    int sx = px + (int)(sinf(y * 0.05f + x * 0.07f) * rx * 0.55f);
    Elipse(sx, py - ry + 2, rx / 4 + 1, 1, claro);
    Retangulo(sx - 1, py - ry + 2, 2, 1, 0xFFFFFF);
}

void DesenharCortina()
{
    // moldura de madeira
    Retangulo(3, 4, 70, 90, 0x1E0F05);
    Retangulo(4, 5, 68, 88, 0x7A4A22);
    Retangulo(4, 5, 68, 1, 0xB07C42);
    Retangulo(4, 5, 1, 88, 0xB07C42);
    Retangulo(71, 5, 1, 88, 0x4D2C12);
    Retangulo(4, 92, 68, 1, 0x4D2C12);
    // fundo do quadro, em duas tonalidades
    Retangulo(6, 8, 64, 80, 0x2A1D3A);
    Retangulo(6, 8, 64, 26, 0x33254A);
    Retangulo(6, 8, 64, 2, 0x4A3A66);
    // prateleira
    Retangulo(12, 84, 52, 3, 0xC9A36A);
    Retangulo(12, 84, 52, 1, 0xEBCB92);

    // a sequencia mostrada de baixo para cima
    for (int i = 0; i < mostrados && i < quantidade; i++)
    {
        DesenharPrato(38, (float)(80 - i * 9), sequencia[i], 34);
    }

    // cortinado com dobras (abre para os lados)
    int fecha = (int)((1 - cortina) * 32);
    if (fecha > 0)
    {
        Retangulo(6, 8, fecha, 80, 0xA4161A);
        Retangulo(70 - fecha, 8, fecha, 80, 0xA4161A);
        for (int x = 8; x < 6 + fecha; x += 4)
        {
            Retangulo(x, 8, 2, 80, 0x7E0F13);
            Retangulo(x + 2, 8, 1, 80, 0xC9242B);
        }
        for (int x = 70 - fecha + 2; x < 70; x += 4)
        {
            Retangulo(x, 8, 2, 80, 0x7E0F13);
            Retangulo(x + 2, 8, 1, 80, 0xC9242B);
        }
        if (fecha > 3)
        {
            Retangulo(6 + fecha - 2, 8, 2, 80, 0xD9AD32);          // cordao dourado
            Retangulo(70 - fecha, 8, 2, 80, 0xD9AD32);
        }
    }
    // cortina de cima (bandô) com festões
    Retangulo(3, 4, 70, 5, 0xD9AD32);
    Retangulo(3, 4, 70, 1, 0xFFE08A);
    for (int x = 7; x < 72; x += 6) Elipse(x, 9, 3, 2, 0xB88A1C);
}

// o prato que acabou de sair do topo da bandeja voa em arco ate o chefe
void DesenharEntrega()
{
    if (estado != SUBIU || entregaT >= 1) return;
    float x = entregaDeX + ((LARGURA - 56) - entregaDeX) * entregaT;
    float y = entregaDeY + (40 - entregaDeY) * entregaT - 30 * 4 * entregaT * (1 - entregaT);
    DesenharPrato(x, y, corEntrega, 26);
}

// os pratos descartados voam para o lado e caem
void DesenharDescartes()
{
    for (int i = 0; i < MAX_DESCARTES; i++)
    {
        if (!descartes[i].ativo) continue;
        float t = descartes[i].t;
        float x = descartes[i].x0 + descartes[i].dir * 130 * t;
        float y = descartes[i].y0 - 45 * t + 170 * t * t;
        DesenharPrato(x, y, descartes[i].cor, 26);
    }
}

void DesenharGarcom()
{
    int x = (int)garcomX;
    Retangulo(x - 26, CHAO - 2, 52, 3, 0x000000, 100);       // sombra
    if (imgGarcom >= 0)
    {
        Imagem(imgGarcom, x - 14, CHAO - 100);
    }
    else
    {
        Retangulo(x - 7, CHAO - 28, 14, 28, 0x222222);
        Retangulo(x - 5, CHAO - 38, 10, 10, 0xF0C08A);
        Retangulo(x - 17, BANDEJA, 34, 3, 0xBBBBBB);
    }

    // a pilha nas maos do garcom
    int total = pilha.Tamanho();
    if (total > 0)
    {
        Cor v[8];
        pilha.ParaVetorBaseAoTopo(v);
        for (int i = 0; i < total; i++)
        {
            int y = BANDEJA - (i + 1) * 4;
            Elipse(x, y + 1, 14, 3, 0x120A1C);
            Elipse(x, y, 13, 2, COR_PRATO[v[i]]);
            Retangulo(x - 8, y - 1, 7, 1, COR_BRILHO[v[i]]);
        }
    }
}

// ----- desenho do modo Bufe -----

// prato com numero (modo Bufe)
void DesenharPratoNumero(float x, float y, int valor)
{
    char texto[8];
    int px = (int)x, py = (int)y;
    Elipse(px, py + 2, 17, 8, 0x120A1C);                 // sombra
    Elipse(px, py + 1, 16, 7, 0xB9AE95);                 // espessura
    Elipse(px, py, 16, 6, 0xF7F4EC);                     // porcelana
    Elipse(px, py, 13, 5, 0xD9AD32);                     // fio dourado
    Elipse(px, py, 12, 4, 0xFBF7EC);                     // miolo
    int sx = px + (int)(sinf(y * 0.05f + x * 0.07f) * 9);
    Retangulo(sx - 2, py - 5, 4, 1, 0xFFFFFF);           // brilho que desliza
    snprintf(texto, sizeof(texto), "%d", valor);
    TextoCentro(texto, px, py - 6, 10, ROXO);
}

// Desenha uma ABB num painel. ehPedido = true: o pedido do chefe (mostra o que ja esta na mesa);
// ehPedido = false: a mesa (mostra o prato errado em vermelho e esconde o que ainda esta voando)
void DesenharPainelArvore(Arvore& a, bool ehPedido, int px, const char* titulo)
{
    char texto[16];
    Retangulo(px, PAINEL_Y, PAINEL_L, PAINEL_A, 0x0A0610, 190);
    Retangulo(px, PAINEL_Y, PAINEL_L, 2, OURO);
    Retangulo(px, PAINEL_Y + 2, 1, PAINEL_A - 2, 0x3A2C4D);
    Retangulo(px + PAINEL_L - 1, PAINEL_Y + 2, 1, PAINEL_A - 2, 0x3A2C4D);
    Retangulo(px, PAINEL_Y + PAINEL_A - 1, PAINEL_L, 1, 0x3A2C4D);
    TextoCentro(titulo, px + PAINEL_L / 2, PAINEL_Y + 3, 11, OURO);

    NoDesenho nos[MAX_NOS];
    int x[MAX_NOS], y[MAX_NOS];
    int n = a.ParaDesenho(nos);                    // PARADESENHO: linha = nivel, coluna = In-Ordem
    if (n == 0)
    {
        TextoCentro("(vazia)", px + PAINEL_L / 2, PAINEL_Y + 46, 11, 0x8A7AA0);
        return;
    }
    PosicoesNoPainel(a, nos, n, px, PAINEL_Y, PAINEL_L, PAINEL_A, x, y);

    for (int i = 0; i < n; i++)
    {
        if (nos[i].pai == -1) continue;
        if (!ehPedido && nos[i].Info == vooValor && vooT < 1) continue;
        unsigned int cor = 0x6A5A80;
        if (ehPedido && mesa.EstaNaArvore(nos[i].Info) && nos[i].Info != erroValor) cor = OURO;
        if (!ehPedido) cor = (nos[i].Info == erroValor) ? 0xE5383B : OURO;
        Linha(x[nos[i].pai], y[nos[i].pai], x[i], y[i], cor);
    }
    for (int i = 0; i < n; i++)
    {
        int v = nos[i].Info;
        unsigned int cor = 0x4A3A5E, corTexto = BRANCO;
        if (ehPedido)
        {
            if (mesa.EstaNaArvore(v) && v != erroValor)   // ja esta na mesa, no lugar certo
            {
                cor = OURO;
                corTexto = ROXO;
            }
            else if (dicaT > 0 && CabeAgora(v))    // dica: cabe agora
            {
                cor = VERDE;
                corTexto = ROXO;
            }
        }
        else
        {
            if (v == vooValor && vooT < 1) continue;
            cor = OURO;
            corTexto = ROXO;
            if (v == erroValor)
            {
                cor = 0xE5383B;
                corTexto = BRANCO;
            }
        }
        Elipse(x[i], y[i], 11, 8, 0x000000);
        Elipse(x[i], y[i], 10, 7, cor);
        Retangulo(x[i] - 6, y[i] - 5, 4, 1, 0xFFFFFF, 90);
        snprintf(texto, sizeof(texto), "%d", v);
        TextoCentro(texto, x[i], y[i] - 6, 10, corTexto);
    }
}

// O fundo do restaurante: a foto escurecida, luz quente no teto, vinheta e o piso xadrez do menu
void DesenharFundo()
{
    if (imgFundo >= 0) Imagem(imgFundo, 0, 0);
    else Retangulo(0, 0, LARGURA, ALTURA, 0x241833);
    Retangulo(0, 0, LARGURA, ALTURA, 0x0E081A, 128);
    for (int k = 0; k < 6; k++) Retangulo(0, k * 6, LARGURA, 6, 0xFFD9A0, 16 - k * 2);      // luz do teto
    for (int k = 0; k < 8; k++)                                                              // vinheta
    {
        int a = 74 - k * 9;
        Retangulo(k * 3, 0, 3, ALTURA, 0x0A0612, a);
        Retangulo(LARGURA - 3 - k * 3, 0, 3, ALTURA, 0x0A0612, a);
        Retangulo(0, ALTURA - 3 - k * 3, LARGURA, 3, 0x0A0612, a / 2);
    }
    Retangulo(0, CHAO - 3, LARGURA, 3, 0x000000, 70);                                        // sombra no piso
    for (int x = 0; x < LARGURA; x += 16)                                                    // piso xadrez
    {
        bool par = ((x / 16) % 2) == 0;
        Retangulo(x, CHAO, 16, 4, par ? 0xD9701C : 0xF3E4CC);
        Retangulo(x, CHAO + 4, 16, 4, par ? 0xF3E4CC : 0xD9701C);
    }
    Retangulo(0, CHAO, LARGURA, 1, OURO);
}

// barra de tempo: muda de verde para amarelo e vermelho, e pisca quando esta acabando
void DesenharBarraTempo(int x, int y, int largura, int altura)
{
    float r = (tempoMax > 0) ? tempo / tempoMax : 0;
    if (r < 0) r = 0;
    if (r > 1) r = 1;
    Retangulo(x, y, largura, altura, 0x0A0612);
    Retangulo(x + 1, y + 1, largura - 2, altura - 2, 0x3A2C4D);
    int w = (int)((largura - 4) * r);
    unsigned int cor = (r > 0.5f) ? 0x2EAF5A : ((r > 0.25f) ? 0xF4B92A : 0xE5383B);
    if (tempo < 5 && sinf(relogio * 12) > 0) cor = 0xFF7B7E;
    if (w > 0)
    {
        Retangulo(x + 2, y + 2, w, altura - 4, cor);
        Retangulo(x + 2, y + 2, w, 1, Mistura(cor, 0xFFFFFF, 0.5f));
    }
}

// faiscas, "+pontos" subindo e o clarao vermelho de quando perde uma vida
void DesenharEfeitosExtras()
{
    for (int i = 0; i < MAX_PARTICULAS; i++)
    {
        if (!particulas[i].ativa) continue;
        int alfa = (int)(255 * (1 - particulas[i].t / particulas[i].dur));
        Retangulo((int)particulas[i].x, (int)particulas[i].y, particulas[i].tam, particulas[i].tam, particulas[i].cor, alfa);
    }
    for (int i = 0; i < MAX_FLUTUANTES; i++)
    {
        if (!flutuantes[i].ativo) continue;
        TextoCentro(flutuantes[i].texto, (int)flutuantes[i].x + 1, (int)flutuantes[i].y + 1, 12, 0x000000);
        TextoCentro(flutuantes[i].texto, (int)flutuantes[i].x, (int)flutuantes[i].y, 12, flutuantes[i].cor);
    }
    if (flashT > 0) Retangulo(0, 0, LARGURA, ALTURA, 0xE5383B, (int)(75 * flashT / 0.35f));
}

void DesenharAreaBufe()
{
    DesenharFundo();
    if (imgChefe >= 0) Imagem(imgChefe, LARGURA - 50, 6);

    // pratos caindo (desenhados antes dos paineis: aparecem por tras deles)
    for (int i = 0; i < MAX_PRATOS; i++)
    {
        if (pratos[i].ativo) DesenharPratoNumero(pratos[i].x, pratos[i].y, pratos[i].valor);
    }

    DesenharPainelArvore(pedido, true, PEDIDO_X, "Pedido do chefe");
    DesenharPainelArvore(mesa, false, MESA_X, "Mesa");

    // barra do tempo
    if (estado == JOGAR)
    {
        DesenharBarraTempo(PEDIDO_X, 112, PAINEL_L, 8);
    }

    DesenharGarcom();

    // o prato certo voa da bandeja ate o seu lugar na mesa
    float destinoX, destinoY;
    if (vooT < 1 && PosicaoNaMesa(vooValor, destinoX, destinoY))
    {
        float x = vooX0 + (destinoX - vooX0) * vooT;
        float y = vooY0 + (destinoY - vooY0) * vooT - 40 * 4 * vooT * (1 - vooT);
        DesenharPratoNumero(x, y, vooValor);
    }
    DesenharEfeitosExtras();
}

void DesenharArea()
{
    if (modo == MODO_BUFE)
    {
        DesenharAreaBufe();
        return;
    }

    DesenharFundo();

    if (imgChefe >= 0) Imagem(imgChefe, LARGURA - 50, 6);

    DesenharCortina();

    // barra do tempo
    if (estado == JOGAR)
    {
        DesenharBarraTempo(3, 98, 70, 12);
    }

    // progresso da pilha: um pratinho para cada prato que falta
    for (int i = 0; i < quantidade; i++)
    {
        bool cheio = (i < pilha.Tamanho());
        Elipse(9 + i * 8, 120, 4, 3, cheio ? 0x6B5416 : 0x120A1C);
        Elipse(9 + i * 8, 119, 3, 2, cheio ? OURO : 0x4A3A5E);
        if (cheio) Retangulo(8 + i * 8, 118, 2, 1, 0xFFF0A0);
    }

    // pratos caindo
    for (int i = 0; i < MAX_PRATOS; i++)
    {
        if (pratos[i].ativo) DesenharPrato(pratos[i].x, pratos[i].y, pratos[i].cor, 26);
    }

    DesenharGarcom();
    DesenharEntrega();
    DesenharDescartes();
    DesenharEfeitosExtras();
}

// Coracao em pixel art (9 x 8 pixels, desenhado em dobro). tipo: 0 vazio, 1 cheio, 2 branco (clarao)
const char* CORACAO[8] =
{
    ".XX...XX.",
    "XXXX.XXXX",
    "XXXXXXXXX",
    "XXXXXXXXX",
    ".XXXXXXX.",
    "..XXXXX..",
    "...XXX...",
    "....X...."
};

void DesenharCoracao(int x, int y, int tipo)
{
    unsigned int cor = 0xE5383B, escuro = 0x9E1522, claro = 0xFF9AA0, borda = 0x1A0A14;
    if (tipo == 0)
    {
        cor = 0x3A2C4D;
        escuro = 0x2E2340;
        claro = 0x4A3A5E;
        borda = 0x120A1C;
    }
    if (tipo == 2)
    {
        cor = 0xFFFFFF;
        escuro = 0xFFD6D6;
        claro = 0xFFFFFF;
    }
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 9; c++)
            if (CORACAO[r][c] == 'X') Retangulo(x + c * 2 - 1, y + r * 2 - 1, 4, 4, borda);
    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 9; c++)
        {
            if (CORACAO[r][c] != 'X') continue;
            unsigned int u = cor;
            if (r >= 5 || (r >= 3 && c >= 7)) u = escuro;          // lado de baixo e da direita mais escuros
            if (tipo != 0 && ((r == 1 && (c == 1 || c == 2)) || (r == 2 && c == 1))) u = claro;
            if (tipo == 0 && r == 1 && c == 1) u = claro;
            Retangulo(x + c * 2, y + r * 2, 2, 2, u);
        }
    }
}

void DesenharBarraDeCima()
{
    char texto[40];
    Retangulo(0, 0, LARGURA, BARRA_CIMA, ROXO);
    Retangulo(0, 0, LARGURA, 1, 0x3A2850);
    Retangulo(0, BARRA_CIMA - 2, LARGURA, 2, OURO);
    Retangulo(0, BARRA_CIMA - 3, LARGURA, 1, 0x6B5416);

    snprintf(texto, sizeof(texto), "Nivel %d", nivel);
    Texto(texto, 11, 7, 14, 0x000000);
    Texto(texto, 10, 6, 14, CREME);

    // icone da musica (tecla M): fica riscado quando esta no mudo
    unsigned int corNota = MusicaMudo() ? 0x6A5A80 : 0xB8A8D8;
    Retangulo(100, 15, 4, 3, corNota);
    Retangulo(103, 7, 1, 10, corNota);
    Retangulo(104, 7, 4, 2, corNota);
    if (MusicaMudo()) Linha(98, 20, 109, 6, 0xE5383B);

    // volume (teclas - e + ou clique): 5 barrinhas, cada uma vale 2 niveis
    for (int i = 0; i < 5; i++)
    {
        int h = 4 + i * 3;
        bool cheia = (volumeNivel >= (i + 1) * 2) || (volumeNivel == i * 2 + 1);
        Retangulo(116 + i * 6, 21 - h, 4, h, cheia ? OURO : 0x4A3A5E);
    }
    if (VolumeSobMouse() >= 0) CursorMao(true);

    // aviso: como voltar ao menu
    Texto("Sair para o menu", 296, 2, 10, 0x000000);
    Texto("Sair para o menu", 295, 1, 10, CREME);
    Texto("aperte ESC", 296, 13, 10, 0x000000);
    Texto("aperte ESC", 295, 12, 10, OURO);

    // placar com estrelinha e pulinho quando ganha pontos
    snprintf(texto, sizeof(texto), "%d", pontosMostrados);
    int tam = (pontosPulo > 0) ? 18 : 16;
    int larg = (int)strlen(texto) * 9;
    TextoCentro(texto, LARGURA / 2 + 1, 6, tam, 0x000000);
    TextoCentro(texto, LARGURA / 2, 5, tam, OURO);
    int ex = LARGURA / 2 - larg / 2 - 14, ey = 9;
    Retangulo(ex + 3, ey, 1, 1, OURO);
    Retangulo(ex + 2, ey + 1, 3, 1, OURO);
    Retangulo(ex, ey + 2, 7, 1, OURO);
    Retangulo(ex + 1, ey + 3, 5, 1, OURO);
    Retangulo(ex + 2, ey + 4, 3, 1, OURO);
    Retangulo(ex + 1, ey + 5, 2, 1, OURO);
    Retangulo(ex + 4, ey + 5, 2, 1, OURO);

    // vidas
    for (int i = 0; i < 3; i++)
    {
        int hx = LARGURA - 72 + i * 22, hy = 4;
        if (i < vidas)
        {
            if (vidas == 1 && sinf(relogio * 9) > 0.3f) hy = 3;       // o ultimo coracao palpita
            DesenharCoracao(hx, hy, 1);
        }
        else if (i == perdaIdx && perdaT > 0.35f)                     // quebrando: treme e pisca em branco
        {
            hx += (int)(sinf(perdaT * 70) * 2);
            DesenharCoracao(hx, hy, (perdaT > 0.6f) ? 2 : 1);
        }
        else DesenharCoracao(hx, hy, 0);
    }
}

void DesenharMenu()
{
    // o menu e desenhado em alta resolucao (pixels da janela)
    if (imgMenu >= 0) HDImagem(imgMenu, 0, 0);
    else
    {
        HDFundo(0xFDF3E9);                                   // sem a imagem: fundo liso e titulo
        HDTextoCentro("Pilha de Pratos", TELA_LARGURA, 110, 64, 0xFF6A13);
        HDTextoCentro("Memorize a ordem e pegue os pratos no ar", TELA_LARGURA, 234, 24, 0x2B1A14);
    }

    CursorMao(ItemDoMenuSobMouse() >= 0);

    for (int i = 0; i < MENU_ITENS; i++)
    {
        int centroY = MENU_Y0 + i * MENU_PASSO;
        int topo = centroY - MENU_BARRA_A / 2;
        if (i == menuSel)
        {
            HDRetanguloRedondo(MENU_BARRA_X, topo, MENU_BARRA_L, MENU_BARRA_A, 10, 0xFFE3CC, 255, 0xFF6A13, 3);
            HDTriangulo(MENU_BARRA_X + 16, centroY - 9, MENU_BARRA_X + 16, centroY + 9, MENU_BARRA_X + 32, centroY, 0xFF6A13);
            HDTextoCentro(MENU_TEXTOS[i], TELA_LARGURA, centroY, 28, 0xE8540A);
        }
        else
        {
            HDRetanguloRedondo(MENU_BARRA_X, topo, MENU_BARRA_L, MENU_BARRA_A, 10, 0xFFFFFF, 110, 0xE9CDB5, 2);
            HDTextoCentro(MENU_TEXTOS[i], TELA_LARGURA, centroY, 28, 0x2B1A14);
        }
    }
}

// ------------------------------------------------------------
//  TELAS NO ESTILO DO MENU PRINCIPAL (Como jogar, Recordes e Fim de jogo)
//  Tudo em alta resolucao (pixels da janela): mesmo cenario, paineis arredondados e botoes laranja.
// ------------------------------------------------------------
void DesenharFundoMenu()
{
    if (imgMenuVazio >= 0) HDImagem(imgMenuVazio, 0, 0);
    else HDFundo(0xFDF3E9);
}

void DesenharTituloTela(const char* texto)
{
    HDTextoCentro(texto, TELA_LARGURA + 3, 69, 46, MN_SOMBRA);
    HDTextoCentro(texto, TELA_LARGURA, 66, 46, MN_LARANJA);
}

void DesenharPainel(int altura)
{
    HDRetanguloRedondo(PN_X, PN_Y, PN_L, altura, 16, 0xFFFFFF, 190, MN_BORDA, 3);
}

// o mesmo botao do menu principal: selecionado = fundo creme, borda laranja e setinha
void DesenharBotao(const char* texto, int x, int y, int largura, int altura, int tamanho, bool destaque, bool seta)
{
    int centroX = x + largura / 2, centroY = y + altura / 2;
    if (destaque)
    {
        HDRetanguloRedondo(x, y, largura, altura, 10, MN_DESTAQUE, 255, MN_LARANJA, 3);
        if (seta) HDTriangulo(x + 16, centroY - 9, x + 16, centroY + 9, x + 32, centroY, MN_LARANJA);
        HDTextoCentro(texto, centroX, centroY, tamanho, MN_LARANJA_ESC);
    }
    else
    {
        HDRetanguloRedondo(x, y, largura, altura, 10, 0xFFFFFF, 110, MN_BORDA, 2);
        HDTextoCentro(texto, centroX, centroY, tamanho, MN_TEXTO);
    }
}

void DesenharPilulas()
{
    DesenharBotao("Modo Pilha", PILULA1_X, PILULA_Y, PILULA_L, PILULA_A, 22, modoTela == MODO_PILHA, false);
    DesenharBotao("Modo Buf\xEA", PILULA2_X, PILULA_Y, PILULA_L, PILULA_A, 22, modoTela == MODO_BUFE, false);
}

void DesenharBotaoVoltar()
{
    DesenharBotao("ENTER  -  Voltar", VOLTAR_X, VOLTAR_Y, VOLTAR_L, VOLTAR_A, 26, true, true);
}

// uma linha numerada da tela Como jogar (numero em laranja, texto em marrom)
void LinhaAjuda(int i, const char* numero, const char* texto)
{
    int passo = 23;      // as duas ajudas tem ate 9 linhas
    int y = 190 + i * passo;
    HDTexto(numero, PN_X + 30, y, 19, MN_LARANJA);
    HDTexto(texto, PN_X + 62, y, 19, MN_TEXTO);
}

void DesenharAjuda()
{
    DesenharFundoMenu();
    DesenharTituloTela("Como jogar");
    DesenharPainel(PN_A);
    DesenharPilulas();
    CursorMao(CursorEmBotaoDeTela());

    if (modoTela == MODO_BUFE)
    {
        LinhaAjuda(0, "1.", "O chefe mostra a \xE1rvore que quer na mesa.");
        LinhaAjuda(1, "2.", "Todo prato pego \xE9 INSERIDO na mesa pela regra");
        LinhaAjuda(2, "", "da ABB: menor \xE0 esquerda, maior \xE0 direita.");
        LinhaAjuda(3, "3.", "A forma depende da ORDEM: o pai vem antes");
        LinhaAjuda(4, "", "dos filhos. Comece pela raiz!");
        LinhaAjuda(5, "4.", "Lugar errado: perde vida, tempo volta a 60%.");
        LinhaAjuda(6, "5.", "Prato certo +1 s. Prato repetido volta sem custo.");
        LinhaAjuda(7, "6.", "ESPA\xC7O: dica dos pratos que cabem (-2 s).");
        LinhaAjuda(8, "7.", "Mesa igual ao pedido: sobra de tempo vira pontos.");
    }
    else
    {
        LinhaAjuda(0, "1.", "Na cortina aparece a ordem de entrega,");
        LinhaAjuda(1, "", "de baixo para cima.");
        LinhaAjuda(2, "2.", "Mova o gar\xE7om com as setas ou com A e D.");
        LinhaAjuda(3, "3.", "Todo prato pego entra na bandeja (a pilha).");
        LinhaAjuda(4, "4.", "O chefe recebe pelo TOPO: empilhe ao contr\xE1rio.");
        LinhaAjuda(5, "5.", "ESPA\xC7O descarta o prato do topo (-1,5 s).");
        LinhaAjuda(6, "6.", "Pedido recusado: perde vida, tempo volta a 60%.");
        LinhaAjuda(7, "7.", "Prato certo +1 s; a sobra de tempo vira pontos.");
        LinhaAjuda(8, "8.", "Cada n\xEDvel tem tempo limite.");
    }
    HDTextoCentro("<  >  trocam de modo        M  -  liga/desliga a m\xFAsica", TELA_LARGURA, 398, 16, 0x8A6A55);
    HDTextoCentro("-  e  +  diminuem e aumentam o volume        ESC  -  menu", TELA_LARGURA, 418, 16, 0x8A6A55);

    DesenharBotaoVoltar();
}

void DesenharFim()
{
    char texto[80];
    DesenharFundoMenu();
    DesenharTituloTela("Fim de jogo");
    DesenharPainel(190);

    HDTextoCentro(motivo, TELA_LARGURA, 148, 24, MN_TEXTO);
    snprintf(texto, sizeof(texto), "%s  -  N\xEDvel %d  -  %d pontos", modo == MODO_BUFE ? "Buf\xEA" : "Pilha", nivel, pontos);
    HDTextoCentro(texto, TELA_LARGURA, 196, 28, MN_LARANJA_ESC);
    if (novoRecorde) HDTextoCentro("Novo recorde!", TELA_LARGURA, 246, 26, (sinf(relogio * 6) > 0) ? MN_VERDE : MN_LARANJA);
    else if (posicaoUltima > 0)
    {
        snprintf(texto, sizeof(texto), "Entrou no Top 10: %d\xBA lugar", posicaoUltima);
        HDTextoCentro(texto, TELA_LARGURA, 246, 24, MN_VERDE);
    }

    CursorMao(ItemDoFimSobMouse() >= 0);
    for (int i = 0; i < FIM_ITENS; i++)
    {
        DesenharBotao(FIM_TEXTOS[i], FIM_BX, FIM_Y0 + i * FIM_PASSO - FIM_BA / 2, FIM_BL, FIM_BA, 28, i == fimSel, true);
    }
}

// Tela NOME: a partida entrou no Top 10 e o jogador digita o nome
void DesenharNome()
{
    char texto[80];
    ArvoreAVL& recordes = RecordesDoModo(modo);
    bool melhor = recordes.Vazia() || pontos > recordes.MaiorPontos();
    DesenharFundoMenu();
    DesenharTituloTela(melhor ? "Novo recorde!" : "Top 10!");
    DesenharPainel(250);

    snprintf(texto, sizeof(texto), "Voc\xEA entrou no Top 10 do modo %s!", modo == MODO_BUFE ? "Buf\xEA" : "Pilha");
    HDTextoCentro(texto, TELA_LARGURA, 148, 24, MN_TEXTO);
    snprintf(texto, sizeof(texto), "N\xEDvel %d  -  %d pontos", nivel, pontos);
    HDTextoCentro(texto, TELA_LARGURA, 190, 28, MN_LARANJA_ESC);
    HDTextoCentro("Digite seu nome:", TELA_LARGURA, 238, 22, MN_TEXTO);

    HDRetanguloRedondo(300, 262, 360, 48, 10, 0xFFFFFF, 255, MN_LARANJA, 3);
    bool piscando = sinf(relogio * 7) > 0;
    snprintf(texto, sizeof(texto), "%s%s", nomeDigitado, piscando ? "_" : " ");
    HDTextoCentro(texto, TELA_LARGURA, 286, 28, MN_TEXTO);

    HDTextoCentro("ENTER  -  confirmar          ESC  -  pular", TELA_LARGURA, 334, 18, 0x8A6A55);
}

// A tela de recordes: a lista do maior para o menor e o desenho da propria AVL
void DesenharRecordes()
{
    char texto[80];
    ArvoreAVL& recordes = RecordesDoModo(modoTela);
    int destaque = (modoTela == modoUltima) ? ultimaOrdem : -1;     // so destaca a ultima partida no modo dela

    DesenharFundoMenu();
    DesenharTituloTela("Recordes");
    DesenharPainel(PN_A);
    DesenharPilulas();
    CursorMao(CursorEmBotaoDeTela());
    DesenharBotaoVoltar();

    if (recordes.Vazia())
    {
        HDTextoCentro("Ainda n\xE3o h\xE1 recordes neste modo.", TELA_LARGURA, 250, 24, MN_TEXTO);
        HDTextoCentro("Jogue uma partida!", TELA_LARGURA, 286, 24, MN_LARANJA_ESC);
        return;
    }

    // a lista: percurso In-Ordem invertido (Direita, Raiz, Esquerda)
    Recorde lista[16];
    int total = recordes.ListaDecrescente(lista);
    HDTexto("Top 10", PN_X + 30, 184, 22, MN_LARANJA);
    for (int i = 0; i < total && i < MAX_RECORDES; i++)
    {
        int y = 212 + i * 21;
        bool eh = (lista[i].Ordem == destaque);
        unsigned int cor = eh ? MN_LARANJA_ESC : MN_TEXTO;
        if (eh) HDRetanguloRedondo(PN_X + 20, y - 11, 236, 22, 6, MN_DESTAQUE, 255, MN_LARANJA, 2);
        snprintf(texto, sizeof(texto), "%d.", i + 1);
        HDTexto(texto, PN_X + 28, y, 16, cor);
        HDTexto(lista[i].Nome, PN_X + 58, y, 16, cor);
        snprintf(texto, sizeof(texto), "%d", lista[i].Pontos);
        HDTexto(texto, PN_X + 160, y, 16, cor);
        snprintf(texto, sizeof(texto), "N%d", lista[i].NivelJogo);
        HDTexto(texto, PN_X + 220, y, 14, cor);
    }
    HDLinha(PN_X + 262, 176, PN_X + 262, 420, MN_BORDA, 2);

    // a arvore: a coluna de cada no vem do percurso In-Ordem e a linha e o nivel na arvore
    NoDesenhoAVL nos[16];
    int n = recordes.ParaDesenho(nos);
    int altura = recordes.Altura();
    int areaX = PN_X + 275, areaL = PN_L - 275 - 12;               // faixa a direita da lista
    int passoX = areaL / n;
    if (passoX > 38) passoX = 38;
    int inicio = areaX + areaL / 2 - (n - 1) * passoX / 2;
    int passoY = (altura > 1) ? 160 / (altura - 1) : 0;
    if (passoY > 50) passoY = 50;

    int x[16], y[16];
    for (int i = 0; i < n; i++)
    {
        x[i] = inicio + nos[i].coluna * passoX;
        y[i] = 198 + nos[i].linha * passoY;
    }

    // o caminho da busca pela ultima partida: o no dela e todos os seus ancestrais ate a raiz
    bool caminho[16];
    for (int i = 0; i < n; i++) caminho[i] = false;
    int achado = -1, visitados = 0;
    for (int i = 0; i < n; i++)
    {
        if (nos[i].Ordem == destaque) achado = i;
    }
    for (int i = achado; i != -1; i = nos[i].pai)
    {
        caminho[i] = true;
        visitados++;
    }

    for (int i = 0; i < n; i++)
    {
        if (nos[i].pai != -1)
        {
            if (caminho[i]) HDLinha(x[nos[i].pai], y[nos[i].pai], x[i], y[i], MN_LARANJA, 4);
            else HDLinha(x[nos[i].pai], y[nos[i].pai], x[i], y[i], 0xCDB097, 2);
        }
    }
    for (int i = 0; i < n; i++)
    {
        unsigned int fundo = 0xFFF6EC, borda = 0xCDB097, corTexto = MN_TEXTO;
        int espessura = 2;
        if (caminho[i])
        {
            fundo = MN_DESTAQUE;
            borda = MN_LARANJA;
            corTexto = MN_LARANJA_ESC;
            espessura = 3;
        }
        if (i == achado)
        {
            fundo = MN_LARANJA;
            borda = MN_LARANJA_ESC;
            corTexto = 0xFFFFFF;
        }
        HDElipse(x[i], y[i], 23, 11, fundo, borda, espessura);
        snprintf(texto, sizeof(texto), "%d", nos[i].Pontos);
        HDTextoCentro(texto, x[i], y[i], 14, corTexto);
        // o fator de balanceamento de cada no (numa AVL e sempre -1, 0 ou +1)
        if (nos[i].Bal > 0) snprintf(texto, sizeof(texto), "+%d", nos[i].Bal);
        else snprintf(texto, sizeof(texto), "%d", nos[i].Bal);
        HDTextoCentro(texto, x[i], y[i] + 19, 11, 0x8A6A55);
    }

    snprintf(texto, sizeof(texto), "AVL: altura %d, %d n\xF3s, %d rota\xE7\xF5\x65s", altura, n, recordes.Rotacoes());
    HDTextoCentro(texto, areaX + areaL / 2, 394, 16, MN_TEXTO);
    if (achado != -1)
    {
        snprintf(texto, sizeof(texto), "Sua partida: %d\xBA, busca em %d n\xF3s", posicaoUltima, visitados);
        HDTextoCentro(texto, areaX + areaL / 2, 416, 15, MN_LARANJA_ESC);
    }
    else if (recordes.UltimaRotacao()[0] != '\0')
    {
        snprintf(texto, sizeof(texto), "\xDAltima rota\xE7\xE3o: %s", recordes.UltimaRotacao());
        HDTextoCentro(texto, areaX + areaL / 2, 416, 15, MN_TEXTO);
    }
}

// controle de volume das telas em alta resolucao: rotulo + 10 barrinhas (clique, ou teclas - e +)
void DesenharVolumeHD()
{
    HDRetanguloRedondo(VOL_X, VOL_Y, VOL_L, VOL_A, 10, 0xFFFFFF, 210, MN_BORDA, 2);
    HDTexto("Volume", VOL_X + 12, VOL_Y + VOL_A / 2, 16, MN_TEXTO);
    for (int i = 0; i < 10; i++)
    {
        int h = 6 + i * 2;
        unsigned int cor = (i < volumeNivel) ? MN_LARANJA : MN_BORDA;
        HDRetanguloRedondo(VOL_X + 76 + i * 12, VOL_Y + VOL_A - 7 - h, 8, h, 2, cor, 255, cor, 0);
    }
    if (VolumeSobMouse() >= 0) CursorMao(true);
}

void DesenharJogo()
{
    if (estado == MENU)
    {
        DesenharMenu();
        DesenharVolumeHD();
        return;
    }
    if (estado == AJUDA)
    {
        DesenharAjuda();
        DesenharVolumeHD();
        return;
    }
    if (estado == RECORDES)
    {
        DesenharRecordes();
        DesenharVolumeHD();
        return;
    }
    if (estado == FIM)
    {
        DesenharFim();
        DesenharVolumeHD();
        return;
    }
    if (estado == NOME)
    {
        DesenharNome();
        return;
    }

    DesenharBarraDeCima();

    // a area do jogo fica abaixo da barra de cima
    MoverDesenho(BARRA_CIMA);
    DesenharArea();
    MoverDesenho(0);

    // barra de baixo com a mensagem
    Retangulo(0, BARRA_CIMA + ALTURA, LARGURA, BARRA_BAIXO, ROXO);
    TextoCentro(mensagem, LARGURA / 2, BARRA_CIMA + ALTURA + 3, 14, corMensagem);

}
