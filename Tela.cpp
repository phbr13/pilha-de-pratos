
#include "Tela.h"
#include <algorithm>
using std::min;      // o gdiplus.h do MinGW precisa disso
using std::max;
#include <windows.h>
#include <gdiplus.h>
using namespace Gdiplus;

static HWND janela = NULL;
static bool aberta = false;
static ULONG_PTR tokenGdi;
static int larguraJogo = 0, alturaJogo = 0;
static int deslocY = 0;
static ULONGLONG ultimoTempo = 0;

static Bitmap* quadro = NULL;        // onde o jogo e desenhado (tamanho pequeno)
static Graphics* g = NULL;
static FontFamily* familia = NULL;
static Bitmap* quadroHD = NULL;      // o mesmo quadro, mas no tamanho real da janela (menu em alta qualidade)
static Graphics* gHD = NULL;
static bool usouHD = false;
static Bitmap* imagens[10];
static int quantasImagens = 0;

static bool teclas[256];
static bool apertouEnter = false, apertouEsc = false, apertouAjuda = false, apertouEspaco = false;
static bool apertouRecordes = false, apertouBufe = false, apertouMudo = false;
static bool apertouCima = false, apertouBaixo = false;
static bool apertouVolMenos = false, apertouVolMais = false;
static int mouseX = -1, mouseY = -1;
static bool clicouMouse = false, cursorMao = false;
static char digitadas[32];           // letras digitadas desde o ultimo quadro (para escrever o nome no Top 10)
static int quantasDigitadas = 0;

// converte texto normal para o texto largo que o GDI+ pede
static void ParaWide(const char* origem, wchar_t* destino, int maximo)
{
    int i = 0;
    while (origem[i] != 0 && i < maximo - 1)
    {
        destino[i] = (wchar_t)(unsigned char)origem[i];
        i++;
    }
    destino[i] = 0;
}

static Color PegaCor(unsigned int cor, int alfa)
{
    return Color((BYTE)alfa, (BYTE)((cor >> 16) & 255), (BYTE)((cor >> 8) & 255), (BYTE)(cor & 255));
}

static LRESULT CALLBACK TrataJanela(HWND h, UINT mensagem, WPARAM wParam, LPARAM lParam)
{
    if (mensagem == WM_DESTROY)
    {
        aberta = false;
        PostQuitMessage(0);
        return 0;
    }
    if (mensagem == WM_KEYDOWN)
    {
        bool repetiu = (lParam & 0x40000000) != 0;
        if (wParam < 256) teclas[wParam] = true;
        if (!repetiu && wParam == VK_RETURN) apertouEnter = true;
        if (!repetiu && wParam == VK_ESCAPE) apertouEsc = true;
        if (!repetiu && wParam == 'H') apertouAjuda = true;
        if (!repetiu && wParam == VK_SPACE) apertouEspaco = true;
        if (!repetiu && wParam == 'R') apertouRecordes = true;
        if (!repetiu && wParam == 'B') apertouBufe = true;
        if (!repetiu && wParam == 'M') apertouMudo = true;
        if (!repetiu && (wParam == VK_UP || wParam == 'W')) apertouCima = true;
        if (!repetiu && (wParam == VK_DOWN || wParam == 'S')) apertouBaixo = true;
        if (wParam == VK_OEM_MINUS || wParam == VK_SUBTRACT) apertouVolMenos = true;     // tecla - (aceita segurar)
        if (wParam == VK_OEM_PLUS || wParam == VK_ADD) apertouVolMais = true;            // tecla + ou =
        return 0;
    }
    if (mensagem == WM_CHAR)
    {
        unsigned int c = (unsigned int)wParam;
        bool repetiu = (lParam & 0x40000000) != 0;    // tecla segurada: so o BACKSPACE repete
        if (repetiu && c != 8) return 0;
        if ((c == 8 || (c >= 32 && c < 256)) && quantasDigitadas < 31) digitadas[quantasDigitadas++] = (char)c;
        return 0;
    }
    if (mensagem == WM_MOUSEMOVE)
    {
        mouseX = (int)(short)LOWORD(lParam);
        mouseY = (int)(short)HIWORD(lParam);
        return 0;
    }
    if (mensagem == WM_LBUTTONDOWN)
    {
        mouseX = (int)(short)LOWORD(lParam);
        mouseY = (int)(short)HIWORD(lParam);
        clicouMouse = true;
        return 0;
    }
    if (mensagem == WM_SETCURSOR && LOWORD(lParam) == HTCLIENT)
    {
        SetCursor(LoadCursor(NULL, cursorMao ? IDC_HAND : IDC_ARROW));
        return TRUE;
    }
    if (mensagem == WM_KEYUP)
    {
        if (wParam < 256) teclas[wParam] = false;
        return 0;
    }
    if (mensagem == WM_ERASEBKGND)
    {
        return 1;
    }
    return DefWindowProcW(h, mensagem, wParam, lParam);
}

