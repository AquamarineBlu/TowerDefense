#include "mapa.h"
#include "economia.h"
#include "torres.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

//+++++++++++++
//mapa
//+++++++++++++

// mapa: 0 = livre, 1 = caminho, 2 = base, 3 = local de gerador
// alocado dinamicamente a partir do mapa.txt pra você poder desenhar do tamanho que quiser
int **mapa = NULL;
int larguraMapa = 0;
int alturaMapa = 0;
int entradaX = -1;               // coluna onde os inimigos nascem
int entradaY = -1;               // linha onde os inimigos nascem
bool mapaOk = false;             // true se o arquivo do mapa carregou direitinho
float espacMapa = ESPAC_MAPA;    // tamanho atual (em pixels) de cada quadradinho do mapa
int fontMap = FONT_MAP;          // tamanho atual da fonte usada nos símbolos do mapa
char mapaAtual[64] = "";         // guarda o nome do arquivo de mapa carregado agora (ex: "mapa.txt")

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                TAGY-MAPA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// devolve toda a memória usada pelo mapa antigo antes de carregar outro mapa
void liberarMapa(void) {
    if (mapa != NULL) {
        // primeiro libera cada linha do mapa, depois libera o vetor principal de ponteiros
        for (int y = 0; y < alturaMapa; y++)
            free(mapa[y]);

        free(mapa);
        mapa = NULL;
    }

    totalGeradores = 0;

    larguraMapa = 0;
    alturaMapa = 0;
    entradaX = -1;
    entradaY = -1;
}

bool carregarMapa(const char *nomeArquivo) {
    liberarMapa();

    if (nomeArquivo == NULL)
        return false;

    FILE *arquivo = fopen(nomeArquivo, "r");
    if (arquivo == NULL)
        return false;

    char linha[1024]; // guarda cada linha lida do arquivo de texto

    // 1a passada: só descobre a largura e a altura do mapa
    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        // tira o \n e \r do final da linha
        int tamanho = (int)strlen(linha);
        while (tamanho > 0 && (linha[tamanho - 1] == '\n' || linha[tamanho - 1] == '\r')) {
            linha[tamanho - 1] = '\0';
            tamanho--;
        }

        // ignora linhas vazias
        if (tamanho == 0)
            continue;

        // aqui que vai atualizar a largura do mapa (no começo ela é 0)
        // essa variável é utilizada depois pra criar o caminho e desenhar o mapa
        if (tamanho > larguraMapa)
            larguraMapa = tamanho;

        // contadorzinho pra descobrir quantas linhas tem
        alturaMapa++;
    }

    // verifica erro de leitura ou arquivo vazio antes de alocar
    if (ferror(arquivo) || alturaMapa == 0 || larguraMapa == 0) {
        fclose(arquivo);
        liberarMapa();
        return false;
    }

    // cria a matriz do mapa já sabendo o tamanho certinho
    mapa = calloc((size_t)alturaMapa, sizeof(int *));
    if (mapa == NULL) {
        fclose(arquivo);
        liberarMapa();
        return false;
    }

    for (int y = 0; y < alturaMapa; y++) {
        // calloc já preenche tudo com 0 (se alguma linha do txt for mais curta, o resto já fica 0)
        mapa[y] = calloc((size_t)larguraMapa, sizeof(int));
        if (mapa[y] == NULL) {
            fclose(arquivo);
            liberarMapa();
            return false;
        }
    }

    // 2a passada: volta pro começo do arquivo pra preencher os números no mapa
    rewind(arquivo);

    int y = 0; // linha atual que está sendo preenchida
    while (fgets(linha, sizeof(linha), arquivo) != NULL && y < alturaMapa) {
        int tamanho = (int)strlen(linha);
        while (tamanho > 0 && (linha[tamanho - 1] == '\n' || linha[tamanho - 1] == '\r')) {
            linha[tamanho - 1] = '\0';
            tamanho--;
        }

        if (tamanho == 0)
            continue;

        // precisa fazer essa subtração porque o '0' vale 48 na tabela ASCII e assim por diante
        for (int x = 0; x < tamanho; x++) {
            if (linha[x] >= '0' && linha[x] <= '9')
                mapa[y][x] = linha[x] - '0';
        }

        y++;
    }

    bool erroLeitura = ferror(arquivo) != 0;
    fclose(arquivo);

    if (erroLeitura || y == 0) {
        liberarMapa();
        return false;
    }

    // retorna se o mapa existe ou não
    return alturaMapa > 0 && larguraMapa > 0;
}

