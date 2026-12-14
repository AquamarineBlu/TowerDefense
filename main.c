#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <limits.h>

//// Todas as cores são escritas em letra maiúscula a partir da própria lib. Se você
// quiser mudar é só inventar uma cor legal e escrever, tem várias variantes maneiras
// tipo SKYBLUE

// Organizei de forma que seja fácil de encontrar as coisas: em cima tá o que é necessário pro resto
// das funções rodarem, como mapa e fonte; mais pra baixo vão ficando as coisas mais chatas,
// como a atualização de frames

//geral
#define FASE 1

// espaçamento do mapa (tamanho em pixels de cada quadradinho)
#define ESPAC_MAPA 26

// onde começa o mapa
#define ORIGEM_X 35
#define ORIGEM_Y 110

// tamanho da tela
#define WIDTH 1060
#define HEIGHT 650

// tamanho das fontes
#define FONT_MAP 18
#define TAM_ATLAS 96
// tamanho em que cada letra é gerada na memória. Precisa ser >= ao maior tamanho de qualquer caracter
// (senão o raylib estica a imagem e fica borrado)

// botões direitos
#define FONT_MENU 18         // tamanho da letra do painel
#define ALTURA_LINHA 18      // distância entre as linhas de texto

#define PAINEL_X 810         // onde começa o painel (coluna da direita)
#define PAINEL_Y 30          // topo do painel
#define PAINEL_FIM 610       // base do painel

#define CONTADOR_LARGURA 21  // largura dos contadores em caracteres (use sempre ímpar porque a borda alterna entre espaço e traço)
#define ESPACO_CONTADORES 8  // espaço entre um contador e o próximo
#define SEPARACAO 20         // espaço entre o último contador e o primeiro botão
#define BOTAO_LARGURA 21     // largura dos botões em caracteres
#define QTD_BOTOES 3

// inimigos
#define MAX_INIMIGOS 100
#define INTERVALO_CRIACAO 5.0f      // segundos entre o nascimento de um inimigo na fase 1 (diminui nas próximas)
#define VIDAS_INICIAIS 50

#define TIPOS_INIMIGOS 4
#define VIDA_BASE 2        // vida base dos inimigos (cresce junto com a fase)
#define VIDA_POR_FASE 3

// animação de impacto/explosão
#define MAX_EFEITOS 80
#define TEMPO_QUADRO_MORTE 0.09f     // quanto tempo fica cada símbolo da explosão

// economia
#define MOEDAS_INICIAIS 10
#define MOEDAS_POR_CLIQUE 1          // quanto o botão de clique dá no começo
#define CUSTO_INICIAL_UP_CLIQUE 20   // preço inicial do gerador que aumenta moedas por clique
#define MULT_GANHO_UP_CLIQUE 1.8f
#define MULT_CUSTO_UP_CLIQUE 1.5f    // a cada compra o próximo upgrade de clique custa isso vezes mais
#define MOEDAS_POR_ABATE 25          // quanto cada inimigo morto dá
#define CUSTO_INICIAL_GERADOR 80
#define RENDA_GERADOR 3.0f           // moedas por segundo que cada gerador dá
#define MULT_CUSTO_GERADOR 5.0f      // a cada compra o próximo gerador custa isso vezes mais

// torres
#define TIPOS_TORRE 3
#define MAX_TORRES 200
#define MAX_PROJETEIS 500
#define CUSTO_INICIAL_TORRE 120
#define MULT_CUSTO_TORRE 1.7f        // a cada compra a próxima torre custa isso vezes mais
#define CUSTO_INICIAL_EVOLUCAO_1 250 // preço inicial para evoluir ♖ -> ☦
#define CUSTO_INICIAL_EVOLUCAO_2 600 // preço inicial para evoluir ☦ -> ☬
#define MULT_CUSTO_EVOLUCAO 1.6f     // a cada evolução o próximo upgrade daquele tipo custa isso vezes mais
#define VELOCIDADE_PROJETIL 14.0f    // blocos por segundo

// pontuacao & ranking
#define PONTOS_POR_ABATE 1           // cada inimigo morto dá 1 ponto de ranking
#define MAX_RANKING 10               // quantas pontuaçoes o ranking guarda
#define TAM_NOME 12                  // maximo de letras do nome
#define ARQUIVO_RANKING "ranking.txt" // arquivo de ranking


typedef struct {
    int x;                        // coluna atual do inimigo no mapa
    int y;                        // linha atual do inimigo no mapa
    int anteriorX;                // graminha de onde acabou de vir (pra não voltar à toa e saber virar nos becos sem saída)
    int anteriorY;
    int passos;                   // quantos passos já andou (ajuda a torre a mirar em quem está mais avançado)
    int vida;
    int tipo;                     // indice na tabela de inimigos
    float tempoMovimento;         // cronômetro próprio desse inimigo pra saber quando dar o próximo passo
    bool ativo;                   // true = vivo no mapa | false = morreu ou já entrou no castelo
} Inimigo;

typedef struct {
    const char *simbolo;
    Color cor;
    float multiplicador_de_vida; // Multiplica isso pela vida da fase
    float intervalo_mov;         // tempo p andar
    int recompensa;              // Grana quando morre
    int desbloqueia_em;          // quando comeca a aparecer
    int variante;                // tamanho extra somado ao FONT_MAP
} TipoInimigo;

// animação de explosão quando o ataque da torre acerta
typedef struct {
    int x;
    int y;
    int tipo;     // qual torre atirou (define os 4 símbolos e a cor da explosão)
    float tempo;  // quanto tempo já ficou no símbolo atual
    int passo;    // qual símbolo da sequência está aparecendo agora
    bool ativo;
} EfeitoMorte;

// um local de gerador do mapa (um "3")
typedef struct {
    int x;
    int y;
} Gerador;

typedef struct {
    const char *simbolo;
    const char *simboloTiro;
    const char *explosao[4]; // os 4 símbolos da animação de explosão
    Color corTorre;
    Color corTiro;
    Color corExplosao;
    float alcance;           // distância máxima em blocos que a torre alcança
    int dano;
    float intervaloAtaque;   // tempo de espera entre um tiro e outro
    int variante;            // tamanho extra somado ao FONT_MAP
} TipoTorre;

// uma torre construída no mapa
typedef struct {
    int x;
    int y;
    int tipo;            // índice na tabela tiposTorre (0 = básica, 1 = ☦, 2 = ☬)
    float tempoAtaque;   // quanto tempo passou desde o último tiro
} Torre;

typedef struct {
    float x;      // posição do tiro (usa float pra andar suave entre os blocos)
    float y;
    int alvo;     // índice do inimigo no vetor "inimigos"
    int dano;     // o dano é copiado da torre na hora do tiro (a torre pode evoluir depois)
    int tipo;     // tipo da torre que atirou (só pra pintar o tiro da cor certa)
    bool ativo;
} Projetil;

typedef struct {
    char nome[TAM_NOME + 1]; // +1 pro null
    int pontos;
} EntradaRanking;

//tipos de tela que vao aparecer. da pra adicionar mais se precisar.
typedef enum {
    TELA_MENU,
    TELA_JOGO,
    TELA_NOME,
    TELA_FINAL,
    TELA_RANKING
} Tela;

//+++++++++++++
//pontuações gerais
//+++++++++++++
int fase = FASE;
int vidas = VIDAS_INICIAIS;
int pontos = 0; // pontuacao da partida (somada por meio de PONTOS_POR_ABATE a cada inimigo morto.)

//ranking sera lido quando o programa for bootado.
EntradaRanking ranking[MAX_RANKING];
int totalRanking = 0;            // quantos nomes já estão salvos no ranking
int posicaoNova = -1;            // onde a partida atual entrou no ranking (-1 = nao entrou)
bool erroSalvarRanking = false;  // true se nao deu pra escrever o arquivo

// nome sendo digitado na TELA_NOME
char nomeDigitado[TAM_NOME + 1];
int tamNome = 0;                 // quantas letras já foram digitadas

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

//+++++++++++++
//inimigos
//+++++++++++++

Inimigo inimigos[MAX_INIMIGOS];
int criados = 0;                 // quantos inimigos já nasceram (não é quantos estão vivos)