void IniciarTela(const char* titulo, int largura, int altura)
{
    SetProcessDPIAware();
    GdiplusStartupInput entrada;
    GdiplusStartup(&tokenGdi, &entrada, NULL);

    larguraJogo = largura;
    alturaJogo = altura;

    
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSEXW classe;
    ZeroMemory(&classe, sizeof(classe));
    classe.cbSize = sizeof(classe);
    classe.lpfnWndProc = TrataJanela;
    classe.hInstance = inst;
    classe.hCursor = LoadCursor(NULL, IDC_ARROW);
    classe.lpszClassName = L"JanelaDoJogo";
    RegisterClassExW(&classe);

    DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT area;
    area.left = 0;
    area.top = 0;
    area.right = largura * 2;
    area.bottom = altura * 2;
    AdjustWindowRect(&area, estilo, FALSE);

    wchar_t tituloWide[100];
    ParaWide(titulo, tituloWide, 100);
    janela = CreateWindowExW(0, L"JanelaDoJogo", tituloWide, estilo | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
        area.right - area.left, area.bottom - area.top, NULL, NULL, inst, NULL);
    aberta = true;

    quadro = new Bitmap(largura, altura, PixelFormat32bppPARGB);
    g = new Graphics(quadro);
    g->SetSmoothingMode(SmoothingModeNone);
    g->SetPixelOffsetMode(PixelOffsetModeHalf);
    g->SetInterpolationMode(InterpolationModeNearestNeighbor);
    g->SetTextRenderingHint(TextRenderingHintSingleBitPerPixelGridFit);

    quadroHD = new Bitmap(largura * 2, altura * 2, PixelFormat32bppPARGB);
    gHD = new Graphics(quadroHD);
    gHD->SetSmoothingMode(SmoothingModeAntiAlias);
    gHD->SetPixelOffsetMode(PixelOffsetModeHalf);
    gHD->SetInterpolationMode(InterpolationModeNearestNeighbor);   // as imagens HD entram 1 para 1
    gHD->SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    familia = new FontFamily(L"Consolas");
    if (familia->GetLastStatus() != Ok)
    {
        delete familia;
        familia = new FontFamily(L"Courier New");
    }
    ultimoTempo = GetTickCount64();
}

void FecharTela()
{
    delete gHD;
    delete quadroHD;
    delete g;
    delete quadro;
    delete familia;
    for (int i = 0; i < quantasImagens; i++) delete imagens[i];
    GdiplusShutdown(tokenGdi);
}

bool TelaAberta()
{
    return aberta;
}

void ProcessarEventos()
{
    MSG m;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE))
    {
        if (m.message == WM_QUIT) aberta = false;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}

float TempoDoQuadro()
{
    ULONGLONG agora = GetTickCount64();
    float dt = (agora - ultimoTempo) / 1000.0f;
    ultimoTempo = agora;
    if (dt > 0.05f) dt = 0.05f;
    return dt;
}

