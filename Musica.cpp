// Musica.cpp - sintetizador da musica de fundo e dos efeitos sonoros (so aqui tem audio do Windows)
//
// A musica e gerada por codigo, amostra por amostra, numa thread propria (por isso nao falha
// quando a janela e arrastada). Progressao animada em Do maior: C - G - Am - F, com:
//   - sempre: bumbo em todo tempo, caixa nos tempos 2 e 4, chimbal, baixo pulsante, pad e melodia
//   - arpejo em semicolcheias (intensidade > 0.15)   - chimbal 16 + virada de caixa + prato (> 0.30)
//   - melodia dobrada na oitava + bumbo extra (> 0.50)  - brilho agudo e caixa mais forte (> 0.75)
// O andamento sobe de 112 para 142 BPM, e os instrumentos "pulsam" a cada batida do bumbo.
#include "Musica.h"
#include <windows.h>
#include <mmsystem.h>
#include <math.h>

static const int TAXA = 44100;          // amostras por segundo
static const int QUADROS = 2048;        // amostras por bloco de audio (~46 ms)
static const int NBUF = 6;              // blocos em fila
static const double DOISPI = 6.283185307179586;

// ----- controle (a thread principal escreve, a thread de audio le) -----
static volatile float alvoIntensidade = 0.0f;
static volatile float alvoVolume = 0.8f;
static volatile float alvoMestre = 1.0f;     // volume geral escolhido pelo jogador (teclas - e +)
static volatile bool mudo = false;
static volatile bool parar = false;

static HWAVEOUT saida = NULL;
static HANDLE thread = NULL;
static WAVEHDR cab[NBUF];
static short dados[NBUF][QUADROS * 2];  // estereo
static CRITICAL_SECTION trava;
static bool travaCriada = false;

// ----- efeitos sonoros -----
struct Voz
{
    bool ativa;
    int tipo;          // 0 sino, 1 baque, 2 moeda, 3 sopro
    float f;           // frequencia em Hz
    float fase;
    float idade;       // negativa = ainda esperando para comecar
    float dur;
    float vol;
};
static const int MAX_VOZES = 16;
static Voz vozes[MAX_VOZES];            // usadas so pela thread de audio
static Voz pendentes[MAX_VOZES];        // pedidos da thread principal (protegidos pela trava)
static int quantasPendentes = 0;

// ----- estado do sintetizador (so a thread de audio mexe) -----
static double batida = 0;               // posicao na musica, em tempos
static double tempoAbs = 0;             // segundos desde o inicio
static float intens = 0, volume = 0.8f, mestre = 1.0f;
static float lpL = 0, lpR = 0;
static unsigned int semente = 22222;
static float ruidoAnt = 0;
static const int ATRASO_MAX = 17640;
static float atrasoL[ATRASO_MAX], atrasoR[ATRASO_MAX];
static int posL = 0, posR = 0;
static float revL = 0, revR = 0;

// ----- notas (MIDI) -----
static double freq[128];
static const int PAD[4][4] =            // C      G      Am     F   (Do - Sol - Lam - Fa)
{
    { 52, 55, 60, 64 },
    { 50, 55, 59, 62 },
    { 52, 57, 60, 64 },
    { 53, 57, 60, 65 }
};
static const int BAIXO[4] = { 36, 43, 45, 41 };                        // C2 G2 A2 F2
static const int PADRAO_BAIXO[8] = { 0, 0, 12, 0, 0, 12, 7, 12 };      // baixo pulsante em colcheias
static const int MELODIA[4][8] =                                       // melodia: 1 compasso por acorde, -1 = pausa
{
    { 76, -1, 79, 76, 72, -1, 74, 76 },
    { 74, -1, 79, 74, 71, -1, 74, 79 },
    { 72, -1, 76, 72, 69, -1, 72, 76 },
    { 77, -1, 81, 77, 72, -1, 74, 77 }
};
static const int ARPEJO16[16] = { 0, 1, 2, 3, 2, 1, 2, 3, 0, 1, 2, 3, 2, 1, 3, 2 };