// procura a entrada do caminho (o "1" mais à esquerda e mais acima do mapa)
void encontrarEntrada(void) {
    entradaX = -1;
    entradaY = -1;
    if (mapa == NULL || alturaMapa <= 0 || larguraMapa <= 0)
        return;

    // varre coluna por coluna da esquerda pra direita; assim que achar o primeiro 1, salva e para
    for (int x = 0; x < larguraMapa && entradaX == -1; x++) {
        for (int y = 0; y < alturaMapa; y++) {
            if (mapa[y][x] == 1) {
                entradaX = x;
                entradaY = y;
                break;
            }
        }
    }
}

// escolhe o arquivo do mapa conforme a fase (se mapa2.txt ou mapa3.txt não existirem, usa mapa.txt)
void obterArquivoMapaFase(int faseAtual, char *destino) {
    if (faseAtual <= 3)
        strcpy(destino, "mapa.txt");
    else if (faseAtual <= 6 && FileExists("mapa2.txt"))
        strcpy(destino, "mapa2.txt");
    else if (faseAtual > 6 && FileExists("mapa3.txt"))
        strcpy(destino, "mapa3.txt");
    else
        strcpy(destino, "mapa.txt");
}

// diminui o tamanho dos quadradinhos se o mapa for grande demais pra caber na tela
void atualizarEscalaMapa(void) {
    if (larguraMapa <= 0 || alturaMapa <= 0) {
        espacMapa = (float)ESPAC_MAPA;
        fontMap = FONT_MAP;
        return;
    }

    // Reserva espaço à direita para o castelo/painel e embaixo para os 2 botões de evoluir
    float areaLargura = (float)(PAINEL_X - ORIGEM_X - 95);
    float areaAltura  = (float)(HEIGHT - ORIGEM_Y - 175);

    // vê quanto cada quadradinho pode medir na horizontal e na vertical pra caber na tela
    float escalaX = areaLargura / (float)larguraMapa;
    float escalaY = areaAltura / (float)alturaMapa;

    float menorEscala; // pega o lado mais apertado pra caber inteiro na tela
    if (escalaX < escalaY)
        menorEscala = escalaX;
    else
        menorEscala = escalaY;

    // Mantém o tamanho original (26) quando o mapa cabe; só diminui se for maior que a área
    if (menorEscala < (float)ESPAC_MAPA) {
        if (menorEscala < 6.0f)
            espacMapa = 6.0f;
        else
            espacMapa = menorEscala;

        // diminui a letra na mesma proporção do quadradinho
        fontMap = (int)floorf(espacMapa * ((float)FONT_MAP / (float)ESPAC_MAPA));
        if (fontMap < 6)
            fontMap = 6;
    } else {
        espacMapa = (float)ESPAC_MAPA;
        fontMap = FONT_MAP;
    }
}

// carrega o mapa certo da fase (só recarrega se mudou de arquivo ou se forçar = true)
bool carregarMapaDaFase(int faseAtual, bool forcar) {
    char arquivoAlvo[64];
    obterArquivoMapaFase(faseAtual, arquivoAlvo);

    // se a nova fase usa o mesmo arquivo de mapa que já tá carregado, não precisa ler do disco de novo
    if (!forcar && mapaOk && strcmp(mapaAtual, arquivoAlvo) == 0)
        return true;

    mapaOk = carregarMapa(arquivoAlvo);
    if (mapaOk) {
        strcpy(mapaAtual, arquivoAlvo);
        atualizarEscalaMapa();
        encontrarEntrada();  // acha onde os inimigos nascem no mapa
        carregarGeradores(); // guarda todos os locais de gerador do mapa

        // limpa as torres do mapa anterior quando muda de cenário
        memset(torres, 0, sizeof(torres));
        totalTorres = 0;
        modoCompra = -1;
    } else {
        mapaAtual[0] = '\0';
    }

    return mapaOk;
}

// descobre em qual posição do mapa o mouse está
// devolve false se o mouse estiver fora do mapa
bool PosicaoDoMouse(int *x, int *y) {
    if (!mapaOk || larguraMapa <= 0 || alturaMapa <= 0)
        return false;

    Vector2 mouse = GetMousePosition();

    // esse floorf é porque o int traduz -0.5 pra 0 fazendo ler algo fora do mapa como se estivesse no mapa, o floorf faz o -0.5 virar -1.
    int coluna = (int)floorf((mouse.x - ORIGEM_X) / espacMapa);
    int linha  = (int)floorf((mouse.y - ORIGEM_Y) / espacMapa);

    // se o mouse estiver fora das bordas do mapa, avisa que não é uma posição válida
    if (coluna < 0 || coluna >= larguraMapa || linha < 0 || linha >= alturaMapa)
        return false;

    *x = coluna;
    *y = linha;
    return true;
}