#include "Pilha.h"

Pilha::Pilha()
{
    topo = nullptr;
    tamanho = 0;
}

Pilha::~Pilha()
{
    Limpar();
}

int Pilha::Tamanho()
{
    return tamanho;
}

bool Pilha::EstaVazia()
{
    return topo == nullptr;
}

// Coloca um prato no topo
void Pilha::Empilhar(Cor valor)
{
    Node* novo = new Node();
    novo->valor = valor;
    novo->next = topo;
    topo = novo;
    tamanho++;
}

// Tira o prato do topo e devolve ele
Cor Pilha::Desempilhar()
{
    if (topo == nullptr)
    {
        return AZUL;    // pilha vazia (o jogo nunca chama assim)
    }
    Node* remover = topo;
    Cor valor = remover->valor;
    topo = topo->next;
    delete remover;
    tamanho--;
    return valor;
}

// So olha o prato do topo, sem tirar
Cor Pilha::Topo()
{
    if (topo == nullptr)
    {
        return AZUL;
    }
    return topo->valor;
}

// Esvazia a pilha
void Pilha::Limpar()
{
    while (topo != nullptr)
    {
        Node* remover = topo;
        topo = topo->next;
        delete remover;
    }
    tamanho = 0;
}

// Copia a pilha para um vetor (da base ate o topo). So serve para desenhar.
void Pilha::ParaVetorBaseAoTopo(Cor v[])
{
    Node* atual = topo;
    int i = tamanho - 1;
    while (atual != nullptr)
    {
        v[i] = atual->valor;
        atual = atual->next;
        i--;
    }
}