static float Ruido()
{
    semente ^= semente << 13;
    semente ^= semente >> 17;
    semente ^= semente << 5;
    return (float)(semente & 0xFFFF) / 32768.0f - 1.0f;
}

static float SuaveDegrau(float a, float b, float x)
{
    float t = (x - a) / (b - a);
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return t * t * (3 - 2 * t);
}

static float Ataque(float idade, float tempo)
{
    float a = idade / tempo;
    return a > 1 ? 1.0f : a;
}

// um tom de pluck/sino: nasce em fase zero e decai
static float Sino(double f, float idade, float decai)
{
    float env = Ataque(idade, 0.004f) * expf(-idade * decai);
    float s = (float)sin(DOISPI * f * idade) + 0.28f * (float)sin(DOISPI * f * 2.0 * idade);
    s += 0.18f * (float)sin(DOISPI * f * 2.76 * idade) * expf(-idade * 9.0f);
    return s * env;
}

// um pluck "de sintetizador" (quase serra): mais brilho e corpo que o sino, bom para melodia e arpejo
static float Pluck(double f, float idade, float decai)
{
    float env = Ataque(idade, 0.003f) * expf(-idade * decai);
    double p = DOISPI * f * idade;
    float s = (float)sin(p) + 0.45f * (float)sin(2.0 * p) + 0.25f * (float)sin(3.0 * p) + 0.12f * (float)sin(4.0 * p);
    return s * env;
}