TipoInimigo tiposInimigo[TIPOS_INIMIGOS];
EfeitoMorte efeitosMorte[MAX_EFEITOS];
float tempoCriacao = 0;          // cronômetro pra saber quando nasce o próximo inimigo

//+++++++++++++
//economia
//+++++++++++++

float moedas = MOEDAS_INICIAIS;
int moedasPorClique = MOEDAS_POR_CLIQUE;
int custoUpClique = CUSTO_INICIAL_UP_CLIQUE;
float rendaPorSegundo = 0;
int custoGerador = CUSTO_INICIAL_GERADOR;

// um vetor com TODOS os locais de gerador do mapa (preenchido em carregarGeradores)
Gerador *geradores = NULL;
int totalGeradores = 0;          // quantos locais de gerador existem no mapa
int geradoresComprados = 0;      // quantos já foram comprados

//+++++++++++++
//torres e tiros
//+++++++++++++

TipoTorre tiposTorre[TIPOS_TORRE];
Torre torres[MAX_TORRES];
int totalTorres = 0;             // quantas torres já foram colocadas
Projetil projeteis[MAX_PROJETEIS];
int custoTorre = CUSTO_INICIAL_TORRE;
int custoEvolucao[TIPOS_TORRE] = { 0, CUSTO_INICIAL_EVOLUCAO_1, CUSTO_INICIAL_EVOLUCAO_2 };

// -1 = normal | 0 = colocando torre nova | 1 = evoluindo para segunda torre | 2 = evoluindo para terceira torre
int modoCompra = -1;

