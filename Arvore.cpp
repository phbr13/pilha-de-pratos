#include "Arvore.h"

// Cria: a arvore comeca vazia
Arvore::Arvore()
{
    raiz = nullptr;
    quantidade = 0;
}

Arvore::~Arvore()
{
    Destroi();
}

bool Arvore::Vazia()
{
    return raiz == nullptr;
}

int Arvore::Quantidade()
{
    return quantidade;
}

// ------------------------------------------------------------
//  Esta na arvore?
// ------------------------------------------------------------
bool Arvore::EstaNaArvore(int X)
{
    return EstaNaArvore(raiz, X);
}

bool Arvore::EstaNaArvore(NodeArvore* R, int X)
{
    if (R == nullptr) return false;                    // Caso 1: arvore vazia
    else if (X == R->Info) return true;                // Caso 2: achou X
    else if (R->Info > X) return EstaNaArvore(R->Esq, X);   // Caso 3: so pode estar na esquerda
    else return EstaNaArvore(R->Dir, X);               // Caso 4: so pode estar na direita
}

// ------------------------------------------------------------
//  Insere (X entra como no terminal; valores repetidos nao entram)
// ------------------------------------------------------------
bool Arvore::Insere(int X, int nivelJogo)
{
    bool Ok;
    Insere(raiz, X, nivelJogo, Ok);
    if (Ok) quantidade++;
    return Ok;
}

void Arvore::Insere(NodeArvore*& R, int X, int nivelJogo, bool& Ok)
{
    if (R == nullptr)                                  // Caso 1: achou o lugar
    {
        NodeArvore* P = new NodeArvore();
        P->Info = X;
        P->NivelJogo = nivelJogo;
        P->Esq = nullptr;
        P->Dir = nullptr;
        R = P;
        Ok = true;
    }
    else if (X == R->Info) Ok = false;                 // Caso 2: X ja esta na arvore
    else if (R->Info > X) Insere(R->Esq, X, nivelJogo, Ok);   // Caso 3
    else Insere(R->Dir, X, nivelJogo, Ok);             // Caso 4
}

// ------------------------------------------------------------
//  Remove
// ------------------------------------------------------------
bool Arvore::Remove(int X)
{
    bool Ok;
    Remove(raiz, X, Ok);
    if (Ok) quantidade--;
    return Ok;
}

void Arvore::Remove(NodeArvore*& R, int X, bool& Ok)
{
    if (R == nullptr) Ok = false;                      // Caso 1: X nao esta na arvore
    else if (X == R->Info)                             // Caso 2: achou X
    {
        NodeArvore* P = R;
        if (R->Esq == nullptr && R->Dir == nullptr)    // 2a: sem filhos
        {
            R = nullptr;
            delete P;
        }
        else if (R->Esq == nullptr)                    // 2b: so tem o filho direito
        {
            R = R->Dir;
            delete P;
        }
        else if (R->Dir == nullptr)                    // 2b: so tem o filho esquerdo
        {
            R = R->Esq;
            delete P;
        }
        else                                           // 2c: dois filhos
        {
            NodeArvore* M = MaiorNo(R->Esq);           // o maior da subarvore esquerda vem para ca
            R->Info = M->Info;
            R->NivelJogo = M->NivelJogo;
            Remove(R->Esq, M->Info, Ok);               // e sai de onde estava
        }
        Ok = true;
    }
    else if (R->Info > X) Remove(R->Esq, X, Ok);       // Caso 3
    else Remove(R->Dir, X, Ok);                        // Caso 4
}

// ------------------------------------------------------------
//  Destroi: remove todos os nos (Pos-Ordem: os filhos antes do pai)
// ------------------------------------------------------------
void Arvore::Destroi()
{
    Destroi(raiz);
    quantidade = 0;
}

void Arvore::Destroi(NodeArvore*& R)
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
//  Altura, Maior e Menor
// ------------------------------------------------------------
int Arvore::Altura()
{
    return Altura(raiz);
}

int Arvore::Altura(NodeArvore* R)
{
    if (R == nullptr) return 0;
    int altE = Altura(R->Esq);
    int altD = Altura(R->Dir);
    if (altE > altD) return 1 + altE;
    else return 1 + altD;
}

// Pre-condicao: a arvore nao esta vazia
int Arvore::Maior()
{
    return MaiorNo(raiz)->Info;
}

int Arvore::Menor()
{
    return MenorNo(raiz)->Info;
}

// o maior esta no fim do caminho pela direita
NodeArvore* Arvore::MaiorNo(NodeArvore* R)
{
    if (R->Dir == nullptr) return R;
    else return MaiorNo(R->Dir);
}

// o menor esta no fim do caminho pela esquerda
NodeArvore* Arvore::MenorNo(NodeArvore* R)
{
    if (R->Esq == nullptr) return R;
    else return MenorNo(R->Esq);
}

// ------------------------------------------------------------
//  Percursos
// ------------------------------------------------------------

