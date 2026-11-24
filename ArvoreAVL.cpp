// ArvoreAVL.cpp - implementacao da Arvore AVL dos recordes
// Mesmo padrao da Arvore.cpp: algoritmos recursivos, ponteiro R passado por referencia,
// e os casos tratados um a um. A diferenca e que, na VOLTA da recursao, cada no confere
// o proprio balanceamento e, se precisar, faz uma rotacao.
#include "ArvoreAVL.h"
#include <cstdio>
#include <cstring>

ArvoreAVL::ArvoreAVL()
{
    raiz = nullptr;
    quantidade = 0;
    proximaOrdem = 1;
    rotacoes = 0;
    ultimaRotacao[0] = '\0';
}

ArvoreAVL::~ArvoreAVL()
{
    Destroi(raiz);
}

bool ArvoreAVL::Vazia() { return raiz == nullptr; }
int ArvoreAVL::Quantidade() { return quantidade; }
int ArvoreAVL::Altura() { return Alt(raiz); }
int ArvoreAVL::Rotacoes() { return rotacoes; }
const char* ArvoreAVL::UltimaRotacao() { return ultimaRotacao; }

// ------------------------------------------------------------
//  Auxiliares
// ------------------------------------------------------------

// A chave e (Pontos, Ordem). Menos pontos vem antes (fica a esquerda).
// Empate: a partida mais NOVA (Ordem maior) vem antes, para a mais antiga ficar na frente do ranking.
bool ArvoreAVL::Menor(int pA, int oA, int pB, int oB)
{
    if (pA != pB) return pA < pB;
    return oA > oB;
}

int ArvoreAVL::Alt(NodeAVL* R)
{
    if (R == nullptr) return 0;
    return R->Altura;
}

void ArvoreAVL::AtualizaAltura(NodeAVL* R)
{
    int e = Alt(R->Esq), d = Alt(R->Dir);
    R->Altura = 1 + (e > d ? e : d);
}

// Fator de balanceamento: altura da direita menos altura da esquerda.
// Numa AVL ele e sempre -1, 0 ou +1. Se virar -2 ou +2, e hora de rotacionar.
int ArvoreAVL::FatorBal(NodeAVL* R)
{
    if (R == nullptr) return 0;
    return Alt(R->Dir) - Alt(R->Esq);
}

// ------------------------------------------------------------
//  Rotacoes
// ------------------------------------------------------------

// Rotacao simples a DIREITA (o lado esquerdo ficou alto demais):
//
//         R                 E
//        / \               / \     .
//       E   c     -->     a   R
//      / \                   / \   .
//     a   b                 b   c
//
// A ordem In-Ordem (a, E, b, R, c) nao muda: a arvore continua sendo uma ABB.
void ArvoreAVL::RotacaoDireita(NodeAVL*& R)
{
    NodeAVL* E = R->Esq;
    R->Esq = E->Dir;               // b passa a ser filho esquerdo de R
    E->Dir = R;                    // R desce para a direita de E
    AtualizaAltura(R);             // R primeiro: agora ele esta embaixo
    AtualizaAltura(E);
    R = E;                         // E sobe para o lugar de R (o pai ja aponta para ele)
    rotacoes++;
}

// Rotacao simples a ESQUERDA: o espelho da anterior (o lado direito ficou alto demais)
void ArvoreAVL::RotacaoEsquerda(NodeAVL*& R)
{
    NodeAVL* D = R->Dir;
    R->Dir = D->Esq;
    D->Esq = R;
    AtualizaAltura(R);
    AtualizaAltura(D);
    R = D;
    rotacoes++;
}

// Chamada na volta da recursao, em cada no do caminho
void ArvoreAVL::Rebalanceia(NodeAVL*& R)
{
    AtualizaAltura(R);
    int fb = FatorBal(R);
    int chave = R->Pontos;

    if (fb < -1)                                       // Caso 1: esquerda pesada
    {
        if (FatorBal(R->Esq) > 0)                      // 1b: o filho esquerdo pende para a direita (zigue-zague)
        {
            RotacaoEsquerda(R->Esq);
            RotacaoDireita(R);
            snprintf(ultimaRotacao, sizeof(ultimaRotacao), "dupla esq-dir (%d)", chave);
        }
        else                                           // 1a: em linha reta para a esquerda
        {
            RotacaoDireita(R);
            snprintf(ultimaRotacao, sizeof(ultimaRotacao), "simples dir. (%d)", chave);
        }
    }
    else if (fb > 1)                                   // Caso 2: direita pesada
    {
        if (FatorBal(R->Dir) < 0)                      // 2b: zigue-zague
        {
            RotacaoDireita(R->Dir);
            RotacaoEsquerda(R);
            snprintf(ultimaRotacao, sizeof(ultimaRotacao), "dupla dir-esq (%d)", chave);
        }
        else                                           // 2a: em linha reta para a direita
        {
            RotacaoEsquerda(R);
            snprintf(ultimaRotacao, sizeof(ultimaRotacao), "simples esq. (%d)", chave);
        }
    }
    // Caso 3: fb e -1, 0 ou 1, ja esta balanceado
}

