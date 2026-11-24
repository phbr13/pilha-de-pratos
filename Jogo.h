// Jogo.h - regras e desenho do jogo
#pragma once

const int TELA_LARGURA = 480;
const int TELA_ALTURA = 26 + 270 + 22;   // barra de cima + area do jogo + barra de baixo

void IniciarJogo();
void AtualizarJogo(float dt);
void DesenharJogo();
bool QuerSair();
