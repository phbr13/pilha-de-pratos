// Arvore.h - a estrutura de dados ARVORE BINARIA DE BUSCA (ABB)
// Usada no modo Bufe (o pedido do chefe e a mesa montada pelo jogador) e nos recordes
#pragma once
#include <cstdio>

// Um no da arvore: guarda um valor e aponta para as duas subarvores
struct NodeArvore
{
    int Info;              // a chave da ABB: o numero do prato (Bufe) ou os pontos da partida (recordes)
    int NivelJogo;         // o nivel do jogo (usado nos recordes)
    NodeArvore* Esq;       // valores menores
    NodeArvore* Dir;       // valores maiores
};

// Um no copiado para desenhar a arvore na tela
struct NoDesenho
{
    int Info;
    int NivelJogo;
    int linha;             // nivel do no na arvore (0 = raiz)
    int coluna;            // posicao no percurso In-Ordem (da esquerda para a direita)
    int pai;               // indice do pai no vetor (-1 = raiz)
};

class Arvore
{
private:
    NodeArvore* raiz;
    int quantidade;

    bool EstaNaArvore(NodeArvore* R, int X);
    void Insere(NodeArvore*& R, int X, int nivelJogo, bool& Ok);
    void Remove(NodeArvore*& R, int X, bool& Ok);
    void Destroi(NodeArvore*& R);
    int Altura(NodeArvore* R);
    NodeArvore* MaiorNo(NodeArvore* R);
    NodeArvore* MenorNo(NodeArvore* R);
    void ListaDecrescente(NodeArvore* R, int pontos[], int niveis[], int& n);
    void ParaDesenho(NodeArvore* R, int linha, int pai, NoDesenho v[], int& n, int& coluna);
    void SalvaPreOrdem(NodeArvore* R, FILE* arquivo);
    void PreOrdem(NodeArvore* R, int v[], int& n);
    int Pai(NodeArvore* R, int X, int paiDeR);
    bool Contida(NodeArvore* A, NodeArvore* B);

public:
    Arvore();
    ~Arvore();
    bool Vazia();
    int Quantidade();
    bool EstaNaArvore(int X);
    bool Insere(int X, int nivelJogo);
    bool Remove(int X);
    void Destroi();
    int Altura();
    int Maior();
    int Menor();
    int ListaDecrescente(int pontos[], int niveis[]);
    int ParaDesenho(NoDesenho v[]);
    void Salvar(const char* arquivo);
    void Carregar(const char* arquivo);

    // novas na Fase 2 para o modo Bufe
    int PreOrdem(int v[]);                  // copia os valores em Pre-Ordem (Raiz, Esquerda, Direita)
    int Pai(int X);                         // o valor do pai de X (-1 se X e a raiz ou nao esta na arvore)
    bool ContidaEm(Arvore& outra);          // cada no desta arvore esta no MESMO lugar na outra?
    bool MesmaForma(Arvore& outra);         // as duas arvores sao identicas, no a no?
};
