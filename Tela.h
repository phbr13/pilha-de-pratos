
#pragma once

void IniciarTela(const char* titulo, int largura, int altura);
void FecharTela();
bool TelaAberta();
void ProcessarEventos();       // le teclado e janela
float TempoDoQuadro();         // segundos desde o quadro anterior

void ComecarQuadro();          // limpa a tela
void MostrarQuadro();          // mostra o que foi desenhado

// desenho (alfa: 255 = normal, menor = transparente)
void Retangulo(int x, int y, int largura, int altura, unsigned int cor, int alfa = 255);
void Elipse(int centroX, int centroY, int raioX, int raioY, unsigned int cor);
void Linha(int x1, int y1, int x2, int y2, unsigned int cor);
void Texto(const char* texto, int x, int y, int tamanho, unsigned int cor);
void TextoCentro(const char* texto, int centroX, int y, int tamanho, unsigned int cor);
void MoverDesenho(int baixo);  

// imagens (devolve -1 se o arquivo nao existir)
int CarregarImagem(const char* arquivo);
void Imagem(int id, int x, int y);

// teclado
bool Esquerda();               // seta esquerda ou A (segurando)
bool Direita();                // seta direita ou D (segurando)
bool ApertouEnter();           // so vale no quadro em que apertou
bool ApertouEsc();
bool ApertouAjuda();           // tecla H
bool ApertouEspaco();          // barra de espaco (descartar o prato do topo)
bool ApertouRecordes();        // tecla R
bool ApertouBufe();            // tecla B (modo Bufe da Arvore)
bool ApertouMudo();            // tecla M (liga/desliga a musica)
bool ApertouCima();            // seta para cima (ou W)
bool ApertouBaixo();           // seta para baixo (ou S)
bool ApertouVolumeMenos();     // tecla - (diminui o volume)
bool ApertouVolumeMais();      // tecla + ou = (aumenta o volume)
int LetrasDigitadas(char destino[], int maximo);   // texto digitado neste quadro (8 = BACKSPACE); usado no nome do Top 10
bool SalvarQuadro(const char* arquivo);            // salva o quadro atual em PNG (so para o capturas.exe)

// mouse (em pixels da janela, que tem o DOBRO do tamanho do jogo)
int MouseX();
int MouseY();
bool ClicouMouse();            // so vale no quadro em que clicou (botao esquerdo)
void CursorMao(bool mao);      // true = cursor de mao neste quadro (botao clicavel)

// desenho em ALTA RESOLUCAO (pixels da janela). Se o quadro usar qualquer HD...,
// ele inteiro e mostrado em alta resolucao (usado no menu)
void HDFundo(unsigned int cor);
void HDImagem(int id, int x, int y);
void HDRetanguloRedondo(int x, int y, int largura, int altura, int raio,
                        unsigned int corFundo, int alfaFundo, unsigned int corBorda, int espessuraBorda);
void HDTriangulo(int x1, int y1, int x2, int y2, int x3, int y3, unsigned int cor);
void HDTextoCentro(const char* texto, int centroX, int centroY, int tamanho, unsigned int cor);
void HDTexto(const char* texto, int x, int centroY, int tamanho, unsigned int cor);   // alinhado a esquerda
void HDLinha(int x1, int y1, int x2, int y2, unsigned int cor, int espessura);
void HDElipse(int centroX, int centroY, int raioX, int raioY, unsigned int corFundo, unsigned int corBorda, int espessuraBorda);