void ComecarQuadro()
{
    g->Clear(Color(255, 23, 16, 31));
    deslocY = 0;
    usouHD = false;
    cursorMao = false;
}

void MostrarQuadro()
{
    HDC hdc = GetDC(janela);
    {
        Graphics tela(hdc);
        tela.SetInterpolationMode(InterpolationModeNearestNeighbor);
        tela.SetPixelOffsetMode(PixelOffsetModeHalf);
        if (usouHD)
            tela.DrawImage(quadroHD, Rect(0, 0, larguraJogo * 2, alturaJogo * 2), 0, 0, larguraJogo * 2, alturaJogo * 2, UnitPixel);
        else
            tela.DrawImage(quadro, Rect(0, 0, larguraJogo * 2, alturaJogo * 2), 0, 0, larguraJogo, alturaJogo, UnitPixel);
    }
    ReleaseDC(janela, hdc);

    apertouEnter = false;
    apertouEsc = false;
    apertouAjuda = false;
    apertouEspaco = false;
    apertouRecordes = false;
    apertouBufe = false;
    apertouMudo = false;
    apertouCima = false;
    apertouBaixo = false;
    apertouVolMenos = false;
    apertouVolMais = false;
    clicouMouse = false;
    quantasDigitadas = 0;
    Sleep(8);
}

void Retangulo(int x, int y, int largura, int altura, unsigned int cor, int alfa)
{
    SolidBrush pincel(PegaCor(cor, alfa));
    g->FillRectangle(&pincel, x, y + deslocY, largura, altura);
}

void Elipse(int centroX, int centroY, int raioX, int raioY, unsigned int cor)
{
    SolidBrush pincel(PegaCor(cor, 255));
    g->FillEllipse(&pincel, centroX - raioX, centroY - raioY + deslocY, raioX * 2, raioY * 2);
}

void Texto(const char* texto, int x, int y, int tamanho, unsigned int cor)
{
    wchar_t wide[200];
    ParaWide(texto, wide, 200);
    Font fonte(familia, (REAL)tamanho, FontStyleBold, UnitPixel);
    SolidBrush pincel(PegaCor(cor, 255));
    g->DrawString(wide, -1, &fonte, PointF((REAL)x, (REAL)(y + deslocY)), &pincel);
}

void TextoCentro(const char* texto, int centroX, int y, int tamanho, unsigned int cor)
{
    wchar_t wide[200];
    ParaWide(texto, wide, 200);
    Font fonte(familia, (REAL)tamanho, FontStyleBold, UnitPixel);
    SolidBrush pincel(PegaCor(cor, 255));
    StringFormat formato;
    formato.SetAlignment(StringAlignmentCenter);
    RectF caixa((REAL)(centroX - 300), (REAL)(y + deslocY), 600.0f, (REAL)(tamanho + 8));
    g->DrawString(wide, -1, &fonte, caixa, &formato, &pincel);
}

void Linha(int x1, int y1, int x2, int y2, unsigned int cor)
{
    Pen caneta(PegaCor(cor, 255), 1.0f);
    g->DrawLine(&caneta, x1, y1 + deslocY, x2, y2 + deslocY);
}

void MoverDesenho(int baixo)
{
    deslocY = baixo;
}

int CarregarImagem(const char* arquivo)
{
    wchar_t caminho[200];
    ParaWide(arquivo, caminho, 200);
    Bitmap* b = Bitmap::FromFile(caminho);
    if (b == NULL || b->GetLastStatus() != Ok)
    {
        delete b;
        return -1;
    }
    if (quantasImagens >= 10)
    {
        delete b;
        return -1;
    }
    imagens[quantasImagens] = b;
    quantasImagens++;
    return quantasImagens - 1;
}

