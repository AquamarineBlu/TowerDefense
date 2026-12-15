#include "fonte.h"
#include <math.h>

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                TAGY-FONTE
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// !!IMPORTANTE: apenas use fontes monoespaçadas senão quebra as artes do jogo
Font fonte;
bool fonteCarregada = false;

// Tenta carregar uma fonte monoespaçadas. Se nenhuma for encontrada ele usa a fonte padrão do raylib (que não é monoespaçada).
// Para usar uma fonte própria, coloque um "fonte.ttf" na pasta do jogo.
// Você pode colocar acentos no texto!!!

void carregarFonte(void) {
    // evita vazamento se carregarFonte for chamada mais de uma vez
    if (fonteCarregada)
        descarregarFonte();

    // lista de lugares onde o jogo procura uma fonte monoespaçada (no Windows ou Linux)
    const char *candidatos[] = {
        "DejaVuSansMono.ttf",
        "fonte.ttf",
        "C:/Windows/Fonts/DejaVuSansMono.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/cour.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf"
    };
    int total = sizeof(candidatos) / sizeof(candidatos[0]);

    //tudo isso serve pra poder funcionar simbolos e acentos na fonte por isso é importante não mudar a fonte sem checar se isso vai quebrar antes
    int faixas[][2] = {
        { 32, 255 },         // letras, números e acentos (principais)
        { 0x2600, 0x26FF },  // símbolos diversos (♖ ☦ ☬ ♟ ☀ ☠ ♥ ...)
        { 0x2700, 0x27BF }   // dingbats (✔ ✖ ✦ ✜ ✝ ✞ ✟ ✼ ✽ ✾ ❀ ...)
    };
    int qtdFaixas = sizeof(faixas) / sizeof(faixas[0]);

    // junta todos os números dos caracteres dessas 3 faixas numa lista só pro raylib carregar
    static int codepoints[1024];
    int totalCodepoints = 0;
    for (int f = 0; f < qtdFaixas; f++) {
        for (int c = faixas[f][0]; c <= faixas[f][1]; c++)
            codepoints[totalCodepoints++] = c;
    }

    // começa usando a fonte padrão caso nenhum arquivo .ttf da lista exista no computador
    fonte = GetFontDefault();

    for (int i = 0; i < total; i++) {
        if (!FileExists(candidatos[i]))
            continue;

        // carrega a fonte já gerando os desenhos de todos os símbolos da lista
        Font f = LoadFontEx(candidatos[i], TAM_ATLAS, codepoints, totalCodepoints);

        if (f.texture.id != 0 && f.texture.id != GetFontDefault().texture.id) {
            fonte = f;
            fonteCarregada = true;

            // suaviza a textura da fonte pra ela não ficar serrilhada quando aumenta ou diminui
            GenTextureMipmaps(&fonte.texture);
            SetTextureFilter(fonte.texture, TEXTURE_FILTER_TRILINEAR);
            break;
        }
    }
}

// isso aqui só roda no final do programa
void descarregarFonte(void) {
    if (fonteCarregada) {
        UnloadFont(fonte);
        fonteCarregada = false;
    }
}

// desenha um texto usando a fonte carregada
void desenharTexto(const char *texto, int x, int y, int tamanho, Color cor) {
    DrawTextEx(fonte, texto, (Vector2){(float)x, (float)y}, (float)tamanho, 1.0f, cor);
}

// calcula a largura em pixels que o texto vai ocupar na tela
// use isso se quiser centralizar algo pra deixar organizado
int medirTexto(const char *texto, int tamanho) {
    return (int)MeasureTextEx(fonte, texto, (float)tamanho, 1.0f).x;
}

// desenha um símbolo espelhado horizontalmente (ex: "♘" virado para a direita)
void desenharSimboloEspelhado(const char *simbolo, float x, float y, float tamanho, Color cor) {
    // descobre o código da letra e acha onde o desenho dela tá guardado dentro da textura da fonte
    int bytes = 0;
    int codepoint = GetCodepoint(simbolo, &bytes);
    int index = GetGlyphIndex(fonte, codepoint);

    // pega o recorte original do símbolo e inverte a largura pra espelhar na horizontal
    Rectangle src = fonte.recs[index];
    src.width = -src.width;

    // calcula o tamanho final na tela e ajusta o deslocamento (offset) pra letra não sair torta
    float escala = tamanho / (float)fonte.baseSize;
    Rectangle dest = {
        x + fonte.glyphs[index].offsetX * escala,
        y + fonte.glyphs[index].offsetY * escala,
        fabsf(src.width) * escala,
        src.height * escala
    };

    DrawTexturePro(fonte.texture, src, dest, (Vector2){ 0, 0 }, 0.0f, cor);
}