static void Gera(short* saidaBuf, int n)
{
    // pega os efeitos pedidos desde o ultimo bloco
    EnterCriticalSection(&trava);
    for (int p = 0; p < quantasPendentes; p++)
    {
        for (int v = 0; v < MAX_VOZES; v++)
        {
            if (!vozes[v].ativa)
            {
                vozes[v] = pendentes[p];
                break;
            }
        }
    }
    quantasPendentes = 0;
    LeaveCriticalSection(&trava);

    for (int i = 0; i < n; i++)
    {
        // parametros mudam devagar (sem estalos)
        intens += (alvoIntensidade - intens) * 1.5e-5f;
        volume += (alvoVolume - volume) * 5e-5f;
        mestre += (alvoMestre - mestre) * 4e-4f;

        float bpm = 112.0f + 30.0f * intens;             // 112 BPM no menu e no nivel 1, ate 142 BPM
        batida += (double)bpm / 60.0 / TAXA;
        tempoAbs += 1.0 / TAXA;
        double seg = 60.0 / bpm;                         // duracao de um tempo, em segundos

        float g1 = SuaveDegrau(0.15f, 0.35f, intens);    // arpejo em semicolcheias
        float g2 = SuaveDegrau(0.30f, 0.55f, intens);    // chimbal em semicolcheias, virada de caixa, prato
        float g3 = SuaveDegrau(0.50f, 0.75f, intens);    // melodia dobrada na oitava, bumbo extra
        float g4 = SuaveDegrau(0.75f, 0.95f, intens);    // brilho agudo e caixa mais forte

        // posicao no compasso
        int tempoInt = (int)batida;
        float fb = (float)(batida - tempoInt);           // fracao do tempo atual (0 a 1)
        float tKick = fb * (float)seg;                   // segundos desde o inicio deste tempo
        int compasso = (int)(batida / 4.0);
        float tb = (float)(batida - compasso * 4.0);
        int acorde = compasso % 4;
        int anterior = (acorde + 3) % 4;

        // "pump": tudo que e suave abaixa um pouco a cada batida do bumbo
        float pump = 1.0f - 0.45f * expf(-tKick * 9.0f);

        float L = 0, R = 0;

        // ---------- PAD: acorde que troca a cada compasso, com transicao rapida ----------
        float gc = tb / 0.6f;
        if (gc > 1) gc = 1;
        gc = gc * gc * (3 - 2 * gc);
        float gp = 1 - gc;
        float pl = 0, pr = 0;
        for (int k = 0; k < 4; k++)
        {
            double fa = freq[PAD[acorde][k]];
            pl += gc * ((float)sin(DOISPI * fa * 0.9985 * tempoAbs) + 0.2f * (float)sin(DOISPI * fa * 1.997 * tempoAbs));
            pr += gc * ((float)sin(DOISPI * fa * 1.0015 * tempoAbs) + 0.2f * (float)sin(DOISPI * fa * 2.003 * tempoAbs));
            if (gp > 0.002f)
            {
                double fb2 = freq[PAD[anterior][k]];
                pl += gp * ((float)sin(DOISPI * fb2 * 0.9985 * tempoAbs) + 0.2f * (float)sin(DOISPI * fb2 * 1.997 * tempoAbs));
                pr += gp * ((float)sin(DOISPI * fb2 * 1.0015 * tempoAbs) + 0.2f * (float)sin(DOISPI * fb2 * 2.003 * tempoAbs));
            }
        }
        L += pl * 0.040f * pump;
        R += pr * 0.040f * pump;

        // ---------- MELODIA: pluck em colcheias (varia na segunda volta de 4 compassos) ----------
        int passo8 = (int)(batida / 0.5);
        for (int k = 0; k < 2; k++)
        {
            int j = passo8 - k;
            if (j < 0) continue;
            int barra = j / 8;
            int nota = MELODIA[barra % 4][j % 8];
            if (nota < 0) continue;
            if (((barra / 4) % 2) == 1 && (j % 8) >= 4) nota += 12;      // 2a volta: o fim do compasso sobe uma oitava
            while (nota > 88) nota -= 12;
            float idade = (float)((batida - j * 0.5) * seg);
            float s = Pluck(freq[nota], idade, 6.0f) * 0.085f;
            if (g3 > 0.001f) s += Pluck(freq[nota + 12], idade, 8.0f) * 0.035f * g3;
            float pan = (j % 2) ? 0.62f : 0.38f;
            L += s * (1 - pan) * 1.4f;
            R += s * pan * 1.4f;
        }

        // ---------- ARPEJO (semicolcheias) ----------
        if (g1 > 0.001f)
        {
            int passo = (int)(batida / 0.25);
            for (int k = 0; k < 3; k++)
            {
                int j = passo - k;
                if (j < 0) continue;
                double inicio = j * 0.25;
                float idade = (float)((batida - inicio) * seg);
                int a = ((int)(inicio / 4.0)) % 4;
                int nota = ARPEJO16[j % 16];
                float s = Pluck(freq[PAD[a][nota] + 12], idade, 10.0f) * 0.040f * g1 * pump;
                float pan = (j % 2) ? 0.75f : 0.25f;
                L += s * (1 - pan) * 1.4f;
                R += s * pan * 1.4f;
            }
        }

        // ---------- BRILHO (notas bem agudas e curtas) ----------
        if (g4 > 0.001f)
        {
            int passo = (int)(batida / 0.25);
            for (int k = 0; k < 2; k++)
            {
                int j = passo - k;
                if (j < 0) continue;
                double inicio = j * 0.25;
                float idade = (float)((batida - inicio) * seg);
                int a = ((int)(inicio / 4.0)) % 4;
                int nota = ARPEJO16[(j * 3) % 16];
                float s = Sino(freq[PAD[a][nota] + 24], idade, 13.0f) * 0.030f * g4;
                float pan = (j % 2) ? 0.2f : 0.8f;
                L += s * (1 - pan) * 1.4f;
                R += s * pan * 1.4f;
            }
        }

        // ---------- BAIXO pulsante (colcheias), abaixa quando o bumbo bate ----------
        {
            float duckBaixo = 1.0f - 0.55f * expf(-tKick * 14.0f);
            for (int k = 0; k < 2; k++)
            {
                int j = passo8 - k;
                if (j < 0) continue;
                int barra = j / 8;
                int nota = BAIXO[barra % 4] + PADRAO_BAIXO[j % 8];
                double fbx = freq[nota];
                float idade = (float)((batida - j * 0.5) * seg);
                float env = Ataque(idade, 0.005f) * expf(-idade * 7.0f);
                float s = ((float)sin(DOISPI * fbx * idade) + 0.5f * (float)sin(DOISPI * fbx * 2.0 * idade)
                           + 0.2f * (float)sin(DOISPI * fbx * 3.0 * idade)) * env;
                s *= 0.12f * ((j % 2) ? 0.8f : 1.0f) * duckBaixo;
                L += s;
                R += s;
            }
        }

        // ---------- filtro dos instrumentos (mais aberto quando intenso) ----------
        L *= volume * 0.9f;
        R *= volume * 0.9f;
        float a = 0.55f + 0.40f * intens;
        lpL += a * (L - lpL);
        lpR += a * (R - lpR);
        L = lpL;
        R = lpR;

        // ---------- BATERIA (vai direto para a saida, sem filtro nem eco) ----------
        float ruido = Ruido();
        float agudo = ruido - ruidoAnt;                  // so as frequencias altas
        ruidoAnt = ruido;
        float dL = 0, dR = 0;

        // bumbo em todo tempo (o "pulso" da musica)
        {
            float t = tKick;
            double fase = DOISPI * (48.0 * t + (120.0 / 45.0) * (1.0 - exp(-45.0 * t)));
            float s = (float)sin(fase) * Ataque(t, 0.002f) * expf(-t * 7.0f) * 0.55f;
            dL += s;
            dR += s;
            if (g3 > 0.001f && (tempoInt % 4) == 2 && fb >= 0.5f)       // bumbo extra no "e" do tempo 3
            {
                float t2 = (fb - 0.5f) * (float)seg;
                double fase2 = DOISPI * (48.0 * t2 + (120.0 / 45.0) * (1.0 - exp(-45.0 * t2)));
                float s2 = (float)sin(fase2) * Ataque(t2, 0.002f) * expf(-t2 * 7.0f) * 0.42f * g3;
                dL += s2;
                dR += s2;
            }
        }

        // caixa nos tempos 2 e 4; no ultimo tempo de cada 4 compassos vira uma virada em semicolcheias
        {
            float forca = 0.60f + 0.25f * g2 + 0.15f * g4;
            bool virada = (g2 > 0.2f) && (acorde == 3) && (tb >= 3.0f);
            if (virada)
            {
                float x = fb * 4.0f;
                int q = (int)x;
                float t = (x - q) * 0.25f * (float)seg;
                float vol = 0.45f + 0.18f * q;
                float s = (ruido * 0.7f + agudo * 0.3f) * expf(-t * 22.0f) * 0.26f * vol;
                s += sinf((float)(DOISPI * 190.0 * t)) * expf(-t * 30.0f) * 0.16f * vol;
                dL += s * 0.9f;
                dR += s * 1.1f;
            }
            else if ((tempoInt % 2) == 1)
            {
                float t = tKick;
                float s = (ruido * 0.7f + agudo * 0.3f) * expf(-t * 20.0f) * 0.26f * forca;
                s += sinf((float)(DOISPI * 190.0 * t)) * expf(-t * 28.0f) * 0.18f * forca;
                dL += s * 0.9f;
                dR += s * 1.1f;
            }
        }

        // chimbal: colcheias (contratempo mais forte) e, com mais intensidade, semicolcheias
        {
            float pos8 = (float)(batida * 2.0);
            int n8 = (int)pos8;
            float t = (pos8 - n8) * 0.5f * (float)seg;
            bool contra = (n8 % 2) == 1;
            float s = agudo * expf(-t * (contra ? 30.0f : 55.0f)) * (contra ? 0.085f : 0.035f);
            if (g2 > 0.001f)
            {
                float pos16 = (float)(batida * 4.0);
                int n16 = (int)pos16;
                if ((n16 % 2) == 1)
                {
                    float t16 = (pos16 - n16) * 0.25f * (float)seg;
                    s += agudo * expf(-t16 * 60.0f) * 0.035f * g2;
                }
            }
            dL += s * 0.8f;
            dR += s * 1.2f;
        }

        // prato no primeiro tempo de cada 8 compassos (so quando esta intenso)
        if (g3 > 0.001f)
        {
            float idade = (float)((batida - (compasso - (compasso % 8)) * 4.0) * seg);
            if (idade < 3.0f)
            {
                float s = agudo * expf(-idade * 2.2f) * 0.07f * g3;
                dL += s * 1.1f;
                dR += s * 0.9f;
            }
        }

        // ---------- efeitos sonoros ----------
        for (int v = 0; v < MAX_VOZES; v++)
        {
            Voz& z = vozes[v];
            if (!z.ativa) continue;
            z.idade += 1.0f / TAXA;
            if (z.idade < 0) continue;
            if (z.idade > z.dur)
            {
                z.ativa = false;
                continue;
            }
            float t = z.idade;
            float s = 0;
            if (z.tipo == 0)                             // sino
            {
                s = Sino(z.f, t, 8.0f);
            }
            else if (z.tipo == 1)                        // baque grave que desce
            {
                float f = z.f * (1.0f - 0.45f * (t > 0.25f ? 1.0f : t / 0.25f));
                z.fase += (float)(DOISPI * f / TAXA);
                s = (sinf(z.fase) + 0.4f * sinf(2 * z.fase)) * Ataque(t, 0.004f) * expf(-t * 6.5f);
            }
            else if (z.tipo == 2)                        // moedinha: duas notas rapidas
            {
                float f = (t < 0.06f) ? z.f : z.f * 1.3348f;
                z.fase += (float)(DOISPI * f / TAXA);
                s = (sinf(z.fase) + 0.3f * sinf(3 * z.fase)) * Ataque(t, 0.003f) * expf(-t * 9.0f);
            }
            else                                         // sopro (prato descartado)
            {
                float x = t / z.dur;
                s = agudo * sinf(3.14159f * x) * 0.7f;
            }
            s *= z.vol * 1.5f;
            L += s;
            R += s;
        }

        // ---------- eco suave ----------
        float wl = atrasoL[posL];
        float wr = atrasoR[posR];
        revL += 0.4f * (wl - revL);
        revR += 0.4f * (wr - revR);
        atrasoL[posL] = L + revL * 0.45f;
        atrasoR[posR] = R + revR * 0.45f;
        L += revL * 0.30f;
        R += revR * 0.30f;
        if (++posL >= 12800) posL = 0;
        if (++posR >= 16300) posR = 0;

        // ---------- saida ----------
        L += dL * volume * 0.9f;
        R += dR * volume * 0.9f;
        float m = mudo ? 0.0f : 1.0f;
        L = tanhf(L) * m * mestre;
        R = tanhf(R) * m * mestre;
        saidaBuf[i * 2] = (short)(L * 30000.0f);
        saidaBuf[i * 2 + 1] = (short)(R * 30000.0f);
    }
}

