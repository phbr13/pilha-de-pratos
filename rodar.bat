@echo off
g++ -std=c++14 main.cpp Jogo.cpp Pilha.cpp Arvore.cpp ArvoreAVL.cpp Tela.cpp Musica.cpp -o pilha.exe -lgdiplus -lgdi32 -lwinmm -static && pilha.exe
pause