// ------------------------------------------------------------
//  Insere
// ------------------------------------------------------------
int ArvoreAVL::Insere(int pontos, int nivelJogo, const char* nome)
{
    NodeAVL* novo = new NodeAVL();
    novo->Pontos = pontos;
    novo->Ordem = proximaOrdem++;
    novo->NivelJogo = nivelJogo;
    snprintf(novo->Nome, TAM_NOME, "%s", (nome != nullptr && nome[0] != '\0') ? nome : "Garcom");
    novo->Altura = 1;
    novo->Esq = nullptr;
    novo->Dir = nullptr;
    Insere(raiz, novo);
    quantidade++;
    return novo->Ordem;
}

void ArvoreAVL::Insere(NodeAVL*& R, NodeAVL* novo)
{
    if (R == nullptr)                                  // Caso 1: achou o lugar (entra como no terminal)
    {
        R = novo;
        return;
    }
    // A chave e unica (a Ordem nunca repete), entao nao existe o caso "ja esta na arvore"
    if (Menor(novo->Pontos, novo->Ordem, R->Pontos, R->Ordem)) Insere(R->Esq, novo);   // Caso 2
    else Insere(R->Dir, novo);                                                         // Caso 3
    Rebalanceia(R);                                    // na volta: confere e, se preciso, rotaciona
}

// ------------------------------------------------------------
//  RemoveMenor: o Top 10 so guarda 10, entao sai sempre o pior (o no mais a esquerda)
// ------------------------------------------------------------
bool ArvoreAVL::RemoveMenor()
{
    if (raiz == nullptr) return false;
    RemoveMenor(raiz);
    quantidade--;
    return true;
}

void ArvoreAVL::RemoveMenor(NodeAVL*& R)
{
    if (R->Esq == nullptr)                             // Caso 1: R e o menor; o filho direito sobe
    {
        NodeAVL* P = R;
        R = R->Dir;
        delete P;
        return;
    }
    RemoveMenor(R->Esq);                               // Caso 2: o menor esta mais a esquerda
    Rebalanceia(R);                                    // a esquerda ficou mais baixa: pode precisar rotacionar
}

// ------------------------------------------------------------
//  Consultas
// ------------------------------------------------------------
int ArvoreAVL::MaiorPontos()
{
    NodeAVL* R = raiz;
    while (R->Dir != nullptr) R = R->Dir;
    return R->Pontos;
}

int ArvoreAVL::MenorPontos()
{
    NodeAVL* R = raiz;
    while (R->Esq != nullptr) R = R->Esq;
    return R->Pontos;
}

// Com a arvore cheia, a partida nova so entra se fizer MAIS pontos que a pior
// (no empate, a mais antiga continua na frente e a nova ficaria em 11o)
bool ArvoreAVL::EntrariaNoTop(int pontos, int limite)
{
    if (pontos <= 0) return false;
    if (quantidade < limite) return true;
    return pontos > MenorPontos();
}

void ArvoreAVL::Destroi()
{
    Destroi(raiz);
    quantidade = 0;
}

void ArvoreAVL::Destroi(NodeAVL*& R)
{
    if (R != nullptr)
    {
        Destroi(R->Esq);
        Destroi(R->Dir);
        delete R;
        R = nullptr;
    }
}

// ------------------------------------------------------------
//  Percursos
// ------------------------------------------------------------

// In-Ordem invertido (Direita, Raiz, Esquerda): do maior para o menor
int ArvoreAVL::ListaDecrescente(Recorde v[])
{
    int n = 0;
    ListaDecrescente(raiz, v, n);
    return n;
}

void ArvoreAVL::ListaDecrescente(NodeAVL* R, Recorde v[], int& n)
{
    if (R != nullptr)
    {
        ListaDecrescente(R->Dir, v, n);
        v[n].Pontos = R->Pontos;
        v[n].Ordem = R->Ordem;
        v[n].NivelJogo = R->NivelJogo;
        snprintf(v[n].Nome, TAM_NOME, "%s", R->Nome);
        n++;
        ListaDecrescente(R->Esq, v, n);
    }
}

