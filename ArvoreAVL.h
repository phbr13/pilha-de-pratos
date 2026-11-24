// ArvoreAVL.h - a estrutura de dados ARVORE AVL (ABB que se rebalanceia sozinha com rotacoes)
// Usada nos recordes (Top 10 de cada modo). Novidade da versao final.
//
// Por que AVL nos recordes: as pontuacoes tendem a chegar em ordem crescente (o jogador melhora),
// e numa ABB comum isso vira uma "lista torta" (cada recorde novo entra sempre a direita).
// A AVL confere o fator de balanceamento de cada no na volta da insercao/remocao e, se algum
// lado ficou 2 niveis mais alto que o outro, faz uma rotacao. A altura fica sempre perto de log2(n).
//
// Chave: (Pontos, Ordem). Ordem e um numero unico dado a cada partida, entao duas partidas com a
// MESMA pontuacao podem ficar na arvore (na ABB antiga, o empate era recusado pelo Insere).
// Em caso de empate, quem fez primeiro fica na frente.
#pragma once

const int TAM_NOME = 11;           // ate 10 letras + o '\0'

// Um no da AVL
struct NodeAVL
{
    int Pontos;                    // primeira parte da chave
    int Ordem;                     // segunda parte da chave: desempata (quanto menor, mais antiga)
    int NivelJogo;                 // nivel alcancado na partida
    char Nome[TAM_NOME];           // nome do jogador
    int Altura;                    // altura da subarvore que comeca neste no (folha = 1)
    NodeAVL* Esq;                  // chaves menores
    NodeAVL* Dir;                  // chaves maiores
};

// Uma linha do Top 10 (copia de um no, para a tela)
struct Recorde
{
    int Pontos;
    int Ordem;
    int NivelJogo;
    char Nome[TAM_NOME];
};

// Um no copiado para desenhar a arvore na tela
struct NoDesenhoAVL
{
    int Pontos;
    int Ordem;
    int linha;                     // nivel do no na arvore (0 = raiz)
    int coluna;                    // posicao no percurso In-Ordem
    int pai;                       // indice do pai no vetor (-1 = raiz)
    int Bal;                       // fator de balanceamento: altura(Dir) - altura(Esq), sempre -1, 0 ou 1
};

class ArvoreAVL
{
private:
    NodeAVL* raiz;
    int quantidade;
    int proximaOrdem;              // a Ordem que a proxima partida vai receber
    int rotacoes;                  // quantas rotacoes ja foram feitas (mostrado na tela)
    char ultimaRotacao[48];        // descricao da ultima rotacao (mostrado na tela)

    // auxiliares
    static bool Menor(int pA, int oA, int pB, int oB);   // a chave A vem antes da chave B?
    static int Alt(NodeAVL* R);
    static void AtualizaAltura(NodeAVL* R);
    static int FatorBal(NodeAVL* R);

    // rotacoes
    void RotacaoDireita(NodeAVL*& R);
    void RotacaoEsquerda(NodeAVL*& R);
    void Rebalanceia(NodeAVL*& R);

    // versoes recursivas
    void Insere(NodeAVL*& R, NodeAVL* novo);
    void RemoveMenor(NodeAVL*& R);
    void Destroi(NodeAVL*& R);
    void ListaDecrescente(NodeAVL* R, Recorde v[], int& n);
    void ParaDesenho(NodeAVL* R, int linha, int pai, NoDesenhoAVL v[], int& n, int& coluna);
    void SalvaPreOrdem(NodeAVL* R, void* arquivo);
    bool Balanceada(NodeAVL* R);

public:
    ArvoreAVL();
    ~ArvoreAVL();
    bool Vazia();
    int Quantidade();
    int Altura();
    int Rotacoes();
    const char* UltimaRotacao();

    int Insere(int pontos, int nivelJogo, const char* nome);  // devolve a Ordem dada a esta partida
    bool RemoveMenor();                                        // tira a pior pontuacao (no mais a esquerda)
    int MaiorPontos();                                         // pre-condicao: nao vazia
    int MenorPontos();                                         // pre-condicao: nao vazia
    bool EntrariaNoTop(int pontos, int limite);                // esta pontuacao entraria entre as 'limite' melhores?
    void Destroi();

    int ListaDecrescente(Recorde v[]);                         // In-Ordem invertido: do maior para o menor
    int ParaDesenho(NoDesenhoAVL v[]);
    int Posicao(int ordem);                                    // posicao (1 = primeiro) da partida no ranking, ou -1
    bool Balanceada();                                         // confere a propriedade AVL em todos os nos (testes)

    void Salvar(const char* arquivo);
    void Carregar(const char* arquivo);
};
