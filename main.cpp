// main.cpp - o laco principal do jogo
#include "Jogo.h"
#include "Tela.h"
#include "Musica.h"

int main()
{
    IniciarTela("Pilha de Pratos", TELA_LARGURA, TELA_ALTURA);
    IniciarJogo();
    IniciarMusica();                        // musica de fundo (thread propria)

    while (TelaAberta() && !QuerSair())
    {
        ProcessarEventos();                 // teclado e janela
        float dt = TempoDoQuadro();         // tempo desde o quadro anterior
        AtualizarJogo(dt);                  // regras do jogo

        ComecarQuadro();
        DesenharJogo();                     // desenha tudo
        MostrarQuadro();
    }

    FecharMusica();
    FecharTela();
    return 0;
}