static DWORD WINAPI LacoDeAudio(LPVOID)
{
    for (int i = 0; i < NBUF; i++)
    {
        Gera(dados[i], QUADROS);
        waveOutWrite(saida, &cab[i], sizeof(WAVEHDR));
    }
    while (!parar)
    {
        for (int i = 0; i < NBUF; i++)
        {
            if (cab[i].dwFlags & WHDR_DONE)
            {
                Gera(dados[i], QUADROS);
                waveOutWrite(saida, &cab[i], sizeof(WAVEHDR));
            }
        }
        Sleep(6);
    }
    return 0;
}

void IniciarMusica()
{
    for (int m = 0; m < 128; m++) freq[m] = 440.0 * pow(2.0, (m - 69) / 12.0);
    InitializeCriticalSection(&trava);
    travaCriada = true;

    WAVEFORMATEX fmt;
    ZeroMemory(&fmt, sizeof(fmt));
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 2;
    fmt.nSamplesPerSec = TAXA;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 4;
    fmt.nAvgBytesPerSec = TAXA * 4;
    if (waveOutOpen(&saida, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
    {
        saida = NULL;                                    // sem placa de som: o jogo roda mudo
        return;
    }
    for (int i = 0; i < NBUF; i++)
    {
        ZeroMemory(&cab[i], sizeof(WAVEHDR));
        cab[i].lpData = (LPSTR)dados[i];
        cab[i].dwBufferLength = QUADROS * 4;
        waveOutPrepareHeader(saida, &cab[i], sizeof(WAVEHDR));
    }
    thread = CreateThread(NULL, 0, LacoDeAudio, NULL, 0, NULL);
    if (thread != NULL) SetThreadPriority(thread, THREAD_PRIORITY_ABOVE_NORMAL);
}

void FecharMusica()
{
    parar = true;
    if (thread != NULL)
    {
        WaitForSingleObject(thread, 1000);
        CloseHandle(thread);
        thread = NULL;
    }
    if (saida != NULL)
    {
        waveOutReset(saida);
        for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(saida, &cab[i], sizeof(WAVEHDR));
        waveOutClose(saida);
        saida = NULL;
    }
    if (travaCriada)
    {
        DeleteCriticalSection(&trava);
        travaCriada = false;
    }
}

void MusicaIntensidade(float intensidade)
{
    if (intensidade < 0) intensidade = 0;
    if (intensidade > 1) intensidade = 1;
    alvoIntensidade = intensidade;
}

void MusicaVolume(float v)
{
    if (v < 0) v = 0;
    if (v > 1) v = 1;
    alvoVolume = v;
}

void MusicaVolumeMestre(float v)
{
    if (v < 0) v = 0;
    if (v > 1) v = 1;
    alvoMestre = v;
}

void MusicaAlternarMudo()
{
    mudo = !mudo;
}

bool MusicaMudo()
{
    return mudo;
}

// ------------------------------------------------------------
//  Efeitos
// ------------------------------------------------------------
static void Pedir(int tipo, int midi, float atraso, float dur, float vol)
{
    if (saida == NULL || !travaCriada) return;
    EnterCriticalSection(&trava);
    if (quantasPendentes < MAX_VOZES)
    {
        Voz& v = pendentes[quantasPendentes++];
        v.ativa = true;
        v.tipo = tipo;
        v.f = (float)(440.0 * pow(2.0, (midi - 69) / 12.0));
        v.fase = 0;
        v.idade = -atraso;
        v.dur = dur;
        v.vol = vol;
    }
    LeaveCriticalSection(&trava);
}

void TocarEfeito(Efeito e, int nota)
{
    static const int ESCALA[8] = { 72, 74, 76, 79, 81, 84, 86, 88 };   // pentatonica: sempre soa bem
    if (e == SFX_PEGOU)
    {
        int i = nota - 1;
        if (i < 0) i = 0;
        if (i > 7) i = 7;
        Pedir(0, ESCALA[i], 0, 0.6f, 0.17f);
    }
    else if (e == SFX_ERRO)
    {
        Pedir(1, 50, 0, 0.5f, 0.5f);
    }
    else if (e == SFX_ENTREGA)
    {
        Pedir(2, 84, 0, 0.4f, 0.13f);
    }
    else if (e == SFX_NIVEL)
    {
        Pedir(0, 72, 0.00f, 0.9f, 0.16f);
        Pedir(0, 76, 0.11f, 0.9f, 0.16f);
        Pedir(0, 79, 0.22f, 0.9f, 0.16f);
        Pedir(0, 84, 0.33f, 1.2f, 0.18f);
    }
    else if (e == SFX_DESCARTE)
    {
        Pedir(3, 0, 0, 0.22f, 0.5f);
    }
    else if (e == SFX_FIM)
    {
        Pedir(0, 79, 0.00f, 1.2f, 0.15f);
        Pedir(0, 76, 0.28f, 1.2f, 0.15f);
        Pedir(0, 72, 0.56f, 1.2f, 0.15f);
        Pedir(0, 67, 0.84f, 1.8f, 0.17f);
    }
}
