// Musica.h - musica suave gerada por codigo (sem arquivos de audio) e efeitos sonoros
// A musica comeca calma e vai ganhando camadas (arpejo, baixo, chimbal) e andamento
// conforme a "intensidade" sobe de 0 a 1.
#pragma once

enum Efeito { SFX_PEGOU, SFX_ERRO, SFX_ENTREGA, SFX_NIVEL, SFX_DESCARTE, SFX_FIM };

void IniciarMusica();
void FecharMusica();

void MusicaIntensidade(float intensidade);   // 0 = calma total, 1 = a mais intensa (muda aos poucos)
void MusicaVolume(float volume);             // 0 a 1 (muda aos poucos; usado para abaixar na tela de fim)
void MusicaVolumeMestre(float volume);       // 0 a 1: volume geral (musica e efeitos), controlado pelo jogador
void MusicaAlternarMudo();                   // tecla M
bool MusicaMudo();

void TocarEfeito(Efeito e, int nota = 0);    // nota: so no SFX_PEGOU (sobe a escala a cada prato)
