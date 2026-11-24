// teste_arvore.cpp - testa o TAD Arvore sozinho, sem interface grafica
// Compilar: g++ -std=c++14 teste_arvore.cpp Arvore.cpp -o teste_arvore
#include "Arvore.h"
#include <cstdio>

int falhas = 0;
void Confere(bool ok, const char* nome)
{
    printf("[%s] %s\n", ok ? " OK " : "FALHOU", nome);
    if (!ok) falhas++;
}

int main()
{
    // 1. Insercao e valores repetidos
    Arvore a;
    int valores[] = { 50, 30, 70, 20, 40, 60, 80, 39 };
    for (int v : valores) a.Insere(v, 0);
    Confere(a.Quantidade() == 8, "insere 8 valores");
    Confere(!a.Insere(40, 0) && a.Quantidade() == 8, "recusa valor repetido");

    // 2. Busca, maior, menor, altura e pai
    Confere(a.EstaNaArvore(39) && !a.EstaNaArvore(45), "EstaNaArvore");
    Confere(a.Maior() == 80 && a.Menor() == 20, "Maior e Menor");
    Confere(a.Altura() == 4, "Altura");
    Confere(a.Pai(39) == 40 && a.Pai(30) == 50 && a.Pai(50) == -1 && a.Pai(45) == -1, "Pai");

    // 3. Pre-Ordem
    int v[16];
    int n = a.PreOrdem(v);
    int esperado[] = { 50, 30, 20, 40, 39, 70, 60, 80 };
    bool igual = (n == 8);
    for (int i = 0; i < n && igual; i++) igual = (v[i] == esperado[i]);
    Confere(igual, "PreOrdem: 50 30 20 40 39 70 60 80");

    // 4. A FORMA depende da ORDEM de insercao (a base do modo Bufe)
    Arvore b, c;
    int ordem1[] = { 50, 30, 70 };     // raiz primeiro
    int ordem2[] = { 30, 50, 70 };     // mesmos valores, outra ordem
    for (int x : ordem1) b.Insere(x, 0);
    for (int x : ordem2) c.Insere(x, 0);
    Confere(b.Altura() == 2 && c.Altura() == 3, "mesmos valores, ordens diferentes: alturas 2 e 3");
    Confere(!b.MesmaForma(c), "mesmos valores, ordens diferentes: formas diferentes");

    // 5. Inserir na Pre-Ordem reconstroi a mesma forma
    Arvore copia;
    for (int i = 0; i < n; i++) copia.Insere(v[i], 0);
    Confere(copia.MesmaForma(a) && a.MesmaForma(copia), "inserir em Pre-Ordem reconstroi a forma");

    // 6. ContidaEm: a mesa montada aos poucos esta sempre contida no pedido
    Arvore mesa;
    mesa.Insere(50, 0);
    mesa.Insere(30, 0);
    Confere(mesa.ContidaEm(a) && !mesa.MesmaForma(a), "mesa parcial contida no pedido");
    mesa.Insere(39, 0);                // o 39 chegou antes do 40: vira filho direito do 30
    Confere(!mesa.ContidaEm(a), "prato fora de ordem: mesa deixa de estar contida");
    mesa.Remove(39);                   // o prato errado sai (no terminal)
    Confere(mesa.ContidaEm(a) && mesa.Quantidade() == 2, "remove o prato errado e volta a estar contida");

    // 7. Os tres casos de remocao
    Arvore r;
    for (int x : valores) r.Insere(x, 0);
    r.Remove(20);                      // sem filhos
    r.Remove(40);                      // um filho (o 39)
    Confere(r.Pai(39) == 30, "remove no com um filho: o 39 sobe");
    r.Remove(50);                      // dois filhos: o maior da esquerda (39) vai para a raiz
    Confere(r.Pai(39) == -1 && r.EstaNaArvore(39) && r.Quantidade() == 5, "remove raiz com dois filhos");

    // 8. Salvar e carregar mantem a forma
    a.Salvar("teste_arvore.txt");
    Arvore lida;
    lida.Carregar("teste_arvore.txt");
    Confere(lida.MesmaForma(a), "salvar em Pre-Ordem e carregar: mesma forma");
    remove("teste_arvore.txt");

    // 9. Top 10 com 15 pontuacoes crescentes
    Arvore top;
    for (int p = 100; p <= 1500; p += 100)
    {
        top.Insere(p, 1);
        if (top.Quantidade() > 10) top.Remove(top.Menor());
    }
    Confere(top.Quantidade() == 10 && top.Menor() == 600 && top.Maior() == 1500, "Top 10: sobram de 600 a 1500");

    printf("\n%s (%d falha(s))\n", falhas == 0 ? "Todos os testes passaram." : "Ha testes falhando.", falhas);
    return falhas;
}
