// teste_avl.cpp - testes do TAD Arvore AVL (sem interface grafica)
// Compilar: g++ -std=c++14 teste_avl.cpp ArvoreAVL.cpp Arvore.cpp -o teste_avl
#include "ArvoreAVL.h"
#include "Arvore.h"
#include <cstdio>
#include <cstring>

static int falhas = 0;

static void Confere(bool ok, const char* nome)
{
    printf("[%s] %s\n", ok ? " OK " : "FALHOU", nome);
    if (!ok) falhas++;
}

int main()
{
    // 1. Pontuacoes em ordem crescente: a ABB vira uma lista, a AVL fica baixa
    {
        Arvore abb;
        ArvoreAVL avl;
        for (int i = 1; i <= 10; i++)
        {
            abb.Insere(i * 100, 1);
            avl.Insere(i * 100, 1, "Teste");
        }
        printf("     10 recordes em ordem crescente: altura ABB = %d, altura AVL = %d, rotacoes = %d\n",
               abb.Altura(), avl.Altura(), avl.Rotacoes());
        Confere(abb.Altura() == 10, "ABB com valores crescentes fica com altura 10");
        Confere(avl.Altura() == 4, "AVL com os mesmos valores fica com altura 4");
        Confere(avl.Balanceada(), "AVL balanceada em todos os nos");
    }

    // 2. As quatro rotacoes
    {
        ArvoreAVL a;
        a.Insere(30, 1, "a"); a.Insere(20, 1, "b"); a.Insere(10, 1, "c");
        NoDesenhoAVL v[8];
        a.ParaDesenho(v);
        Confere(v[0].Pontos == 20 && strstr(a.UltimaRotacao(), "simples dir") != nullptr, "rotacao simples a direita (30, 20, 10)");

        ArvoreAVL b;
        b.Insere(10, 1, "a"); b.Insere(20, 1, "b"); b.Insere(30, 1, "c");
        b.ParaDesenho(v);
        Confere(v[0].Pontos == 20 && strstr(b.UltimaRotacao(), "simples esq") != nullptr, "rotacao simples a esquerda (10, 20, 30)");

        ArvoreAVL c;
        c.Insere(30, 1, "a"); c.Insere(10, 1, "b"); c.Insere(20, 1, "c");
        c.ParaDesenho(v);
        Confere(v[0].Pontos == 20 && c.Rotacoes() == 2 && strstr(c.UltimaRotacao(), "dupla esq-dir") != nullptr, "rotacao dupla esquerda-direita (30, 10, 20)");

        ArvoreAVL d;
        d.Insere(10, 1, "a"); d.Insere(30, 1, "b"); d.Insere(20, 1, "c");
        d.ParaDesenho(v);
        Confere(v[0].Pontos == 20 && d.Rotacoes() == 2 && strstr(d.UltimaRotacao(), "dupla dir-esq") != nullptr, "rotacao dupla direita-esquerda (10, 30, 20)");
    }

    // 3. Empate: duas partidas com a mesma pontuacao ficam as duas, e a mais antiga na frente
    {
        ArvoreAVL a;
        a.Insere(500, 2, "Ana");
        int ordemBia = a.Insere(500, 3, "Bia");
        a.Insere(700, 4, "Caio");
        Recorde r[8];
        int n = a.ListaDecrescente(r);
        Confere(n == 3, "empate: as duas partidas de 500 pontos ficam no ranking");
        Confere(strcmp(r[1].Nome, "Ana") == 0 && strcmp(r[2].Nome, "Bia") == 0, "empate: quem fez primeiro fica na frente");
        Confere(a.Posicao(ordemBia) == 3, "Posicao devolve o lugar no ranking");
    }

    // 4. Top 10: entra so quem passa a pior; a remocao do menor mantem o balanceamento
    {
        ArvoreAVL a;
        int valores[12] = { 300, 900, 150, 1200, 450, 600, 80, 1500, 700, 220, 1000, 50 };
        for (int i = 0; i < 12; i++)
        {
            if (a.EntrariaNoTop(valores[i], 10))
            {
                a.Insere(valores[i], 1, "x");
                if (a.Quantidade() > 10) a.RemoveMenor();
            }
        }
        Confere(a.Quantidade() == 10 && a.MenorPontos() == 150 && a.MaiorPontos() == 1500, "Top 10: sobram de 150 a 1500");
        Confere(a.Balanceada(), "Top 10: continua balanceada depois das remocoes");
        Confere(!a.EntrariaNoTop(150, 10), "Top 10: empatar com o ultimo nao entra");
        Confere(a.EntrariaNoTop(151, 10), "Top 10: passar o ultimo entra");
    }

    // 5. Muitas insercoes e remocoes: a propriedade AVL nunca quebra
    {
        ArvoreAVL a;
        bool ok = true;
        unsigned int s = 7;
        for (int i = 0; i < 2000; i++)
        {
            s = s * 1103515245u + 12345u;
            a.Insere((int)((s >> 8) % 5000), 1, "r");
            if (a.Quantidade() > 50) a.RemoveMenor();
            if (!a.Balanceada()) ok = false;
        }
        Confere(ok && a.Quantidade() == 50 && a.Altura() <= 7, "2000 insercoes aleatorias com remocoes: sempre AVL");
    }

    // 6. Salvar e carregar (com nome), e ler o arquivo antigo da Fase 2
    {
        ArvoreAVL a;
        a.Insere(800, 5, "Guilherme");
        a.Insere(800, 6, "Pedro");
        a.Insere(1200, 7, "Kaua");
        a.Salvar("teste_avl_tmp.txt");
        ArvoreAVL b;
        b.Carregar("teste_avl_tmp.txt");
        Recorde r[8];
        int n = b.ListaDecrescente(r);
        Confere(n == 3 && strcmp(r[0].Nome, "Kaua") == 0 && strcmp(r[1].Nome, "Guilherme") == 0 && strcmp(r[2].Nome, "Pedro") == 0,
                "salvar e carregar: nomes, empate e ordem preservados");
        int nova = b.Insere(10, 1, "Bruno");
        Confere(nova > 3, "depois de carregar, a proxima partida recebe uma Ordem nova");

        FILE* f = fopen("teste_avl_tmp.txt", "w");
        fprintf(f, "600 3\n300 2\n900 4\n");
        fclose(f);
        ArvoreAVL c;
        c.Carregar("teste_avl_tmp.txt");
        Confere(c.Quantidade() == 3 && c.MaiorPontos() == 900 && c.Balanceada(), "carrega o formato antigo (Fase 2)");
        remove("teste_avl_tmp.txt");
    }

    printf("\n%s (%d falha(s))\n", falhas == 0 ? "Todos os testes passaram." : "HA TESTES FALHANDO.", falhas);
    return falhas == 0 ? 0 : 1;
}