// In-Ordem invertido (Direita, Raiz, Esquerda): do maior para o menor. Devolve quantos copiou.
int Arvore::ListaDecrescente(int pontos[], int niveis[])
{
    int n = 0;
    ListaDecrescente(raiz, pontos, niveis, n);
    return n;
}

void Arvore::ListaDecrescente(NodeArvore* R, int pontos[], int niveis[], int& n)
{
    if (R != nullptr)
    {
        ListaDecrescente(R->Dir, pontos, niveis, n);
        pontos[n] = R->Info;
        niveis[n] = R->NivelJogo;
        n++;
        ListaDecrescente(R->Esq, pontos, niveis, n);
    }
}

// Copia a arvore para um vetor. So serve para desenhar.
int Arvore::ParaDesenho(NoDesenho v[])
{
    int n = 0, coluna = 0;
    ParaDesenho(raiz, 0, -1, v, n, coluna);
    return n;
}

void Arvore::ParaDesenho(NodeArvore* R, int linha, int pai, NoDesenho v[], int& n, int& coluna)
{
    if (R != nullptr)
    {
        int eu = n;                                    // reserva o lugar deste no
        n++;
        v[eu].Info = R->Info;
        v[eu].NivelJogo = R->NivelJogo;
        v[eu].linha = linha;
        v[eu].pai = pai;

        ParaDesenho(R->Esq, linha + 1, eu, v, n, coluna);
        v[eu].coluna = coluna;                         // In-Ordem: a coluna vem depois da esquerda
        coluna++;
        ParaDesenho(R->Dir, linha + 1, eu, v, n, coluna);
    }
}

// ------------------------------------------------------------
//  Arquivo de recordes
// ------------------------------------------------------------

// Salva em Pre-Ordem: ao carregar e inserir na mesma ordem, a arvore volta com a mesma forma
void Arvore::Salvar(const char* arquivo)
{
    FILE* f = fopen(arquivo, "w");
    if (f == nullptr) return;
    SalvaPreOrdem(raiz, f);
    fclose(f);
}

void Arvore::SalvaPreOrdem(NodeArvore* R, FILE* arquivo)
{
    if (R != nullptr)
    {
        fprintf(arquivo, "%d %d\n", R->Info, R->NivelJogo);
        SalvaPreOrdem(R->Esq, arquivo);
        SalvaPreOrdem(R->Dir, arquivo);
    }
}

void Arvore::Carregar(const char* arquivo)
{
    FILE* f = fopen(arquivo, "r");
    if (f == nullptr) return;                          // ainda nao ha recordes
    int pontos, nivelJogo;
    while (fscanf(f, "%d %d", &pontos, &nivelJogo) == 2)
    {
        Insere(pontos, nivelJogo);
    }
    fclose(f);
}

// ------------------------------------------------------------
//  Operacoes usadas no modo Bufe
// ------------------------------------------------------------

// Pre-Ordem (Raiz, Esquerda, Direita). Inserir nessa ordem reconstroi a mesma forma.
int Arvore::PreOrdem(int v[])
{
    int n = 0;
    PreOrdem(raiz, v, n);
    return n;
}

void Arvore::PreOrdem(NodeArvore* R, int v[], int& n)
{
    if (R != nullptr)
    {
        v[n] = R->Info;
        n++;
        PreOrdem(R->Esq, v, n);
        PreOrdem(R->Dir, v, n);
    }
}

// Pai de X: desce como na busca, lembrando de onde veio
int Arvore::Pai(int X)
{
    return Pai(raiz, X, -1);
}

int Arvore::Pai(NodeArvore* R, int X, int paiDeR)
{
    if (R == nullptr) return -1;                            // Caso 1: X nao esta na arvore
    else if (X == R->Info) return paiDeR;                   // Caso 2: achou X; devolve quem estava acima
    else if (R->Info > X) return Pai(R->Esq, X, R->Info);   // Caso 3
    else return Pai(R->Dir, X, R->Info);                    // Caso 4
}

// Esta arvore cabe dentro da outra? Percorre as duas ao mesmo tempo, lado a lado:
// todo no daqui precisa existir na outra, com o mesmo valor e na mesma posicao.
bool Arvore::ContidaEm(Arvore& outra)
{
    return Contida(raiz, outra.raiz);
}

bool Arvore::Contida(NodeArvore* A, NodeArvore* B)
{
    if (A == nullptr) return true;                          // Caso 1: nada a conferir aqui
    else if (B == nullptr) return false;                    // Caso 2: A tem um no onde B nao tem
    else if (A->Info != B->Info) return false;              // Caso 3: valores diferentes no mesmo lugar
    else return Contida(A->Esq, B->Esq) && Contida(A->Dir, B->Dir);   // Caso 4: confere as duas subarvores
}

// Mesma forma: uma esta contida na outra e as duas tem o mesmo numero de nos
bool Arvore::MesmaForma(Arvore& outra)
{
    return quantidade == outra.quantidade && ContidaEm(outra);
}