int ArvoreAVL::Posicao(int ordem)
{
    Recorde v[64];
    int n = ListaDecrescente(v);
    for (int i = 0; i < n; i++)
    {
        if (v[i].Ordem == ordem) return i + 1;
    }
    return -1;
}

int ArvoreAVL::ParaDesenho(NoDesenhoAVL v[])
{
    int n = 0, coluna = 0;
    ParaDesenho(raiz, 0, -1, v, n, coluna);
    return n;
}

void ArvoreAVL::ParaDesenho(NodeAVL* R, int linha, int pai, NoDesenhoAVL v[], int& n, int& coluna)
{
    if (R != nullptr)
    {
        int eu = n;
        n++;
        v[eu].Pontos = R->Pontos;
        v[eu].Ordem = R->Ordem;
        v[eu].linha = linha;
        v[eu].pai = pai;
        v[eu].Bal = FatorBal(R);
        ParaDesenho(R->Esq, linha + 1, eu, v, n, coluna);
        v[eu].coluna = coluna;                         // In-Ordem: a coluna vem depois da esquerda
        coluna++;
        ParaDesenho(R->Dir, linha + 1, eu, v, n, coluna);
    }
}

// Confere, em todos os nos, que o fator esta entre -1 e 1 e que a altura guardada esta certa
bool ArvoreAVL::Balanceada()
{
    return Balanceada(raiz);
}

bool ArvoreAVL::Balanceada(NodeAVL* R)
{
    if (R == nullptr) return true;
    int e = Alt(R->Esq), d = Alt(R->Dir);
    if (R->Altura != 1 + (e > d ? e : d)) return false;
    if (d - e < -1 || d - e > 1) return false;
    if (R->Esq != nullptr && !Menor(R->Esq->Pontos, R->Esq->Ordem, R->Pontos, R->Ordem)) return false;
    if (R->Dir != nullptr && !Menor(R->Pontos, R->Ordem, R->Dir->Pontos, R->Dir->Ordem)) return false;
    return Balanceada(R->Esq) && Balanceada(R->Dir);
}

// ------------------------------------------------------------
//  Arquivo de recordes
//  Uma linha por partida, em Pre-Ordem: pontos nivel ordem nome
//  Tambem le o formato antigo da Fase 2 (so "pontos nivel"), para nao perder os recordes ja salvos.
// ------------------------------------------------------------
void ArvoreAVL::Salvar(const char* arquivo)
{
    FILE* f = fopen(arquivo, "w");
    if (f == nullptr) return;
    SalvaPreOrdem(raiz, f);
    fclose(f);
}

void ArvoreAVL::SalvaPreOrdem(NodeAVL* R, void* arquivo)
{
    if (R != nullptr)
    {
        fprintf((FILE*)arquivo, "%d %d %d %s\n", R->Pontos, R->NivelJogo, R->Ordem, R->Nome);
        SalvaPreOrdem(R->Esq, arquivo);
        SalvaPreOrdem(R->Dir, arquivo);
    }
}

void ArvoreAVL::Carregar(const char* arquivo)
{
    FILE* f = fopen(arquivo, "r");
    if (f == nullptr) return;                          // ainda nao ha recordes
    char linha[128];
    int maiorOrdem = 0;
    while (fgets(linha, sizeof(linha), f) != nullptr)
    {
        int pontos, nivelJogo, ordem = 0;
        char nome[TAM_NOME] = "";
        int lidos = sscanf(linha, "%d %d %d %10[^\r\n]", &pontos, &nivelJogo, &ordem, nome);
        if (lidos < 2) continue;
        if (lidos < 3) ordem = maiorOrdem + 1;         // formato antigo: sem ordem e sem nome
        if (lidos < 4) snprintf(nome, sizeof(nome), "Garcom");

        NodeAVL* novo = new NodeAVL();
        novo->Pontos = pontos;
        novo->Ordem = ordem;
        novo->NivelJogo = nivelJogo;
        snprintf(novo->Nome, TAM_NOME, "%s", nome);
        novo->Altura = 1;
        novo->Esq = nullptr;
        novo->Dir = nullptr;
        Insere(raiz, novo);
        quantidade++;
        if (ordem > maiorOrdem) maiorOrdem = ordem;
    }
    fclose(f);
    proximaOrdem = maiorOrdem + 1;
    rotacoes = 0;                                      // conta so as rotacoes feitas jogando
    ultimaRotacao[0] = '\0';
}