void Imagem(int id, int x, int y)
{
    if (id < 0) return;
    g->DrawImage(imagens[id], x, y + deslocY, (INT)imagens[id]->GetWidth(), (INT)imagens[id]->GetHeight());
}

bool Esquerda()
{
    return teclas[VK_LEFT] || teclas['A'];
}

bool Direita()
{
    return teclas[VK_RIGHT] || teclas['D'];
}

bool ApertouEnter()
{
    return apertouEnter;
}

bool ApertouEsc()
{
    return apertouEsc;
}

bool ApertouAjuda()
{
    return apertouAjuda;
}

bool ApertouEspaco()
{
    return apertouEspaco;
}

bool ApertouRecordes()
{
    return apertouRecordes;
}

bool ApertouBufe()
{
    return apertouBufe;
}

bool ApertouMudo()
{
    return apertouMudo;
}

bool ApertouCima()
{
    return apertouCima;
}

bool ApertouBaixo()
{
    return apertouBaixo;
}

bool ApertouVolumeMenos()
{
    return apertouVolMenos;
}

bool ApertouVolumeMais()
{
    return apertouVolMais;
}

int MouseX()
{
    return mouseX;
}

int MouseY()
{
    return mouseY;
}

bool ClicouMouse()
{
    return clicouMouse;
}

void CursorMao(bool mao)
{
    cursorMao = mao;
}

// ------------------------------------------------------------
//  Desenho em alta resolucao (pixels da janela)
// ------------------------------------------------------------
void HDFundo(unsigned int cor)
{
    usouHD = true;
    gHD->Clear(PegaCor(cor, 255));
}

void HDImagem(int id, int x, int y)
{
    if (id < 0) return;
    usouHD = true;
    gHD->DrawImage(imagens[id], x, y, (INT)imagens[id]->GetWidth(), (INT)imagens[id]->GetHeight());
}

static void CaminhoRedondo(GraphicsPath& caminho, int x, int y, int largura, int altura, int raio)
{
    int d = raio * 2;
    caminho.AddArc(x, y, d, d, 180.0f, 90.0f);
    caminho.AddArc(x + largura - d, y, d, d, 270.0f, 90.0f);
    caminho.AddArc(x + largura - d, y + altura - d, d, d, 0.0f, 90.0f);
    caminho.AddArc(x, y + altura - d, d, d, 90.0f, 90.0f);
    caminho.CloseFigure();
}

void HDRetanguloRedondo(int x, int y, int largura, int altura, int raio,
                        unsigned int corFundo, int alfaFundo, unsigned int corBorda, int espessuraBorda)
{
    usouHD = true;
    GraphicsPath caminho;
    CaminhoRedondo(caminho, x, y, largura, altura, raio);
    SolidBrush pincel(PegaCor(corFundo, alfaFundo));
    gHD->FillPath(&pincel, &caminho);
    if (espessuraBorda > 0)
    {
        Pen caneta(PegaCor(corBorda, 255), (REAL)espessuraBorda);
        gHD->DrawPath(&caneta, &caminho);
    }
}

void HDTriangulo(int x1, int y1, int x2, int y2, int x3, int y3, unsigned int cor)
{
    usouHD = true;
    Point pontos[3] = { Point(x1, y1), Point(x2, y2), Point(x3, y3) };
    SolidBrush pincel(PegaCor(cor, 255));
    gHD->FillPolygon(&pincel, pontos, 3);
}

void HDTextoCentro(const char* texto, int centroX, int centroY, int tamanho, unsigned int cor)
{
    usouHD = true;
    wchar_t wide[200];
    ParaWide(texto, wide, 200);
    Font fonte(familia, (REAL)tamanho, FontStyleBold, UnitPixel);
    SolidBrush pincel(PegaCor(cor, 255));
    StringFormat formato;
    formato.SetAlignment(StringAlignmentCenter);
    formato.SetLineAlignment(StringAlignmentCenter);
    RectF caixa((REAL)(centroX - 450), (REAL)(centroY - tamanho), 900.0f, (REAL)(tamanho * 2));
    gHD->DrawString(wide, -1, &fonte, caixa, &formato, &pincel);
}