// áreas dos botões (preenchidas dentro de desenharBotaoLargura)
Rectangle botaoClique, botaoUpClique, botaoGerador, botaoTorre, botaoEvoluir1, botaoEvoluir2;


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
    // lista de lugares onde o jogo procura uma fonte monoespaçada (no Windows ou Linux)
    const char *candidatos[] = {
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
    if (fonteCarregada)
        UnloadFont(fonte);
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

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                TAGY-MAPA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// devolve toda a memória usada pelo mapa antigo e pelos geradores antes de carregar outro mapa
void liberarMapa(void) {
    if (mapa != NULL) {
        // primeiro libera cada linha do mapa, depois libera o vetor principal de ponteiros
        for (int y = 0; y < alturaMapa; y++)
            free(mapa[y]);

        free(mapa);
        mapa = NULL;
    }

    free(geradores);
    geradores = NULL;
    totalGeradores = 0;

    larguraMapa = 0;
    alturaMapa = 0;
    entradaX = -1;
    entradaY = -1;
}

bool carregarMapa(const char *nomeArquivo) {
    liberarMapa();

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

    if (alturaMapa == 0 || larguraMapa == 0) {
        fclose(arquivo);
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

    fclose(arquivo);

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

// lê o mapa UMA vez e guarda todos os locais de gerador no vetor geradores
// a ordem é de cima pra baixo, da esquerda pra direita
void carregarGeradores(void) {
    free(geradores);
    geradores = NULL;
    totalGeradores = 0;
    if (mapa == NULL)
        return;

    int capacidade = 0; // quantos geradores cabem no vetor agora (vai dobrando se precisar)
    for (int y = 0; y < alturaMapa; y++) {
        for (int x = 0; x < larguraMapa; x++) {
            if (mapa[y][x] == 3) {
                // se encheu o vetor de geradores, dobra a capacidade antes de guardar o próximo
                if (totalGeradores >= capacidade) {
                    int novaCapacidade;
                    if (capacidade == 0)
                        novaCapacidade = 16;
                    else
                        novaCapacidade = capacidade * 2;

                    Gerador *novo = realloc(geradores, (size_t)novaCapacidade * sizeof(Gerador));
                    if (novo == NULL)
                        return;
                    geradores = novo;
                    capacidade = novaCapacidade;
                }
                geradores[totalGeradores] = (Gerador){ x, y };
                totalGeradores++;
            }
        }
    }

    // se trocou pra um mapa com menos lugares de gerador, ajusta o contador pra não passar do limite
    if (geradoresComprados > totalGeradores)
        geradoresComprados = totalGeradores;
}

// escolhe o arquivo do mapa conforme a fase:
// fase 1 até 3 -> mapa.txt | até 6 -> mapa2.txt | a partir daí -> mapa3.txt
void obterArquivoMapaFase(int faseAtual, char *destino) {
    if (faseAtual <= 3)
        strcpy(destino, "mapa.txt");
    else if (faseAtual <= 6)
        strcpy(destino, "mapa2.txt");
    else
        strcpy(destino, "mapa3.txt");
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

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                             TAGY-INIMIGOS
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// calcula a vida dos inimigos na fase (cresce mais forte conforme a fase sobe)
int vidaDaFase(int faseAtual) {
    float escalaFase = 1.0f + (faseAtual - 1) * 0.15f;
    return (int)ceilf((VIDA_BASE + faseAtual * VIDA_POR_FASE) * escalaFase);
}

// meta de pontos de ranking acumulados para passar da fase (fase 1 -> 3, fase 2 -> 7, fase 3 -> 12...)
int rankingNecessarioFase(int faseAtual) {
    return faseAtual * (faseAtual + 5) / 2;
}

// Escolhe aleatorio um tipo (tem q ser dos disponiveis)
int sorteiaTipo(void) {
    int disponiveis[TIPOS_INIMIGOS];
    int quantidade = 0;

    // junta numa lista só os inimigos que já liberaram nessa fase
    for (int i = 0; i < TIPOS_INIMIGOS; i++) {
        if (tiposInimigo[i].desbloqueia_em <= fase) {
            disponiveis[quantidade++] = i;
        }
    }
    return disponiveis[GetRandomValue(0, quantidade - 1)]; //Raylib tira um aleatorio ai
}

// faz nascer o próximo inimigo na entrada do caminho (sem limite por fase)
void criarInimigo(void) {
    if (criados >= MAX_INIMIGOS || entradaX == -1 || entradaY == -1)
        return;

    int tipo = sorteiaTipo();

    inimigos[criados].x = entradaX;
    inimigos[criados].y = entradaY;
    inimigos[criados].anteriorX = -1; // -1 porque acabou de nascer e ainda não veio de lugar nenhum
    inimigos[criados].anteriorY = -1;
    inimigos[criados].passos = 0;
    inimigos[criados].tipo = tipo;
    inimigos[criados].vida = (int)ceilf(vidaDaFase(fase) * tiposInimigo[tipo].multiplicador_de_vida);
    inimigos[criados].tempoMovimento = 0;
    inimigos[criados].ativo = true;

    criados++;
}

// anda uma graminha com cada inimigo vivo; fica mais rápido a cada fase (+15% por fase)
// delta = tempo em segundos que passou desde o último frame
void moverInimigos(float delta) {
    // os 4 lados vizinhos: direita, esquerda, baixo, cima
    const int dirX[4] = { 1, -1, 0, 0 };
    const int dirY[4] = { 0, 0, 1, -1 };
    float aceleracaoFase = 1.0f + (fase - 1) * 0.15f;

    for (int i = 0; i < criados; i++) {
        if (!inimigos[i].ativo)
            continue;

        // calcula quanto tempo esse inimigo precisa esperar pra dar o próximo passo (no mínimo 0.07s pra não ficar rápido demais)
        float intervalo = fmaxf(0.07f, tiposInimigo[inimigos[i].tipo].intervalo_mov / aceleracaoFase);

        inimigos[i].tempoMovimento += delta;
        if (inimigos[i].tempoMovimento < intervalo)
            continue;
        inimigos[i].tempoMovimento -= intervalo;

        int opcoesX[4], opcoesY[4];
        int qtdOpcoes = 0; // quantos caminhos livres existem ao redor desse inimigo

        // olha os 4 vizinhos ao redor do inimigo (direita, esquerda, baixo e cima)
        for (int d = 0; d < 4; d++) {
            int vizinhoX = inimigos[i].x + dirX[d];
            int vizinhoY = inimigos[i].y + dirY[d];
            if (vizinhoX < 0 || vizinhoX >= larguraMapa || vizinhoY < 0 || vizinhoY >= alturaMapa)
                continue;

            // verifica se ele tá no castelo e tira vida do castelo equivalente a vida do inimigo
            if (mapa[vizinhoY][vizinhoX] == 2) {
                inimigos[i].ativo = false;
                vidas -= inimigos[i].vida;
                qtdOpcoes = -1; // marca -1 pra não tentar andar depois de já ter entrado no castelo
                break;
            }

            // guarda os caminhos vizinhos (1) que não sejam a graminha de onde acabou de vir
            if (mapa[vizinhoY][vizinhoX] == 1 && !(vizinhoX == inimigos[i].anteriorX && vizinhoY == inimigos[i].anteriorY)) {
                opcoesX[qtdOpcoes] = vizinhoX;
                opcoesY[qtdOpcoes] = vizinhoY;
                qtdOpcoes++;
            }
        }

        if (qtdOpcoes > 0) {
            // se só tiver 1 caminho livre ele segue reto; se tiver mais de 1 (bifurcação), sorteia pra qual lado vai
            int escolhido = GetRandomValue(0, qtdOpcoes - 1);

            // salva onde ele tava antes de andar, pro próximo turno saber de onde veio e não voltar
            inimigos[i].anteriorX = inimigos[i].x;
            inimigos[i].anteriorY = inimigos[i].y;

            // move o inimigo pra graminha escolhida e conta +1 passo dado
            inimigos[i].x = opcoesX[escolhido];
            inimigos[i].y = opcoesY[escolhido];
            inimigos[i].passos++;
        } else if (qtdOpcoes == 0 && inimigos[i].anteriorX != -1) {
            // chegou no fim de uma bifurcação sem saída: dá meia-volta
            // usa tempX e tempY pra trocar a posição atual com a anterior sem perder os valores
            int tempX = inimigos[i].x;
            int tempY = inimigos[i].y;
            inimigos[i].x = inimigos[i].anteriorX;
            inimigos[i].y = inimigos[i].anteriorY;
            inimigos[i].anteriorX = tempX;
            inimigos[i].anteriorY = tempY;
            inimigos[i].passos++;
        }
    }
}

// serve pra saber se tem algum inimigo aí pra não desenhar a graminha debaixo dele
bool temInimigoEm(int x, int y) {
    for (int i = 0; i < criados; i++) {
        if (inimigos[i].ativo && inimigos[i].x == x && inimigos[i].y == y)
            return true;
    }

    return false;
}

//Declara quais sao os tipos de inimigos
void monstruarioTiposInimigos(void) {
                                         // simbolo  cor         vida base  velo base  grana                 libera  variante
    tiposInimigo[0] = (TipoInimigo) { "♘", RED,        1.0f, 0.30f, MOEDAS_POR_ABATE,     1, 50 }; // Cavalo (Normal)
    tiposInimigo[1] = (TipoInimigo) { "♙", ORANGE,     0.5f, 0.18f, MOEDAS_POR_ABATE,     2, 36 }; // Peao (rapido)
    tiposInimigo[2] = (TipoInimigo) { "♚", MAROON,     3.0f, 0.62f, MOEDAS_POR_ABATE * 2, 4, 58 }; // Rei (tank)
    tiposInimigo[3] = (TipoInimigo) { "♥", DARKPURPLE, 5.0f, 0.82f, MOEDAS_POR_ABATE * 4, 7, 58 }; // Copas_Queen (Boss)
}

// abre uma animação de explosão onde o ataque acertou
void criarEfeitoMorte(int x, int y, int tipo) {
    // procura um espaço livre no vetor de explosões e ativa uma nova no ponto (x, y)
    for (int i = 0; i < MAX_EFEITOS; i++) {
        if (!efeitosMorte[i].ativo) {
            efeitosMorte[i] = (EfeitoMorte){ x, y, tipo, 0.0f, 0, true };
            return;
        }
    }
}

// avança os quadros da animação de explosão e desliga quando acaba a sequência
void atualizarEfeitosMorte(float delta) {
    for (int i = 0; i < MAX_EFEITOS; i++) {
        if (!efeitosMorte[i].ativo)
            continue;

        // vai passando pelos 4 símbolos da explosão até terminar e desligar
        efeitosMorte[i].tempo += delta;
        if (efeitosMorte[i].tempo >= TEMPO_QUADRO_MORTE) {
            efeitosMorte[i].tempo -= TEMPO_QUADRO_MORTE;
            efeitosMorte[i].passo++;

            if (efeitosMorte[i].passo >= 4)
                efeitosMorte[i].ativo = false;
        }
    }
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                TAGY-ECONOMIA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// botão de clique
void ganharMoedas(void) {
    moedas += moedasPorClique;
}

// ve se tem moeda pra comprar o upgrade de clique
bool podeComprarUpClique(void) {
    return moedas >= custoUpClique;
}

// aumenta quanto cada clique dá (não aparece no mapa)
void comprarUpClique(void) {
    if (!podeComprarUpClique())
        return;

    moedas -= custoUpClique;
    moedasPorClique = (int)ceilf(moedasPorClique * MULT_GANHO_UP_CLIQUE);
    custoUpClique = (int)ceilf(custoUpClique * MULT_CUSTO_UP_CLIQUE);
}

// ve ainda sobrou algum local de gerador livre no mapa
bool temLocalGerador(void) {
    return geradoresComprados < totalGeradores;
}

// serve pra saber se já tem um gerador comprado naquele "+"
// (usado pra desenhar o ♗ no lugar do +)
// só olha até geradoresComprados porque o resto do vetor ainda não foi comprado
bool temGeradorEm(int x, int y) {
    if (geradores == NULL)
        return false;

    for (int i = 0; i < geradoresComprados && i < totalGeradores; i++) {
        if (geradores[i].x == x && geradores[i].y == y)
            return true;
    }

    return false;
}

// são usadas tanto pra pintar o botão de cinza quanto pra bloquear o clique
// (assim o visual e o comportamento nunca ficam diferentes um do outro)
// o gerador precisa de moedas E de um "3" livre no mapa
bool podeComprarGerador(void) {
    return moedas >= custoGerador && temLocalGerador();
}

// compra um gerador: gasta as moedas, ocupa o próximo "3" livre e aumenta a renda por segundo
void comprarGerador(void) {
    if (!podeComprarGerador())
        return;

    geradoresComprados++;
    moedas -= custoGerador;
    rendaPorSegundo += RENDA_GERADOR;
    custoGerador = (int)ceilf(custoGerador * MULT_CUSTO_GERADOR);
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                              TAGY-TORRES
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// declara os tipos de torre, o tamanho (variante), a bala e a animação de explosão de cada uma
void monstruarioTiposTorre(void) {
    tiposTorre[0] = (TipoTorre) {
        "♖", "*", { "✱", "✦", "✶", "✫" },
        SKYBLUE, YELLOW, ORANGE,
        4.0f, 1, 0.50f, 30
    }; // Básica

    tiposTorre[1] = (TipoTorre) {
        "☦", "✖", { "✜", "✝", "✞", "✟" },
        LIME, LIME, GREEN,
        5.5f, 2, 0.45f, 38
    }; // Evolução 1

    tiposTorre[2] = (TipoTorre) {
        "☬", "✿", { "✼", "✽", "✾", "❀" },
        MAGENTA, MAGENTA, PINK,
        7.0f, 4, 0.40f, 44
    }; // Evolução 2
}

// precisa de moedas e de espaço no vetor de torres
bool podeComprarTorre(void) {
    return moedas >= custoTorre && totalTorres < MAX_TORRES;
}

// devolve o índice da torre nessa graminha, ou -1 se não tiver nenhuma
int indiceTorreEm(int x, int y) {
    for (int i = 0; i < totalTorres; i++) {
        if (torres[i].x == x && torres[i].y == y)
            return i;
    }

    return -1;
}

// verifica se existe no mapa alguma torre do nível anterior pronta para virar tipoDestino (1 = ☦, 2 = ☬)
bool temTorreParaEvoluir(int tipoDestino) {
    for (int i = 0; i < totalTorres; i++) {
        if (torres[i].tipo == tipoDestino - 1)
            return true;
    }

    return false;
}

// só libera o botão de evoluir se tiver torre elegível no mapa E moedas suficientes
bool podeEvoluirPara(int tipoDestino) {
    return moedas >= custoEvolucao[tipoDestino] && temTorreParaEvoluir(tipoDestino);
}

// verifica se tá tentando colocar a torre em um espaço livre "0", múltiplo de 3 e que ainda não tenha outra torre
bool podeColocarTorre(int x, int y) {
    if (mapa == NULL || x < 0 || x >= larguraMapa || y < 0 || y >= alturaMapa)
        return false;

    // só aceita múltiplos de 3 pras torres não ficarem coladas nem se sobrepondo
    if (x % 3 != 0 || y % 3 != 0)
        return false;

    return mapa[y][x] == 0 && indiceTorreEm(x, y) == -1;
}

// procura a graminha livre (múltipla de 3) mais perto de onde o mouse tá apontando
// devolve false só se não sobrar nenhum lugar válido no mapa inteiro
bool encontrarPosicaoValidaTorre(int cliqueX, int cliqueY, int *saidaX, int *saidaY) {
    if (mapa == NULL)
        return false;

    int melhorX = -1;
    int melhorY = -1;
    int menorDistanciaAoQuadrado = INT_MAX; // guarda a menor distância ao quadrado pra não precisar ficar calculando raiz

    // pula de 3 em 3 pra garantir que as torres nunca fiquem grudadas umas nas outras
    for (int y = 0; y < alturaMapa; y += 3) {
        for (int x = 0; x < larguraMapa; x += 3) {
            if (!podeColocarTorre(x, y))
                continue;

            int diffX = x - cliqueX;
            int diffY = y - cliqueY;
            int distanciaAoQuadrado = diffX * diffX + diffY * diffY;

            // se achou uma vaga ainda mais perto do mouse, guarda ela como a melhor opção
            if (distanciaAoQuadrado < menorDistanciaAoQuadrado) {
                menorDistanciaAoQuadrado = distanciaAoQuadrado;
                melhorX = x;
                melhorY = y;
            }
        }
    }

    if (melhorX == -1)
        return false;

    *saidaX = melhorX;
    *saidaY = melhorY;
    return true;
}

// acha a torre elegível (tipo == tipoDestino - 1) na posição do mouse ou nos blocos colados ao desenho dela
bool encontrarTorreParaEvoluir(int cliqueX, int cliqueY, int tipoDestino, int *saidaIndice) {
    int melhor = -1;
    int menorDistanciaAoQuadrado = INT_MAX;

    for (int i = 0; i < totalTorres; i++) {
        // pula torres que não estão no nível certo pra essa evolução
        if (torres[i].tipo != tipoDestino - 1)
            continue;

        int diffX = torres[i].x - cliqueX;
        int diffY = torres[i].y - cliqueY;
        int distanciaAoQuadrado = diffX * diffX + diffY * diffY;

        // distanciaAoQuadrado <= 2 deixa clicar na torre ou nos quadradinhos encostados nela (1 bloco pro lado ou na diagonal)
        if (distanciaAoQuadrado <= 2 && distanciaAoQuadrado < menorDistanciaAoQuadrado) {
            menorDistanciaAoQuadrado = distanciaAoQuadrado;
            melhor = i;
        }
    }

    if (melhor == -1)
        return false;

    *saidaIndice = melhor;
    return true;
}

// coloca a torre no lugar escolhido e só agora cobra as moedas
void colocarTorre(int x, int y) {
    if (!podeColocarTorre(x, y) || !podeComprarTorre())
        return;

    torres[totalTorres] = (Torre){ x, y, 0, 0 };
    totalTorres++;

    moedas -= custoTorre;
    custoTorre = (int)ceilf(custoTorre * MULT_CUSTO_TORRE);
    modoCompra = -1; // sai do modo de posicionar torre e volta ao normal
}

// evolui a torre escolhida para o próximo símbolo/ataque e cobra as moedas
void evoluirTorre(int indice) {
    if (indice < 0 || indice >= totalTorres)
        return;

    int novoTipo = torres[indice].tipo + 1;
    if (novoTipo >= TIPOS_TORRE || moedas < custoEvolucao[novoTipo])
        return;

    torres[indice].tipo = novoTipo;
    moedas -= custoEvolucao[novoTipo];
    custoEvolucao[novoTipo] = (int)ceilf(custoEvolucao[novoTipo] * MULT_CUSTO_EVOLUCAO);
    modoCompra = -1; // sai do modo de evolução e volta ao normal
}

// cria um tiro saindo da torre em direção ao inimigo
void criarProjetil(int torre, int alvo) {
    int tipo = torres[torre].tipo;

    // procura um slot livre no vetor de tiros e dispara a partir da posição da torre
    for (int i = 0; i < MAX_PROJETEIS; i++) {
        if (!projeteis[i].ativo) {
            projeteis[i] = (Projetil){
                (float)torres[torre].x,
                (float)torres[torre].y,
                alvo,
                tiposTorre[tipo].dano,
                tipo,
                true
            };
            return;
        }
    }
}

// cada torre espera o tempo de recarga e atira no inimigo mais avançado dentro do alcance
void atacarComTorres(float delta) {
    for (int i = 0; i < totalTorres; i++) {
        TipoTorre *dadosTorre = &tiposTorre[torres[i].tipo];
        torres[i].tempoAtaque += delta;

        // ainda tá recarregando, não atira nesse frame
        if (torres[i].tempoAtaque < dadosTorre->intervaloAtaque)
            continue;

        int melhorAlvo = -1; // guarda o índice do inimigo mais adiantado dentro do alcance

        for (int j = 0; j < criados; j++) {
            if (!inimigos[j].ativo)
                continue;

            float diffX = (float)(inimigos[j].x - torres[i].x);
            float diffY = (float)(inimigos[j].y - torres[i].y);

            // compara distância ao quadrado com alcance ao quadrado (evita usar raiz quadrada todo frame)
            if (diffX * diffX + diffY * diffY <= dadosTorre->alcance * dadosTorre->alcance) {
                // entre os inimigos no alcance, escolhe quem já deu mais passos (está mais perto do castelo)
                if (melhorAlvo == -1 || inimigos[j].passos > inimigos[melhorAlvo].passos) {
                    melhorAlvo = j;
                }
            }
        }
        if (melhorAlvo != -1) {
            criarProjetil(i, melhorAlvo);
            torres[i].tempoAtaque = 0; // zera o cronômetro de recarga após atirar
        }
    }
}

// anda com os tiros em direção ao inimigo; quando chega, toca a explosão daquela torre e tira vida
void atualizarProjeteis(float delta) {
    for (int i = 0; i < MAX_PROJETEIS; i++) {
        if (!projeteis[i].ativo)
            continue;

        int alvo = projeteis[i].alvo;

        // se outra torre matou esse inimigo antes do tiro chegar, cancela o tiro
        if (!inimigos[alvo].ativo) {
            projeteis[i].ativo = false;
            continue;
        }

        float diffX = inimigos[alvo].x - projeteis[i].x;
        float diffY = inimigos[alvo].y - projeteis[i].y;
        float distancia = sqrtf(diffX * diffX + diffY * diffY);
        float passo = VELOCIDADE_PROJETIL * delta;

        // se o tiro já alcançou o inimigo nesse frame, aplica o dano e faz a explosão
        if (distancia <= passo) {
            inimigos[alvo].vida -= projeteis[i].dano;
            criarEfeitoMorte(inimigos[alvo].x, inimigos[alvo].y, projeteis[i].tipo);

            if (inimigos[alvo].vida <= 0) {
                inimigos[alvo].ativo = false;
                pontos += PONTOS_POR_ABATE;
                moedas += tiposInimigo[inimigos[alvo].tipo].recompensa;
            }

            projeteis[i].ativo = false;
            continue;
        }

        // divide diffX e diffY pela distância pra andar na velocidade certinha na direção do inimigo
        projeteis[i].x += (diffX / distancia) * passo;
        projeteis[i].y += (diffY / distancia) * passo;
    }
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                          TAGY-DESENHAR DESENHOS
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// tamanho = tamanho da fonte (e da distância entre as linhas) do desenho
void desenharCasteloTam(int x, int y, int tamanho, Color cor) {
    const char *castelo[] = {
        "     |~      ",
        " _   !   _ ",
        "[_]--'--[_]",
        "|'|\"\"`\"\"|'| ",
        "| | /^\\ | | ",
        "|_|_|I|_|_| "
    };

    for (int i = 0; i < 6; i++)
        desenharTexto(castelo[i], x, y + i * tamanho, tamanho, cor);
}

void desenharMapa(void) {
    if (mapa == NULL)
        return;

    bool casteloDesenhado = false;
    float escala = espacMapa / (float)ESPAC_MAPA; // proporção caso o mapa tenha sido reduzido pra caber na tela

    for (int y = 0; y < alturaMapa; y++) {
        for (int x = 0; x < larguraMapa; x++) {

            int tam = fontMap;
            const char *simbolo = " ";
            Color cor = DARKGRAY;

            // transforma a posição (x, y) da matriz em pixels na tela
            int pixelX = ORIGEM_X + (int)(x * espacMapa);
            int pixelY = ORIGEM_Y + (int)(y * espacMapa);

            int idxTorre = indiceTorreEm(x, y);

            if (mapa[y][x] == 1) {
                simbolo = "~";
                cor = GREEN;
            } else if (mapa[y][x] == 2) {
                // o castelo ocupa vários '2' no txt, mas desenha a arte dele só uma vez (subindo 3 linhas pra alinhar)
                if (!casteloDesenhado) {
                    desenharCasteloTam(pixelX, pixelY - (fontMap * 3), fontMap, BLUE);
                    casteloDesenhado = true;
                }
                continue;
            } else if (mapa[y][x] == 3) {
                // se já comprou gerador pra esse lugar desenha o bispo dourado, senão desenha o '+' rosa
                if (temGeradorEm(x, y)) {
                    simbolo = "♗";
                    cor = GOLD;
                    tam += (int)roundf(30 * escala);
                } else {
                    simbolo = "+";
                    cor = PINK;
                }
            } else if (idxTorre != -1) {
                TipoTorre *dadosTorre = &tiposTorre[torres[idxTorre].tipo];
                simbolo = dadosTorre->simbolo;
                cor = dadosTorre->corTorre;
                tam += (int)roundf(dadosTorre->variante * escala);

                // mantém as torres maiores centralizadas no mesmo ponto da torre básica
                int desloc = (int)roundf(((dadosTorre->variante - 30) * escala) / 2.0f);
                pixelX -= desloc;
                pixelY -= desloc;
            }

            // se tem inimigo pisando aqui, pula o desenho do chão pra não ficar por cima dele
            if (temInimigoEm(x, y))
                continue;

            desenharTexto(simbolo, pixelX, pixelY, tam, cor);
        }
    }

    // desenha o quadradinho verde ou vermelho mostrando onde a torre vai ficar ou evoluir
    int mouseX, mouseY;
    if (modoCompra == 0 && PosicaoDoMouse(&mouseX, &mouseY)) {
        int vagaX, vagaY;
        if (encontrarPosicaoValidaTorre(mouseX, mouseY, &vagaX, &vagaY)) {
            Rectangle graminha = {(float)(ORIGEM_X + vagaX * espacMapa), (float)(ORIGEM_Y + vagaY * espacMapa), espacMapa, espacMapa};
            DrawRectangleLinesEx(graminha, 2.0f, GREEN);
        } else {
            Rectangle graminha = {(float)(ORIGEM_X + mouseX * espacMapa), (float)(ORIGEM_Y + mouseY * espacMapa), espacMapa, espacMapa};
            DrawRectangleLinesEx(graminha, 2.0f, RED);
        }
    } else if ((modoCompra == 1 || modoCompra == 2) && PosicaoDoMouse(&mouseX, &mouseY)) {
        int idxAlvo;
        if (encontrarTorreParaEvoluir(mouseX, mouseY, modoCompra, &idxAlvo)) {
            Rectangle graminha = {(float)(ORIGEM_X + torres[idxAlvo].x * espacMapa), (float)(ORIGEM_Y + torres[idxAlvo].y * espacMapa), espacMapa, espacMapa};
            DrawRectangleLinesEx(graminha, 2.0f, GREEN);
        } else if (indiceTorreEm(mouseX, mouseY) != -1) {
            Rectangle graminha = {(float)(ORIGEM_X + mouseX * espacMapa), (float)(ORIGEM_Y + mouseY * espacMapa), espacMapa, espacMapa};
            DrawRectangleLinesEx(graminha, 2.0f, RED);
        }
    }
}

void desenharInimigos(void) {
    float escala = espacMapa / (float)ESPAC_MAPA;

    for (int i = 0; i < criados; i++) {
        if (!inimigos[i].ativo)
            continue;

        TipoInimigo *dadosInimigo = &tiposInimigo[inimigos[i].tipo];

        int tamanho = fontMap + (int)roundf(dadosInimigo->variante * escala);
        float reduzir = tamanho / 2.0f - espacMapa; // ajusta o desenho maior pra ficar bem em cima da graminha

        float pixelX = (float)ORIGEM_X + inimigos[i].x * espacMapa - reduzir;
        float pixelY = (float)ORIGEM_Y + inimigos[i].y * espacMapa - reduzir - espacMapa;

        // se o inimigo andou pra esquerda, desenha normal; se tá indo pra direita (ou acabou de nascer), espelha o símbolo
        bool indoParaEsquerda = (inimigos[i].anteriorX != -1 && inimigos[i].x < inimigos[i].anteriorX);

        if (indoParaEsquerda) {
            desenharTexto(dadosInimigo->simbolo, (int)pixelX, (int)pixelY, tamanho, dadosInimigo->cor);
        } else {
            desenharSimboloEspelhado(dadosInimigo->simbolo, pixelX, pixelY, (float)tamanho, dadosInimigo->cor);
        }
    }
}

void desenharProjeteis(void) {
    for (int i = 0; i < MAX_PROJETEIS; i++) {
        if (!projeteis[i].ativo)
            continue;

        TipoTorre *dadosTorre = &tiposTorre[projeteis[i].tipo];
        desenharTexto(dadosTorre->simboloTiro, ORIGEM_X + (int)(projeteis[i].x * espacMapa), ORIGEM_Y + (int)(projeteis[i].y * espacMapa), fontMap, dadosTorre->corTiro);
    }
}

// desenha os 4 quadros de explosão correspondentes à torre que acertou o alvo
void desenharEfeitosMorte(void) {
    float escala = espacMapa / (float)ESPAC_MAPA;
    int tamanho = fontMap + (int)roundf(14 * escala);
    float deslocamento = (tamanho - espacMapa) / 2.0f; // centraliza a explosão no quadradinho onde o inimigo levou o tiro

    for (int i = 0; i < MAX_EFEITOS; i++) {
        if (!efeitosMorte[i].ativo)
            continue;

        TipoTorre *dadosTorre = &tiposTorre[efeitosMorte[i].tipo];

        int pixelX = ORIGEM_X + (int)(efeitosMorte[i].x * espacMapa - deslocamento);
        int pixelY = ORIGEM_Y + (int)(efeitosMorte[i].y * espacMapa - deslocamento);

        desenharTexto(dadosTorre->explosao[efeitosMorte[i].passo], pixelX, pixelY, tamanho, dadosTorre->corExplosao);
    }
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                              TAGY-HUD
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// Retorna a altura usada, para empilhar o próximo logo abaixo.
int desenharContador(int x, int y, const char *texto, Color cor) {
    char borda[CONTADOR_LARGURA + 1];
    char meio[CONTADOR_LARGURA + 1];

    // monta a linha de cima e de baixo da caixinha alternando '-' e espaço ("- - - - -")
    for (int i = 0; i < CONTADOR_LARGURA; i++) {
        if (i % 2 == 0)
            borda[i] = '-';
        else
            borda[i] = ' ';
    }
    borda[CONTADOR_LARGURA] = '\0';

    // monta a linha do meio com '|' nas pontas e espaços no meio
    for (int i = 0; i < CONTADOR_LARGURA; i++)
        meio[i] = ' ';
    meio[0] = '|';
    meio[CONTADOR_LARGURA - 1] = '|';
    meio[CONTADOR_LARGURA] = '\0';

    int interno = CONTADOR_LARGURA - 2; // espaço que sobra dentro da caixinha tirando as duas bordas '|'
    int tamanhoTexto = (int)strlen(texto);
    if (tamanhoTexto > interno)
        tamanhoTexto = interno;

    // copia o texto bem no centro da linha do meio
    int inicio = 1 + (interno - tamanhoTexto) / 2;
    memcpy(&meio[inicio], texto, tamanhoTexto);

    desenharTexto(borda, x, y, FONT_MENU, cor);
    desenharTexto(meio, x, y + ALTURA_LINHA, FONT_MENU, cor);
    desenharTexto(borda, x, y + 2 * ALTURA_LINHA, FONT_MENU, cor);

    return 3 * ALTURA_LINHA + ESPACO_CONTADORES;
}

// Desenha os 4 contadores e devolve o y logo abaixo do último
int desenharContadores(void) {
    int y = PAINEL_Y;
    int vidasMostradas; // evita mostrar número negativo se o último inimigo der mais dano que a vida restante
    if (vidas > 0)
        vidasMostradas = vidas;
    else
        vidasMostradas = 0;

    y += desenharContador(PAINEL_X, y, TextFormat("Vidas: %d", vidasMostradas), PINK);
    y += desenharContador(PAINEL_X, y, TextFormat("Moedas: %d", (int)moedas), GOLD);
    y += desenharContador(PAINEL_X, y, TextFormat("+%.1f moedas/seg", rendaPorSegundo), GOLD);
    y += desenharContador(PAINEL_X, y, TextFormat("Ranking: %d/%d", pontos, rankingNecessarioFase(fase)), WHITE);

    return y - ESPACO_CONTADORES;
}

// Guarda a área do botão em "area" para usar na lógica depois
// "disponivel" = false deixa o botão cinza e sem reação ao mouse
void desenharBotaoLargura(int x, int y, int linhas, int larguraChars, const char *texto, Color cor, bool disponivel, Rectangle *area) {
    char borda[128];
    char meio[128];

    if (larguraChars < 5)
        larguraChars = 5;
    if (larguraChars > 127)
        larguraChars = 127;

    // monta a borda superior/inferior "+====+" e as laterais "|    |"
    memset(borda, '=', (size_t)larguraChars);
    borda[0] = '+';
    borda[larguraChars - 1] = '+';
    borda[larguraChars] = '\0';

    memset(meio, ' ', (size_t)larguraChars);
    meio[0] = '|';
    meio[larguraChars - 1] = '|';
    meio[larguraChars] = '\0';

    // salva o retângulo clicável do botão pra conferir os cliques do mouse depois
    int larguraBotao = medirTexto(borda, FONT_MENU);
    *area = (Rectangle){ (float)x, (float)y, (float)larguraBotao, (float)(linhas * ALTURA_LINHA) };

    Color corTexto;
    if (disponivel)
        corTexto = cor;
    else
        corTexto = GRAY;

    // se o jogador tá segurando o clique em cima do botão, preenche o fundo e inverte a cor do texto
    bool apertado = disponivel && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), *area);

    if (apertado) {
        DrawRectangleRec(*area, cor);
        corTexto = BLACK;
    }

    int linhaTexto = linhas / 2;
    for (int i = 0; i < linhas; i++) {
        const char *conteudo;
        if (i == 0 || i == linhas - 1)
            conteudo = borda;
        else
            conteudo = meio;

        desenharTexto(conteudo, x, y + i * ALTURA_LINHA, FONT_MENU, corTexto);
    }

    int larguraTexto = medirTexto(texto, FONT_MENU);
    desenharTexto(texto, x + (larguraBotao - larguraTexto) / 2, y + linhaTexto * ALTURA_LINHA, FONT_MENU, corTexto);
}

void desenharBotoes(int yInicio) {
    int qtdBotoesPainel = QTD_BOTOES + 1; // os 3 botões de economia + o botão da torre
    int alturaTotal = PAINEL_FIM - yInicio;
    int gapMinimo = 1;

    // divide o espaço vertical que sobrou no painel direito igualmente entre os 4 botões
    int linhas = (alturaTotal - (qtdBotoesPainel - 1) * gapMinimo) / qtdBotoesPainel / ALTURA_LINHA;
    int gap = (alturaTotal - qtdBotoesPainel * linhas * ALTURA_LINHA) / (qtdBotoesPainel - 1);

    int passo = linhas * ALTURA_LINHA + gap; // distância vertical do topo de um botão até o topo do próximo
    int y = yInicio;

    desenharBotaoLargura(PAINEL_X, y, linhas, BOTAO_LARGURA, TextFormat("CLIQUE: +%d MOEDAS", moedasPorClique), SKYBLUE, true, &botaoClique);
    y += passo;

    desenharBotaoLargura(PAINEL_X, y, linhas, BOTAO_LARGURA, TextFormat("+CLIQUE: %d", custoUpClique), SKYBLUE, podeComprarUpClique(), &botaoUpClique);
    y += passo;

    const char *textoGerador;
    if (temLocalGerador())
        textoGerador = TextFormat("GERADOR: %d", custoGerador);
    else
        textoGerador = "GERADOR: LOTADO";

    desenharBotaoLargura(PAINEL_X, y, linhas, BOTAO_LARGURA, textoGerador, SKYBLUE, podeComprarGerador(), &botaoGerador);
    y += passo;

    const char *textoTorre;
    if (modoCompra == 0) {
        textoTorre = "CLIQUE NO MAPA";
    } else if (totalTorres >= MAX_TORRES) {
        textoTorre = "TORRE: LOTADO";
    } else {
        textoTorre = TextFormat("TORRE: %d", custoTorre);
    }
    desenharBotaoLargura(PAINEL_X, y, linhas, BOTAO_LARGURA, textoTorre, SKYBLUE, modoCompra == 0 || podeComprarTorre(), &botaoTorre);
}

// desenha os 2 botões de evoluir torre empilhados na parte inferior esquerda, sem invadir o painel direito
void desenharBotoesEvoluir(void) {
    int linhas = 3;
    int espacoEntre = 6;
    int y2 = PAINEL_FIM - linhas * ALTURA_LINHA;
    int y1 = y2 - linhas * ALTURA_LINHA - espacoEntre;

    int espacoDisponivel = (PAINEL_X - 25) - ORIGEM_X;
    int larguraChars = 125;
    char teste[128];

    // vai diminuindo a largura em caracteres até o botão caber certinho sem bater no painel direito
    while (larguraChars > 5) {
        memset(teste, '=', (size_t)larguraChars);
        teste[0] = '+';
        teste[larguraChars - 1] = '+';
        teste[larguraChars] = '\0';

        if (medirTexto(teste, FONT_MENU) <= espacoDisponivel)
            break;

        larguraChars--;
    }

    const char *texto1;
    if (modoCompra == 1)
        texto1 = TextFormat("CLIQUE NA TORRE %s", tiposTorre[0].simbolo);
    else
        texto1 = TextFormat("EVOLUIR %s: %d", tiposTorre[1].simbolo, custoEvolucao[1]);

    const char *texto2;
    if (modoCompra == 2)
        texto2 = TextFormat("CLIQUE NA TORRE %s", tiposTorre[1].simbolo);
    else
        texto2 = TextFormat("EVOLUIR %s: %d", tiposTorre[2].simbolo, custoEvolucao[2]);

    desenharBotaoLargura(ORIGEM_X, y1, linhas, larguraChars, texto1, tiposTorre[1].corTorre, modoCompra == 1 || podeEvoluirPara(1), &botaoEvoluir1);
    desenharBotaoLargura(ORIGEM_X, y2, linhas, larguraChars, texto2, tiposTorre[2].corTorre, modoCompra == 2 || podeEvoluirPara(2), &botaoEvoluir2);
}


//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                              TAGY-FIM DE JOGO
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

bool jogoTerminou(void) {
    return vidas <= 0;
}

// volta tudo para o estado inicial (apertando R na tela final)
void reiniciarJogo(void) {
    // limpa os vetores de entidades da partida anterior
    memset(inimigos, 0, sizeof(inimigos));
    memset(torres, 0, sizeof(torres));
    memset(projeteis, 0, sizeof(projeteis));
    memset(efeitosMorte, 0, sizeof(efeitosMorte));

    fase = FASE;
    criados = 0;
    vidas = VIDAS_INICIAIS;

    pontos = 0;
    moedas = MOEDAS_INICIAIS;
    moedasPorClique = MOEDAS_POR_CLIQUE;
    custoUpClique = CUSTO_INICIAL_UP_CLIQUE;
    rendaPorSegundo = 0;
    custoGerador = CUSTO_INICIAL_GERADOR;

    geradoresComprados = 0;

    totalTorres = 0;
    custoTorre = CUSTO_INICIAL_TORRE;
    custoEvolucao[1] = CUSTO_INICIAL_EVOLUCAO_1;
    custoEvolucao[2] = CUSTO_INICIAL_EVOLUCAO_2;
    modoCompra = -1;

    tempoCriacao = 0;

    carregarMapaDaFase(fase, true);
}

//           _._     _,-'""`-._
//          (,-.`._,'(       |\`-/|
//               `-.-' \ )-`( , o o)        RANKING -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
//                     `-    \`_`"'-

void carregarRanking(void) {
    totalRanking = 0;

    FILE *arq = fopen(ARQUIVO_RANKING, "r");
    if (arq == NULL)
        return;

    char linha[128];
    while (totalRanking < MAX_RANKING && fgets(linha, sizeof(linha), arq) != NULL) {
        int pontosLidos;
        int inicioNome = 0; // posição na linha onde começa o nome depois dos pontos

        linha[strcspn(linha, "\r\n")] = '\0';

        // lê os pontos e usa %n pra descobrir em qual letra começa o nome do jogador
        if (sscanf(linha, "%d %n", &pontosLidos, &inicioNome) < 1 || inicioNome == 0 || pontosLidos < 0)
            continue;

        EntradaRanking nova;
        nova.pontos = pontosLidos;
        strncpy(nova.nome, &linha[inicioNome], TAM_NOME);
        nova.nome[TAM_NOME] = '\0';
        if (nova.nome[0] == '\0')
            strcpy(nova.nome, "Anonimo");

        // encaixa na ordem do maior pro menor (empurrando os menores pra baixo)
        int i = totalRanking;
        while (i > 0 && ranking[i - 1].pontos < nova.pontos) {
            ranking[i] = ranking[i - 1];
            i--;
        }
        ranking[i] = nova;
        totalRanking++;
    }

    fclose(arq);
}

bool salvarRanking(void) {
    FILE *arq = fopen(ARQUIVO_RANKING, "w");
    if (arq == NULL)
        return false;

    for (int i = 0; i < totalRanking; i++)
        fprintf(arq, "%d %s\n", ranking[i].pontos, ranking[i].nome);

    fclose(arq);
    return true;
}

bool entraNoRanking(int pts) {
    if (pts <= 0)
        return false;

    // entra se ainda não tem 10 pessoas no ranking OU se bateu a pontuação do 10º colocado
    return totalRanking < MAX_RANKING || pts > ranking[totalRanking - 1].pontos;
}

void inserirNoRanking(const char *nome, int pts) {
    // acha a posição certa onde essa pontuação deve ficar
    int pos = 0;
    while (pos < totalRanking && ranking[pos].pontos >= pts)
        pos++;

    int fim;
    if (totalRanking < MAX_RANKING)
        fim = totalRanking;
    else
        fim = MAX_RANKING - 1;

    // empurra quem ficou atrás uma posição pra baixo pra abrir espaço
    for (int i = fim; i > pos; i--)
        ranking[i] = ranking[i - 1];

    strncpy(ranking[pos].nome, nome, TAM_NOME);
    ranking[pos].nome[TAM_NOME] = '\0';
    ranking[pos].pontos = pts;

    if (totalRanking < MAX_RANKING)
        totalRanking++;

    posicaoNova = pos;
    erroSalvarRanking = !salvarRanking();
}

void iniciarEntradaNome(void) {
    nomeDigitado[0] = '\0';
    tamNome = 0;

    // limpa teclas que ficaram apertadas antes de abrir a tela de nome
    while (GetCharPressed() > 0) { }
}

void lerNomeDigitado(void) {
    int tecla;
    // pega cada letra digitada no teclado (ignora espaço se for a primeira letra)
    while ((tecla = GetCharPressed()) > 0) {
        if (tecla >= 32 && tecla <= 126 && tamNome < TAM_NOME && !(tecla == ' ' && tamNome == 0)) {
            nomeDigitado[tamNome++] = (char)tecla;
            nomeDigitado[tamNome] = '\0';
        }
    }

    // apaga a última letra se apertar Backspace
    if (IsKeyPressed(KEY_BACKSPACE) && tamNome > 0)
        nomeDigitado[--tamNome] = '\0';
}

void confirmarNome(void) {
    if (tamNome > 0)
        inserirNoRanking(nomeDigitado, pontos);
    else
        inserirNoRanking("Anonimo", pontos);
}

// decide se após perder vai pra tela de digitar o nome (novo recorde) ou direto pro Game Over
Tela fimDePartida(void) {
    posicaoNova = -1;
    erroSalvarRanking = false;

    if (entraNoRanking(pontos)) {
        iniciarEntradaNome();
        return TELA_NOME;
    }

    return TELA_FINAL;
}


//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                      TAGY-COLOCAR AS COISAS NA TELA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

void desenharTitulo(void) {
    const char *titulo = TextFormat("FASE %d", fase);
    int tamTitulo = 30;
    int larguraTitulo = medirTexto(titulo, tamTitulo);

    desenharTexto(titulo, (PAINEL_X - larguraTitulo) / 2, 45, tamTitulo, SKYBLUE);
}

void desenharJogo(void) {
    BeginDrawing();

    ClearBackground(BLACK);

    desenharTitulo();

    // desenha primeiro a interface (contadores e botões)
    int fimContadores = desenharContadores();
    desenharBotoes(fimContadores + SEPARACAO);
    desenharBotoesEvoluir();

    // depois desenha o cenário e tudo que se mexe em cima dele (nessa ordem pra nada ficar escondido)
    if (mapaOk) {
        desenharMapa();
        desenharInimigos();
        desenharProjeteis();
        desenharEfeitosMorte();
    } else {
        desenharTexto("Erro: nao encontrei o mapa.txt", ORIGEM_X, ORIGEM_Y, 24, RED);
    }

    // aviso logo acima dos botões inferiores enquanto o jogador escolhe no mapa
    int yAviso = PAINEL_FIM - 2 * (3 * ALTURA_LINHA) - 6 - ALTURA_LINHA - 4;
    if (modoCompra == 0) {
        desenharTexto("Escolha um terreno livre para a torre (ESC ou botão direito cancela)",
                      ORIGEM_X, yAviso, FONT_MENU, SKYBLUE);
    } else if (modoCompra == 1 || modoCompra == 2) {
        desenharTexto(TextFormat("Clique em uma torre %s para evoluir (ESC ou botão direito cancela)", tiposTorre[modoCompra - 1].simbolo),
                      ORIGEM_X, yAviso, FONT_MENU, tiposTorre[modoCompra].corTorre);
    }

    EndDrawing();
}

void desenharTextoCentralizado(const char *texto, int y, int tamanho, Color cor) {
    int largura = medirTexto(texto, tamanho);
    desenharTexto(texto, (WIDTH - largura) / 2, y, tamanho, cor);
}

void desenharTabelaRanking(int y) {
    desenharTextoCentralizado(TextFormat("%-3s  %-*s  %6s", "#", TAM_NOME, "NOME", "PONTOS"), y, 22, SKYBLUE);

    if (totalRanking == 0) {
        desenharTextoCentralizado("Nenhuma pontuação registrada ainda.", y + 60, 20, GRAY);
        return;
    }

    for (int i = 0; i < totalRanking; i++) {
        Color cor; // pinta de dourado a linha do recorde que o jogador acabou de fazer
        if (i == posicaoNova)
            cor = GOLD;
        else
            cor = WHITE;

        desenharTextoCentralizado(TextFormat("%2d.  %-*s  %6d", i + 1, TAM_NOME, ranking[i].nome, ranking[i].pontos),
                                  y + 35 + i * 30, 22, cor);
    }
}

void desenharTelaNome(void) {
    BeginDrawing();

    ClearBackground(BLACK);

    desenharTextoCentralizado("NOVO RECORDE!", 120, 44, GOLD);
    desenharTextoCentralizado(TextFormat("Pontos: %d", pontos), 190, 28, WHITE);
    desenharTextoCentralizado("Digite seu nome:", 270, 24, SKYBLUE);

    // monta a caixinha "[ nome___ ]" preenchendo o espaço vazio com espaços
    char campo[TAM_NOME + 1];
    memset(campo, ' ', TAM_NOME);
    campo[TAM_NOME] = '\0';
    memcpy(campo, nomeDigitado, tamNome);

    // faz o tracinho '_' piscar no final do nome enquanto digita
    if (tamNome < TAM_NOME && ((int)(GetTime() * 2.0)) % 2 == 0)
        campo[tamNome] = '_';

    desenharTextoCentralizado(TextFormat("[ %s ]", campo), 320, 32, GREEN);

    desenharTextoCentralizado("ENTER = confirmar | ESC = não salvar", 420, 20, GRAY);

    EndDrawing();
}

void desenharTelaFinal(void) {
    BeginDrawing();

    ClearBackground(BLACK);

    desenharTextoCentralizado("GAME OVER!", 50, 40, RED);

    desenharTextoCentralizado(TextFormat("Fase %d | Pontos: %d", fase, pontos), 110, 26, GOLD);

    desenharTabelaRanking(165);

    if (erroSalvarRanking)
        desenharTextoCentralizado("Não foi possível salvar o ranking.txt", 530, 18, RED);

    desenharTextoCentralizado("R = jogar de novo | ESC = menu", 580, 20, SKYBLUE);

    EndDrawing();
}

void desenharTelaRanking(void) {
    BeginDrawing();

    ClearBackground(BLACK);

    desenharTextoCentralizado("RANKING", 50, 40, SKYBLUE);

    desenharTabelaRanking(165);

    desenharTextoCentralizado("ESC = voltar ao menu", 580, 20, SKYBLUE);

    EndDrawing();
}

//           _._     _,-'""`-._
//          (,-.`._,'(       |\`-/|
//               `-.-' \ )-`( , o o)        MENU -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
//                     `-    \`_`"'-

void desenharMenuInicial(void) {
    BeginDrawing();

    ClearBackground(BLACK);

    desenharTextoCentralizado("Tower Defense", 40, 48, SKYBLUE);

    // centraliza o castelo no meio da tela e desenha a graminha verde logo embaixo dele
    int tamCastelo = 34;
    int larguraCastelo = medirTexto("[_]--'--[_]", tamCastelo);
    int casteloX = (WIDTH - larguraCastelo) / 2;
    int casteloY = 115;
    desenharCasteloTam(casteloX, casteloY, tamCastelo, SKYBLUE);

    desenharTextoCentralizado("~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~", casteloY + 6 * tamCastelo, 24, GREEN);

    desenharTextoCentralizado("Trabalho de LP1", 380, 20, WHITE);
    desenharTextoCentralizado("Aqua, Amandio e João Ricardo.", 408, 20, WHITE);

    // faz o texto piscar usando o tempo do jogo
    if (((int)(GetTime() * 2.0)) % 2 == 0)
        desenharTextoCentralizado("Pressione ENTER para iniciar", 480, 28, GREEN);

    desenharTextoCentralizado("TAB para ranking | ESC para sair", 550, 20, GRAY);

    EndDrawing();
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                        TAGY-ATUALIZAÇÃO JOGO
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

//Comeca a prox fase
void proximaFase(void) {
    fase++;
    criados = 0;
    tempoCriacao = 0;
    memset(inimigos, 0, sizeof(inimigos));
    memset(projeteis, 0, sizeof(projeteis));
    carregarMapaDaFase(fase, false);
}

// vê se o jogador clicou em algum botão do painel ou no mapa
void tratarCliques(void) {
    // se tá no modo de escolher lugar no mapa (construir ou evoluir torre)
    if (modoCompra != -1) {
        // ESC ou botão direito cancela e volta ao normal
        if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            modoCompra = -1;
            return;
        }

        int mouseX, mouseY;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && PosicaoDoMouse(&mouseX, &mouseY)) {
            if (modoCompra == 0) {
                int vagaX, vagaY;
                if (encontrarPosicaoValidaTorre(mouseX, mouseY, &vagaX, &vagaY))
                    colocarTorre(vagaX, vagaY);
            } else {
                int idxTorre;
                if (encontrarTorreParaEvoluir(mouseX, mouseY, modoCompra, &idxTorre))
                    evoluirTorre(idxTorre);
            }
        }

        return;
    }

    // fora do modo de compra, só interessa clique esquerdo nos botões da interface
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return;

    Vector2 mouse = GetMousePosition();

    if (CheckCollisionPointRec(mouse, botaoClique)) {
        ganharMoedas();
    } else if (CheckCollisionPointRec(mouse, botaoUpClique) && podeComprarUpClique()) {
        comprarUpClique();
    } else if (CheckCollisionPointRec(mouse, botaoGerador) && podeComprarGerador()) {
        comprarGerador();
    } else if (CheckCollisionPointRec(mouse, botaoTorre) && podeComprarTorre()) {
        modoCompra = 0; // ativa o modo de escolher onde botar a torre no mapa
    } else if (CheckCollisionPointRec(mouse, botaoEvoluir1) && podeEvoluirPara(1)) {
        modoCompra = 1; // ativa o modo de escolher qual torre evoluir pra ☦
    } else if (CheckCollisionPointRec(mouse, botaoEvoluir2) && podeEvoluirPara(2)) {
        modoCompra = 2; // ativa o modo de escolher qual torre evoluir pra ☬
    }
}

// roda todo frame enquanto o jogo está ativo, controla o tempo de nascer inimigos e de andar
void atualizarJogo(float delta) {
    tratarCliques();

    // soma as moedas automáticas dos geradores
    moedas += rendaPorSegundo * delta;

    atualizarEfeitosMorte(delta);

    if (entradaX == -1 || entradaY == -1)
        return;

    // controla o cronômetro pra nascer um novo inimigo (fica mais rápido conforme a fase sobe, até o mínimo de 1.2s)
    float intervaloSpawn = fmaxf(1.2f, INTERVALO_CRIACAO - (fase - 1) * 0.40f);
    tempoCriacao += delta;
    if (tempoCriacao >= intervaloSpawn && criados < MAX_INIMIGOS) {
        criarInimigo();
        tempoCriacao = 0;
    }

    moverInimigos(delta);
    atacarComTorres(delta);
    atualizarProjeteis(delta);

    // atingiu a meta de abates da fase: avança pra próxima
    if (pontos >= rankingNecessarioFase(fase)) {
        proximaFase();
    }
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                              TAGY-MAIN
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

int main(void) {
    InitWindow(WIDTH, HEIGHT, "oieee");
    SetTargetFPS(60);

    SetExitKey(KEY_NULL); // desliga o fechamento automático no ESC pra poder usar o ESC nos menus

    carregarFonte();
    monstruarioTiposInimigos();
    monstruarioTiposTorre();

    carregarMapaDaFase(fase, true);
    carregarRanking();

    Tela telaAtual = TELA_MENU;
    bool sair = false;

    // loop principal do jogo: roda 60 vezes por segundo até o jogador fechar a janela ou apertar ESC no menu
    while (!sair && !WindowShouldClose()) {

        switch (telaAtual) {

        case TELA_MENU:
            desenharMenuInicial();

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
                reiniciarJogo();
                telaAtual = TELA_JOGO;
            } else if (IsKeyPressed(KEY_TAB)) {
                posicaoNova = -1;
                telaAtual = TELA_RANKING;
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                sair = true;
            }
            break;

        case TELA_JOGO:
            atualizarJogo(GetFrameTime());
            desenharJogo();

            if (jogoTerminou())
                telaAtual = fimDePartida();
            break;

        case TELA_NOME:
            lerNomeDigitado();
            desenharTelaNome();

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
                confirmarNome();
                telaAtual = TELA_FINAL;
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                telaAtual = TELA_FINAL;
            }
            break;

        case TELA_FINAL:
            desenharTelaFinal();

            if (IsKeyPressed(KEY_R)) {
                reiniciarJogo();
                telaAtual = TELA_JOGO;
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                telaAtual = TELA_MENU;
            }
            break;

        case TELA_RANKING:
            desenharTelaRanking();

            if (IsKeyPressed(KEY_ESCAPE))
                telaAtual = TELA_MENU;
            break;
        }
    }

    liberarMapa();
    descarregarFonte();
    CloseWindow();
    return 0;
}//eh o fim