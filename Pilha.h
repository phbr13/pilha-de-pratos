// Pilha.h - a estrutura de dados PILHA (o ultimo que entra e o primeiro que sai)
#pragma once

// As cores dos pratos
enum Cor { AZUL, VERMELHO, AMARELO, ROSA };

// Um no da pilha: guarda uma cor e aponta para o no de baixo
struct Node
{
    Cor valor;
    Node* next;
};

class Pilha
{
private:
    Node* topo;
    int tamanho;

public:
    Pilha();
    ~Pilha();
    int Tamanho();
    bool EstaVazia();
    void Empilhar(Cor valor);
    Cor Desempilhar();
    Cor Topo();
    void Limpar();
    void ParaVetorBaseAoTopo(Cor v[]);
};