void HDTexto(const char* texto, int x, int centroY, int tamanho, unsigned int cor)
{
    usouHD = true;
    wchar_t wide[200];
    ParaWide(texto, wide, 200);
    Font fonte(familia, (REAL)tamanho, FontStyleBold, UnitPixel);
    SolidBrush pincel(PegaCor(cor, 255));
    StringFormat formato;
    formato.SetAlignment(StringAlignmentNear);
    formato.SetLineAlignment(StringAlignmentCenter);
    formato.SetFormatFlags(StringFormatFlagsNoWrap);
    RectF caixa((REAL)x, (REAL)(centroY - tamanho), 900.0f, (REAL)(tamanho * 2));
    gHD->DrawString(wide, -1, &fonte, caixa, &formato, &pincel);
}

void HDLinha(int x1, int y1, int x2, int y2, unsigned int cor, int espessura)
{
    usouHD = true;
    Pen caneta(PegaCor(cor, 255), (REAL)espessura);
    gHD->DrawLine(&caneta, x1, y1, x2, y2);
}

void HDElipse(int centroX, int centroY, int raioX, int raioY, unsigned int corFundo, unsigned int corBorda, int espessuraBorda)
{
    usouHD = true;
    SolidBrush pincel(PegaCor(corFundo, 255));
    gHD->FillEllipse(&pincel, centroX - raioX, centroY - raioY, raioX * 2, raioY * 2);
    if (espessuraBorda > 0)
    {
        Pen caneta(PegaCor(corBorda, 255), (REAL)espessuraBorda);
        gHD->DrawEllipse(&caneta, centroX - raioX, centroY - raioY, raioX * 2, raioY * 2);
    }
}

// Copia as letras digitadas neste quadro (o caractere 8 e o BACKSPACE). Devolve quantas.
int LetrasDigitadas(char destino[], int maximo)
{
    int n = 0;
    for (int i = 0; i < quantasDigitadas && n < maximo; i++) destino[n++] = digitadas[i];
    return n;
}

// Salva o quadro atual (do jeito que aparece na janela) num arquivo PNG.
// Usado so pelo programa capturas.exe, para gerar as imagens da documentacao.
bool SalvarQuadro(const char* arquivo)
{
    UINT n = 0, tam = 0;
    GetImageEncodersSize(&n, &tam);
    if (tam == 0) return false;
    ImageCodecInfo* codecs = (ImageCodecInfo*)malloc(tam);
    GetImageEncoders(n, tam, codecs);
    CLSID png;
    bool achou = false;
    for (UINT i = 0; i < n; i++)
    {
        if (wcscmp(codecs[i].MimeType, L"image/png") == 0) { png = codecs[i].Clsid; achou = true; }
    }
    free(codecs);
    if (!achou) return false;

    Bitmap saida(larguraJogo * 2, alturaJogo * 2, PixelFormat32bppARGB);
    {
        Graphics gs(&saida);
        gs.SetInterpolationMode(InterpolationModeNearestNeighbor);
        gs.SetPixelOffsetMode(PixelOffsetModeHalf);
        if (usouHD)
            gs.DrawImage(quadroHD, Rect(0, 0, larguraJogo * 2, alturaJogo * 2), 0, 0, larguraJogo * 2, alturaJogo * 2, UnitPixel);
        else
            gs.DrawImage(quadro, Rect(0, 0, larguraJogo * 2, alturaJogo * 2), 0, 0, larguraJogo, alturaJogo, UnitPixel);
    }
    wchar_t nome[260];
    ParaWide(arquivo, nome, 260);
    return saida.Save(nome, &png, NULL) == Ok;
}
