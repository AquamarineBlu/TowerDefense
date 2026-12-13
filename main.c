#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

//// Todas as cores são escritas em letra maiúscula a partir da própria lib. Se você
// quiser mudar é só inventar uma cor legal e escrever, tem várias variantes maneiras
// tipo SKYBLUE 

// Organizei de forma que seja fácil de encontrar as coisas: em cima tá o que é necessário pro resto
// das funções rodarem, como mapa e fonte; mais pra baixo vão ficando as coisas mais chatas,
// como a atualização de frames

// largura e altura do mapa
#define MAX_LARGURA 24
#define MAX_ALTURA 14

// espaçamento do mapa
#define ESPAC_MAPA 26

// onde começa o mapa
#define ORIGEM_X 35
#define ORIGEM_Y 110

// tamanho da tela
#define WIDTH 1060
#define HEIGHT 650

// tamanho das fontes
#define FONT_MAP 18
#define TAM_ATLAS 72
// tamanho em que cada letra é gerada na memória. Precisa ser >= ao maior tamanho que você
// desenha (a torre/inimigo usa 68), senão o raylib estica a imagem e fica borrado

// botões direitos
#define FONT_MENU 18         // tamanho da letra do painel
#define ALTURA_LINHA 18      // distância entre as linhas de texto

#define PAINEL_X 810         // onde começa o painel (coluna da direita)
#define PAINEL_Y 30          // topo do painel
#define PAINEL_FIM 610       // base do painel

#define CONTADOR_LARGURA 21  // largura dos contadores em caracteres (use sempre ímpar porque a borda alterna entre espaço e traço)
#define ESPACO_CONTADORES 8  // espaço entre um contador e o próximo
#define SEPARACAO 50         // espaço entre o último contador e o primeiro botão
#define BOTAO_LARGURA 21     // largura dos botões em caracteres
#define QTD_BOTOES 3

// inimigos

#define MAX_INIMIGOS 100
#define MAX_CAMINHO 400              // quantas graminhas o caminho pode ter
#define INTERVALO_CRIACAO 3.0f       // segundos entre o nascimento de um inimigo e o próximo
    // segundos que o inimigo leva para andar uma graminha (coloquei no tipo de inimigos)

#define VIDAS_INICIAIS 100
#define TIPOS_INIMIGOS 4
#define INIMIGOS_BASE 3     //Inimigos = base + fase * por fase
#define INIMIGOS_POR_FASE 2
#define VIDA_BASE 1        // a vida fica base+fase * por fase (a fase 1 tem 3 de vida)
#define VIDA_POR_FASE 2

// animação de morte
#define MAX_EFEITOS 40
#define TEMPO_QUADRO_MORTE 0.09f     // quanto tempo fica cada símbolo da explosão

// economia (mexa aqui pra balancear o jogo)
#define MOEDAS_INICIAIS 10
#define MOEDAS_POR_CLIQUE 1          // quanto o botão de clique dá
           // quanto cada inimigo morto dá (coloquei no tipo de inimigos)
#define MAX_GERADORES 20             // limite do vetor (na prática o limite é a quantidade de "3" no mapa)
#define CUSTO_INICIAL_GERADOR 20
#define RENDA_GERADOR 1.5f           // moedas por segundo que cada gerador dá
#define MULT_CUSTO_GERADOR 1.55f     // a cada compra o próximo gerador custa isso vezes mais

// torres
#define MAX_TORRES 20
#define MAX_PROJETEIS 50
#define CUSTO_INICIAL_TORRE 25
#define MULT_CUSTO_TORRE 1.25f       // a cada compra a próxima torre custa isso vezes mais
#define ALCANCE_TORRE 4.0f           // alcance em blocos(graminhas)
#define INTERVALO_ATAQUE 0.5f        // segundos entre um tiro e o próximo
#define VELOCIDADE_PROJETIL 12.0f    // blocos por segundo

// pontuacao & ranking
#define PONTOS_POR_ABATE 10          // quanto cada inimigo soma na pontuaçao
#define MAX_RANKING 10               // quantas pontuaçoes o ranking guarda
#define TAM_NOME 12                  // maximo de letras do nome
#define ARQUIVO_RANKING "ranking.txt" // arquivo de ranking
 
// uma posição da graminha do mapa
typedef struct {
    int x;
    int y;
} Posicao;

typedef struct {
    int indice;   // em qual posição da lista "caminho" o inimigo está agora
    int vida;
    int tipo; // indice na tabela de inimigos
    float intervalo_movimento; // movimento propio desse inimigo
    bool ativo;
} Inimigo;

typedef struct {
    const char *simbolo;
    int codepoint;
    Color cor;
    float multiplicador_de_vida; // Multiplica isso pela vida da fase
    float intervalo_mov; //tempo p andar
    int recompensa; //Grana quando morre
    int desbloqueia_em; //quando comeca a aparecer
} TipoInimigo;



//  animação de explosão quando o inimigo morre
typedef struct {
    int x;
    int y;
    float tempo;
    int passo;    // qual símbolo da sequência ✱✦✶✫ tá aparecendo agora
    bool ativo;
} EfeitoMorte;

// um local de gerador do mapa (um "3")
typedef struct {
    int x;
    int y;
} Gerador;

// uma torre construída no mapa
typedef struct {
    int x;
    int y;
    float tempoAtaque;   // quanto tempo passou desde o último tiro
} Torre;


typedef struct {
    float x;
    float y;
    int alvo;     // índice do inimigo no vetor "inimigos"
    bool ativo;
} Projetil;

typedef struct{
    char nome[TAM_NOME + 1]; // +1 pro null
    int pontos;
}EntradaRanking;

//tipos de tela que vao aparecer. da pra adicionar mais se precisar.
typedef enum{
    TELA_MENU,
    TELA_JOGO,
    TELA_NOME,
    TELA_FINAL,
    TELA_RANKING
}Tela;

// mapa: 0 = livre, 1 = caminho, 2 = base, 3 = local de gerador
// ele começa vazio e é preenchido a partir do mapa.txt
int **mapa = NULL;
int larguraMapa = 0;
int alturaMapa = 0;
bool mapaOk = false;

// um vetor com todas as graminhas do caminho
Posicao caminho[MAX_CAMINHO];
int tamanhoCaminho = 0;

// um vetor com todos os inimigos
Inimigo inimigos[MAX_INIMIGOS];
int criados = 0;   // quantos inimigos já nasceram (não é quantos estão vivos)

//Vetor com os tipos dos inimigos
TipoInimigo tiposInimigo[TIPOS_INIMIGOS];


EfeitoMorte efeitosMorte[MAX_EFEITOS];

float tempoCriacao = 0;
float tempoMovimento = 0;

//Criando o sistema de fases
int fase = 1;

float moedas = MOEDAS_INICIAIS;
float rendaPorSegundo = 0;
int custoGerador = CUSTO_INICIAL_GERADOR;

// um vetor com TODOS os locais de gerador do mapa (preenchido  em carregarGeradores)
Gerador geradores[MAX_GERADORES];
int totalGeradores = 0;       // quantos locais de gerador existem no mapa
int geradoresComprados = 0;   // quantos já foram comprados


// torres e tiros
Torre torres[MAX_TORRES];
int totalTorres = 0;          // quantas torres já foram colocadas
Projetil projeteis[MAX_PROJETEIS];
int custoTorre = CUSTO_INICIAL_TORRE;
bool aguardandoTorre = false; // true = o jogador clicou em comprar e agora precisa escolher onde colocar

int vidas = VIDAS_INICIAIS;
int eliminados = 0;
//adicionando estruturas para pontos!
int pontos = 0; //pontuacao da partida (somada por meio de PONTOS_POR_ABATE a cada inimigo morto.)

//ranking sera lido quando o programa for bootado.
EntradaRanking ranking[MAX_RANKING];
int totalRanking = 0;
int posicaoNova = -1;            // onde a partida atual entrou no ranking (-1 = nao entrou)
bool erroSalvarRanking = false;  // true se nao deu pra escrever o arquivo
 
// nome sendo digitado na TELA_NOME
char nomeDigitado[TAM_NOME + 1];
int tamNome = 0;

// áreas dos botões (preenchidas dentro de desenharBotao)
Rectangle botaoClique, botaoGerador, botaoTorre;


//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                  FONTE
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// !!IMPORTANTE: apenas use fontes monoespaçadas senão quebra as artes do jogo
Font fonte;
bool fonteCarregada = false;

// Tenta carregar uma fonte monoespaçada. Se nenhuma for encontrada ele usa a fonte padrão do raylib (que não é monoespaçada).
// Para usar uma fonte própria, coloque um "fonte.ttf" na pasta do jogo.
// Você pode colocar acentos no texto!!!

void carregarFonte(void) {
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
        { 0x2600, 0x26FF },  // símbolos diversos (♖ ♟ ☀ ☠ ♥ ...)
        { 0x2700, 0x27BF }   // dingbats (✔ ✖ ✦ ...)
    };
    int qtdFaixas = sizeof(faixas) / sizeof(faixas[0]);


    static int codepoints[1024];
    int totalCodepoints = 0;
    for (int f = 0; f < qtdFaixas; f++) {
        for (int c = faixas[f][0]; c <= faixas[f][1]; c++)
            codepoints[totalCodepoints++] = c;
    }

    fonte = GetFontDefault();

    for (int i = 0; i < total; i++) {
        if (!FileExists(candidatos[i]))
            continue;

        Font f = LoadFontEx(candidatos[i], TAM_ATLAS, codepoints, totalCodepoints);

        if (f.texture.id != 0 && f.texture.id != GetFontDefault().texture.id) {
            fonte = f;
            fonteCarregada = true;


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

// desenha um único símbolo Unicode espelhado horizontalmente (ex: 0x2658 = ♘ virado para a direita)
void desenharSimboloEspelhado(int codepoint, float x, float y, float tamanho, Color cor) {
    int index = GetGlyphIndex(fonte, codepoint);
    GlyphInfo glyph = fonte.glyphs[index];
    Rectangle srcRec = fonte.recs[index];

    float escala = tamanho / (float)fonte.baseSize;
    srcRec.width = -srcRec.width;

    Rectangle destRec = {
        x + glyph.offsetX * escala,
        y + glyph.offsetY * escala,
        fabsf(srcRec.width) * escala,
        srcRec.height * escala
    };

    DrawTexturePro(fonte.texture, srcRec, destRec, (Vector2){ 0, 0 }, 0.0f, cor);
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                  MAPA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
void liberarMapa(){
    if (mapa == NULL){
        return;
    }
    for (int y = 0; y<alturaMapa; y++){
        free(mapa[y]);
    }
    free(mapa);

    mapa = NULL;
    alturaMapa = 0;
    larguraMapa = 0;
}


bool carregarMapa(const char *nomeArquivo) {
    liberarMapa();

    //onde ta o erro em overeregeeenering

    FILE *arquivo = fopen(nomeArquivo, "r");

    if (arquivo == NULL)
        return false;

    char linha[512];
    alturaMapa = 0;
    larguraMapa = 0;

    while(fgets(linha, sizeof(linha), arquivo) != NULL && alturaMapa < MAX_ALTURA) {
        int tamanho = strcspn(linha, "\r\n"); //Descobrir o tamanho e tirar o n

        if (tamanho == 0){ //linhas vazias
            continue;
        }
        if (tamanho >MAX_LARGURA){
            tamanho = MAX_LARGURA;
        }
        if (tamanho > larguraMapa){
            larguraMapa = tamanho;
        }
        alturaMapa++;
    }

    if (alturaMapa == 0){
        fclose(arquivo);
        return false;
    }

    mapa = calloc(alturaMapa, sizeof(int *));
    if (mapa != NULL){
        for (int y = 0; y < alturaMapa; y++){
            mapa[y] = calloc(larguraMapa, sizeof(int));
            if (mapa[y] == NULL){
                liberarMapa();
                break;
            }
        }
    }
    if (mapa == NULL){
        fclose(arquivo);
        return false;
    }

    rewind(arquivo);
    int y = 0;
    while ( y<alturaMapa && fgets(linha, sizeof(linha), arquivo) != NULL){
        int tamanho = strcspn(linha, "\r\n");

        if (tamanho == 0){
            continue;
        }
        if (tamanho > larguraMapa){
            tamanho = larguraMapa;
        }

        for (int x = 0; x < tamanho; x++){
            mapa[y][x] = linha[x] - '0';
        
        }
        y++;
    }
    fclose(arquivo);
    return true;
}

// coloca as posições no vetor do caminho
// é chamado por criarCaminho
void adicionarPosicao(int x, int y) {
    // tamanhoCaminho é a quantia atual de posições que já foram adicionadas no vetor "caminho"
    if (tamanhoCaminho >= MAX_CAMINHO)
        return;

    caminho[tamanhoCaminho].x = x;
    caminho[tamanhoCaminho].y = y;
    tamanhoCaminho++;
}

// Lê a matriz do mapa e monta a lista "caminho":
// acha o primeiro 1 (a entrada) e vai seguindo os 1 vizinhos até chegar no 2 (castelo)
void criarCaminho(void) {
    // cria uma matriz preenchida de falses; toda vez que uma graminha for colocada
    // vira true pra garantir que o caminho não se repita
    bool visitado[MAX_ALTURA][MAX_LARGURA] = {false};

    int inicioX = -1, inicioY = -1;

    tamanhoCaminho = 0;

    // procura a entrada, que é o primeiro 1 que aparecer lendo o mapa de cima pra baixo
    for (int y = 0; y < alturaMapa && inicioX == -1; y++) {
        for (int x = 0; x < larguraMapa; x++) {
            if (mapa[y][x] == 1) {
                inicioX = x;
                inicioY = y;
                break;
            }
        }
    }

    if (inicioX == -1)
        return; // mapa sem caminho

    int cx = inicioX;
    int cy = inicioY;

    // a ordem de preferência do caminho dos inimigos: direita, baixo, esquerda, cima
    int dx[4] = {1, 0, -1, 0};
    int dy[4] = {0, 1, 0, -1};

    while (cx != -1) {
        adicionarPosicao(cx, cy);  // coloca no caminho
        visitado[cy][cx] = true;   // marca que essa graminha já foi usada

        if (mapa[cy][cx] == 2) // chegou no castelo
            break;

        int proxX = -1, proxY = -1;

        // primeiro: se o castelo estiver do lado, vai nele
        for (int d = 0; d < 4; d++) {
            int nx = cx + dx[d];
            int ny = cy + dy[d];

            if (nx >= 0 && nx < larguraMapa && ny >= 0 && ny < alturaMapa &&
                !visitado[ny][nx] && mapa[ny][nx] == 2) {
                proxX = nx;
                proxY = ny;
                break;
            }
        }

        // senão: vai na próxima graminha do caminho que ainda não visitou
        if (proxX == -1) {
            for (int d = 0; d < 4; d++) {
                int nx = cx + dx[d];
                int ny = cy + dy[d];

                if (nx >= 0 && nx < larguraMapa && ny >= 0 && ny < alturaMapa &&
                    !visitado[ny][nx] && mapa[ny][nx] == 1) {
                    proxX = nx;
                    proxY = ny;
                    break;
                }
            }
        }

        // se não achou ninguém, proxX continua -1 e o while termina
        cx = proxX;
        cy = proxY;
    }
}

// lê o mapa UMA vez e guarda todos os locais de gerador no vetor geradores
// a ordem é de cima pra baixo, da esquerda pra direita
void carregarGeradores(void) {
    totalGeradores = 0;

    for (int y = 0; y < alturaMapa; y++) {
        for (int x = 0; x < larguraMapa; x++) {
            if (mapa[y][x] == 3 && totalGeradores < MAX_GERADORES) {
                geradores[totalGeradores] = (Gerador){ x, y };
                totalGeradores++;
            }
        }
    }
}

// descobre em qual posição do mapa o mouse está
// devolve false se o mouse estiver fora do mapa
bool PosicaoDoMouse(int *x, int *y) {
    Vector2 mouse = GetMousePosition();

    // esse floorf é porque o int traduz -0.5 pra 0 fazendo ler algo fora do mapa como se estivesse no mapa, o floorf faz o -0.5 virar -1.
    int cx = (int)floorf((mouse.x - ORIGEM_X) / ESPAC_MAPA);
    int cy = (int)floorf((mouse.y - ORIGEM_Y) / ESPAC_MAPA);

    if (cx < 0 || cx >= larguraMapa || cy < 0 || cy >= alturaMapa)
        return false;

    *x = cx;
    *y = cy;
    return true;
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                  INIMIGOS
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// Calculo de inimigos por fase
int inimigosDaFase(int fase) {
    int n = INIMIGOS_BASE + fase * INIMIGOS_POR_FASE;
    if (n > MAX_INIMIGOS) {
        return MAX_INIMIGOS;
    } else {
        return n;
    }
}

//calcula a vida dos inimigos na fase
int vidaDaFase (int fase) {
    return VIDA_BASE + fase * VIDA_POR_FASE;
}

// Escolhe aleatorio um tipo (tem q ser dos disponiveis)
int sorteiaTipo() {
    int disponiveis[TIPOS_INIMIGOS];
    int quantidade = 0;

    for (int i = 0; i < TIPOS_INIMIGOS; i++) {
        if (tiposInimigo[i].desbloqueia_em <= fase) {
            disponiveis[quantidade++] = i;
        }
    }
    return disponiveis[GetRandomValue(0, quantidade - 1)]; //Raylib tira um aleatorio ai
}




// faz nascer o próximo inimigo na entrada do caminho
void criarInimigo(void) {
    if (criados >= inimigosDaFase(fase)) {
        return;
    }

    int tipo = sorteiaTipo();

    inimigos[criados].indice = 0;          // começa na primeira graminha do caminho
    inimigos[criados].tipo = tipo;
    inimigos[criados].vida = (int)ceilf(vidaDaFase(fase) * tiposInimigo[tipo].multiplicador_de_vida); // arredonda pra cime e vira int
    inimigos[criados].intervalo_movimento = 0;
    inimigos[criados].ativo = true;

    criados++;
}

// anda uma graminha com cada inimigo vivo; se chegar no castelo, ataca e some
void moverInimigos(float delta) {
    for (int i = 0; i < criados; i++) {
        if (!inimigos[i].ativo)
            continue;

        float intervalo = tiposInimigo[inimigos[i].tipo].intervalo_mov;

        inimigos[i].intervalo_movimento += delta;
    if (inimigos[i].intervalo_movimento < intervalo) {
        continue; // Ainda nao anda
    }
    inimigos[i].intervalo_movimento -= intervalo;

    inimigos[i].indice++;

        // verifica se ele tá no castelo e tira 1 de vida
        if (inimigos[i].indice >= tamanhoCaminho - 1) {
            inimigos[i].ativo = false;
            vidas-=inimigos[i].vida;
        }
    }
}

// só serve pra saber se o jogo foi vencido, pode ignorar
bool existemInimigos(void) {
    for (int i = 0; i < criados; i++) {
        if (inimigos[i].ativo)
            return true;
    }

    return false;
}

// serve pra saber se tem algum inimigo aí pra não desenhar a graminha debaixo dele
bool temInimigoEm(int x, int y) {
    for (int i = 0; i < criados; i++) {
        if (!inimigos[i].ativo)
            continue;

        // em qual posição do vetor "caminho" o inimigo está agora
        Posicao p = caminho[inimigos[i].indice];

        if (p.x == x && p.y == y)
            return true;
    }

    return false;
}

//Declara quais sao os tipos de inimigos
void monstruarioTiposInimigos() {
                                         // simbolo         codigo      cor              vida base              velo base         grana           libera
    tiposInimigo[0] = (TipoInimigo) { "♘", 0x2658, RED, 1.0f, 0.45f, 5, 1};//Cavalo(Normal)
    tiposInimigo[1] = (TipoInimigo) { "♟", 0x265F, ORANGE, 0.5f, 0.25f, 5, 2};//peao(rapido)
    tiposInimigo[2] = (TipoInimigo) { "♚", 0x265A, MAROON, 3.0f, 0.90F, 15, 4}; // Rei (tank)
    tiposInimigo[3] = (TipoInimigo) { "♥", 0x2665, DARKPURPLE, 5.0f, 1.20f, 40, 7};//Copas_Queen(Boss)
}

// abre uma animaçãozinha de morte onde o inimigo morreu
void criarEfeitoMorte(int x, int y) {
    for (int i = 0; i < MAX_EFEITOS; i++) {
        if (!efeitosMorte[i].ativo) {
            efeitosMorte[i] = (EfeitoMorte){ x, y, 0.0f, 0, true };
            return;
        }
    }
}

// avança os quadros da animação de morte e desliga quando acaba a sequência
void atualizarEfeitosMorte(float delta) {
    for (int i = 0; i < MAX_EFEITOS; i++) {
        if (!efeitosMorte[i].ativo)
            continue;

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
//                                                  ECONOMIA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// botão de clique
void ganharMoedas(void) {
    moedas += MOEDAS_POR_CLIQUE;
}

// ve ainda sobrou algum local de gerador livre no mapa
bool temLocalGerador(void) {
    return geradoresComprados < totalGeradores;
}

// serve pra saber se já tem um gerador comprado naquele "+"
// (usado pra desenhar o G no lugar do +)
// só olha até geradoresComprados porque o resto do vetor ainda não foi comprado
bool temGeradorEm(int x, int y) {
    for (int i = 0; i < geradoresComprados; i++) {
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
    // sem lugar livre no mapa ou sem moedas = não compra (e não gasta nada)
    if (!podeComprarGerador())
        return;

    // o local geradores[geradoresComprados] passa a contar como comprado
    geradoresComprados++;

    moedas -= custoGerador;
    rendaPorSegundo += RENDA_GERADOR;

    // ceilf arredonda pra cima, então o preço sempre sobe pelo menos 1
    custoGerador = (int)ceilf(custoGerador * MULT_CUSTO_GERADOR);
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                  TORRES
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// precisa de moedas e de espaço no vetor de torres
bool podeComprarTorre(void) {
    return moedas >= custoTorre && totalTorres < MAX_TORRES;
}

// já tem torre nessa graminha?
bool temTorreEm(int x, int y) {
    for (int i = 0; i < totalTorres; i++) {
        if (torres[i].x == x && torres[i].y == y)
            return true;
    }

    return false;
}

// verifica se tá tentando colocar a torre em um espaço livre "0" e que ainda não tenha outra torre
bool podeColocarTorre(int x, int y) {
    return mapa[y][x] == 0 && !temTorreEm(x, y);
}

// coloca a torre no lugar escolhido e só agora cobra as moedas
void colocarTorre(int x, int y) {
    if (!podeColocarTorre(x, y) || !podeComprarTorre())
        return;

    torres[totalTorres] = (Torre){ x, y, 0 };
    totalTorres++;

    moedas -= custoTorre;

    //o ceil é pra pegar o teto(o maior valor e não ficar um número quebrado)
    custoTorre = (int)ceilf(custoTorre * MULT_CUSTO_TORRE);

    aguardandoTorre = false;
}

//é chamado por atacarComTorres
// cria um tiro saindo da torre em direção ao inimigo
void criarProjetil(int torre, int alvo) {
    for (int i = 0; i < MAX_PROJETEIS; i++) {
        if (!projeteis[i].ativo) {
            projeteis[i].x = (float)torres[torre].x;
            projeteis[i].y = (float)torres[torre].y;
            projeteis[i].alvo = alvo;
            projeteis[i].ativo = true;
            return;
        }
    }
}

// cada torre espera o tempo de recarga e atira no primeiro inimigo que estiver no alcance
// (o primeiro do vetor é sempre o que nasceu antes, ou seja, o mais perto do castelo)
void atacarComTorres(float delta) {
    for (int i = 0; i < totalTorres; i++) {
        torres[i].tempoAtaque += delta;

        //gera um intervalo entre um ataque e outro, toda vez que o loop passar por aqui vai se perguntar se já tá na hora de atacar de novo
        if (torres[i].tempoAtaque < INTERVALO_ATAQUE)
            continue;

        int melhor = -1;

        for (int j = 0; j < criados; j++) {
            if (!inimigos[j].ativo)
                continue;

          //lembrando que esse indice é justamente pra informar em que ponto do caminho está
            Posicao p = caminho[inimigos[j].indice];

            //isso aqui aprendemos em calculo vetorial
            float dx = (float)(p.x - torres[i].x);
            float dy = (float)(p.y - torres[i].y);

            // faz um teorema de pitágoras pra saber se tem distancia o suficiente pra alcançar o alvo
            if (dx * dx + dy * dy <= ALCANCE_TORRE * ALCANCE_TORRE) {
                if (melhor == -1 || inimigos[j].indice > inimigos[melhor].indice) {
                    melhor = j;
                }
            }
        }
        if (melhor != -1) {
            criarProjetil(i, melhor);
            torres[i].tempoAtaque = 0;
        }
    }
}

// anda com os tiros em direção ao inimigo; quando chega, tira 1 de vida dele
void atualizarProjeteis(float delta) {
    for (int i = 0; i < MAX_PROJETEIS; i++) {
        if (!projeteis[i].ativo)
            continue;

        int alvo = projeteis[i].alvo;

        // o alvo já morreu (ou chegou no castelo) enquanto o tiro voava
        if (!inimigos[alvo].ativo) {
            projeteis[i].ativo = false;
            continue;
        }

        //gera um novo struct de posicao pra ver onde tem que atacar, que é justamente a graminha do caminho que o inimigo tá
        Posicao destino = caminho[inimigos[alvo].indice];

        float dx = destino.x - projeteis[i].x;
        float dy = destino.y - projeteis[i].y;
        float distancia = sqrtf(dx * dx + dy * dy);//sqrtf == raiz quadrada, coisa de teorema de pitagoras de novo
        float passo = VELOCIDADE_PROJETIL * delta; // quanto o tiro anda neste frame

        // se a distancia(entre torre e projetil) é menor ou igual ao passo quer dizer que a bala acertou
        if (distancia <= passo) {
            inimigos[alvo].vida--;

            if (inimigos[alvo].vida <= 0) {
                inimigos[alvo].ativo = false;
                eliminados++;
                pontos += PONTOS_POR_ABATE; // double points bonus ducks
                moedas += tiposInimigo[inimigos[alvo].tipo].recompensa;
                criarEfeitoMorte(destino.x, destino.y); // primeiro o inimigo some, depois toca a animação ali
            }

            projeteis[i].ativo = false;
            continue;
        }

        projeteis[i].x += (dx / distancia) * passo; //a divisão pela distancia serve pra normalizar o vetor
        projeteis[i].y += (dy / distancia) * passo;
    }
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                            DESENHAR DESENHOS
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

// o castelo no tamanho usado dentro do mapa
void desenharCastelo(int x, int y, Color cor) {
    desenharCasteloTam(x, y, FONT_MAP, cor);
}

void desenharMapa() {
    bool casteloDesenhado = false;

    for (int y = 0; y < alturaMapa; y++) {
        for (int x = 0; x < larguraMapa; x++) {

            int variante = 0;

            const char *simbolo = " ";
            Color cor = DARKGRAY;  // só uma cor temporária pra caso dê algum erro

            int pixelX = ORIGEM_X + x * ESPAC_MAPA;
            int pixelY = ORIGEM_Y + y * ESPAC_MAPA;

            if (mapa[y][x] == 1) {
                simbolo = "~";
                cor = GREEN;
            } else if (mapa[y][x] == 2) {
                if (!casteloDesenhado) {
                    desenharCastelo(pixelX, pixelY - (FONT_MAP * 3), BLUE);
                    casteloDesenhado = true;
                }
                continue;
            } else if (mapa[y][x] == 3) {
                // lugar de gerador: "+" enquanto está vazio, "G" depois de comprado
                if (temGeradorEm(x, y)) {
                    simbolo = "♗";
                    cor = GOLD;
                    variante = 30;
                } else {
                    simbolo = "+";
                    cor = PINK;
                }
            } else if (temTorreEm(x, y)) {
                // troque o "T" por qualquer outro caractere pra mudar a cara da torre
                simbolo = "♖";
                cor = SKYBLUE;
                variante = 30;
            }

            // se tem inimigo nessa graminha, não desenha a graminha no chão
            // (o inimigo é desenhado depois, em desenharInimigos)
            if (temInimigoEm(x, y))
                continue;

            desenharTexto(simbolo, pixelX, pixelY, FONT_MAP + variante, cor);
        }
    }

    // enquanto o jogador escolhe onde colocar a torre aparece o quadrado com duas corzinhas:
    // verde = pode colocar, vermelho = não pode
    int mx, my;
    if (aguardandoTorre && PosicaoDoMouse(&mx, &my)) {
        Rectangle graminha = {(float)(ORIGEM_X + mx * ESPAC_MAPA),(float)(ORIGEM_Y + my * ESPAC_MAPA),ESPAC_MAPA,ESPAC_MAPA};
        DrawRectangleLinesEx(graminha, 2.0f, podeColocarTorre(mx, my) ? GREEN : RED);
    }
}

void desenharInimigos(void) {
    int variante = 50;
    int tamanho = FONT_MAP + variante;
    int reduzir = tamanho / 2 - ESPAC_MAPA;

    for (int i = 0; i < criados; i++) {
        if (!inimigos[i].ativo)
            continue;

        TipoInimigo *t = &tiposInimigo[inimigos[i].tipo];

        // pega a graminha onde o inimigo está e converte pra pixels, igual o mapa
        int idx = inimigos[i].indice;
        Posicao p = caminho[idx];

        float pixelX = (float)(ORIGEM_X + p.x * ESPAC_MAPA - reduzir);
        float pixelY = (float)(ORIGEM_Y + p.y * ESPAC_MAPA - reduzir - ESPAC_MAPA);

        bool indoParaEsquerda = false;
        if (idx + 1 < tamanhoCaminho) {
            indoParaEsquerda = (caminho[idx + 1].x < p.x);
            //ele está indo para a esquerda se a posição x atual for maior que a próxima
        }

        if (indoParaEsquerda) {
            desenharTexto(t->simbolo, (int)pixelX, (int)pixelY, tamanho, t->cor);
        } else {
            desenharSimboloEspelhado(t->codepoint, pixelX, pixelY, (float)tamanho, t->cor);
        }
    }
}

void desenharProjeteis(void) {
    for (int i = 0; i < MAX_PROJETEIS; i++) {
        if (!projeteis[i].ativo)
            continue;

        desenharTexto("*",ORIGEM_X + (int)(projeteis[i].x * ESPAC_MAPA),ORIGEM_Y + (int)(projeteis[i].y * ESPAC_MAPA),FONT_MAP, YELLOW);
    }
}

// desenha a sequência ✱✦✶✫ onde o inimigo morreu
void desenharEfeitosMorte(void) {
    const char *quadros[4] = { "✱", "✦", "✶", "✫" };
    int tamanho = FONT_MAP + 14;
    int deslocamento = (tamanho - ESPAC_MAPA) / 2;

    for (int i = 0; i < MAX_EFEITOS; i++) {
        if (!efeitosMorte[i].ativo)
            continue;

        int pixelX = ORIGEM_X + efeitosMorte[i].x * ESPAC_MAPA - deslocamento;
        int pixelY = ORIGEM_Y + efeitosMorte[i].y * ESPAC_MAPA - deslocamento;

        desenharTexto(quadros[efeitosMorte[i].passo], pixelX, pixelY, tamanho, ORANGE);
    }
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                              HUD
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// Retorna a altura usada, para empilhar o próximo logo abaixo.
// (leia desenharContador primeiro e depois volte pra desenharContadores)
int desenharContador(int x, int y, const char *texto, Color cor) {
    char borda[CONTADOR_LARGURA + 1]; // esse +1 é só pra caber o \0
    char meio[CONTADOR_LARGURA + 1];

    // a borda alterna entre traço e espaço
    for (int i = 0; i < CONTADOR_LARGURA; i++)
        borda[i] = (i % 2 == 0) ? '-' : ' ';
    borda[CONTADOR_LARGURA] = '\0';

    // o meio é só espaço com uma barra em cada ponta
    for (int i = 0; i < CONTADOR_LARGURA; i++)
        meio[i] = ' ';
    meio[0] = '|';
    meio[CONTADOR_LARGURA - 1] = '|';
    meio[CONTADOR_LARGURA] = '\0';

    int interno = CONTADOR_LARGURA - 2; // o espaço onde o texto vai ficar
    int tamanhoTexto = (int)strlen(texto);
    if (tamanhoTexto > interno)
        tamanhoTexto = interno;
    int inicio = 1 + (interno - tamanhoTexto) / 2; // esse 1 pula a primeira barra

    // coloca o texto dentro da linha do meio, começando no ponto que deixa ele centralizado
    memcpy(&meio[inicio], texto, tamanhoTexto);

    // desenha a caixa
    desenharTexto(borda, x, y, FONT_MENU, cor);
    desenharTexto(meio, x, y + ALTURA_LINHA, FONT_MENU, cor);
    desenharTexto(borda, x, y + 2 * ALTURA_LINHA, FONT_MENU, cor);

    // retorna o tamanho da caixa + o espaço pro próximo
    return 3 * ALTURA_LINHA + ESPACO_CONTADORES;
}

// Desenha os 4 contadores e devolve o y logo abaixo do último
int desenharContadores(void) {
    int y = PAINEL_Y; // onde começa o painel

    // as vidas nunca aparecem negativas
    int vidasMostradas = (vidas > 0) ? vidas : 0;

    // vidas, moedas, moedas por segundo, inimigos
    // (TextFormat vem da lib e retorna uma string)
    y += desenharContador(PAINEL_X, y, TextFormat("Vidas: %d", vidasMostradas), PINK);

    // (int) corta a parte decimal em vez de arredondar, assim o número na tela
    // nunca promete uma moeda que você ainda não tem (ex: 19.7 aparece como 19, e não 20)
    y += desenharContador(PAINEL_X, y, TextFormat("Moedas: %d", (int)moedas), GOLD);
    y += desenharContador(PAINEL_X, y, TextFormat("+%.1f moedas/seg", rendaPorSegundo), GOLD);

    // criados = quantos inimigos já apareceram até agora
    y += desenharContador(PAINEL_X, y, TextFormat("Fase %d: %d/%d", fase, criados, inimigosDaFase(fase)), WHITE);

    // retira o espaço em branco do último contador pra que depois possa ser somado o espaço contador -> botão
    return y - ESPACO_CONTADORES;
}

// Guarda a área do botão em "area" para usar na lógica depois
// "disponivel" = false deixa o botão cinza e sem reação ao mouse
void desenharBotao(int x, int y, int linhas, const char *texto, Color cor, bool disponivel, Rectangle *area) {
    char borda[BOTAO_LARGURA + 1];
    char meio[BOTAO_LARGURA + 1];
    char textoLinha[BOTAO_LARGURA + 1];

    // "+===================+"
    for (int i = 0; i < BOTAO_LARGURA; i++)
        borda[i] = '=';
    borda[0] = '+';
    borda[BOTAO_LARGURA - 1] = '+';
    borda[BOTAO_LARGURA] = '\0';

    // "|                   |"
    for (int i = 0; i < BOTAO_LARGURA; i++)
        meio[i] = ' ';
    meio[0] = '|';
    meio[BOTAO_LARGURA - 1] = '|';
    meio[BOTAO_LARGURA] = '\0';

    // linha do texto, centralizada
    strcpy(textoLinha, meio);
    int interno = BOTAO_LARGURA - 2; // espaço interno
    int tamanhoTexto = (int)strlen(texto);
    if (tamanhoTexto > interno)
        tamanhoTexto = interno;
    int inicio = 1 + (interno - tamanhoTexto) / 2;
    memcpy(&textoLinha[inicio], texto, tamanhoTexto);

    // mede o tamanho do botão em pixels
    int larguraBotao = medirTexto(borda, FONT_MENU);

    // area é um retângulo passado por ponteiro que é definido agora
    // x e y é de onde o retângulo começa a ser desenhado
    *area = (Rectangle){ (float)x, (float)y, (float)larguraBotao, (float)(linhas * ALTURA_LINHA) };

    // botão indisponível fica cinza e não reage ao mouse
    Color corTexto = disponivel ? cor : GRAY;

    // muda de cor enquanto está sendo clicado (só se estiver disponível)
    bool apertado = disponivel && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), *area);

    if (apertado) {
        DrawRectangleRec(*area, cor);
        corTexto = BLACK;
    }

    // tudo a partir daqui é pra imprimir o botão
    int linhaTexto = linhas / 2;
    for (int i = 0; i < linhas; i++) {
        const char *conteudo = meio;

        if (i == 0 || i == linhas - 1)
            conteudo = borda;
        else if (i == linhaTexto)
            conteudo = textoLinha;

        desenharTexto(conteudo, x, y + i * ALTURA_LINHA, FONT_MENU, corTexto);
    }
}

void desenharBotoes(int yInicio) {
    int alturaTotal = PAINEL_FIM - yInicio;
    int gapMinimo = 10; // gap mínimo entre botões
    int linhas = (alturaTotal - (QTD_BOTOES - 1) * gapMinimo) / QTD_BOTOES / ALTURA_LINHA; // qtd de linhas de cada botão
    int gap = (alturaTotal - QTD_BOTOES * linhas * ALTURA_LINHA) / (QTD_BOTOES - 1);       // tamanho real do gap

    int passo = linhas * ALTURA_LINHA + gap; // o espaço em y de um botão pro outro
    int y = yInicio;

    // --- Clique ---
    // botaoClique é uma variável global do tipo Rectangle (raylib) criada lá em cima
    desenharBotao(PAINEL_X, y, linhas, TextFormat("CLIQUE: +%d MOEDAS", MOEDAS_POR_CLIQUE), SKYBLUE, true, &botaoClique);
    y += passo;

    // --- Gerador ---
    // O botão fica cinza quando falta moeda OU lugar.
    // O texto "LOTADO" aparece só quando o problema é falta de lugar, não de moedas.
    const char *textoGerador;
    if (temLocalGerador()) {
        textoGerador = TextFormat("GERADOR: %d", custoGerador);
    } else {
        textoGerador = "GERADOR: LOTADO";
    }

    desenharBotao(PAINEL_X, y, linhas, textoGerador, SKYBLUE, podeComprarGerador(), &botaoGerador);
    y += passo;

    // --- Torre ---
    // Fica cinza quando falta moeda ou quando já tem o máximo de torres.
    // Enquanto o jogador escolhe o lugar, o botão avisa pra clicar no mapa.
    const char *textoTorre;
    if (aguardandoTorre) {
        textoTorre = "CLIQUE NO MAPA";
    } else if (totalTorres >= MAX_TORRES) {
        textoTorre = "TORRE: LOTADO";
    } else {
        textoTorre = TextFormat("TORRE: %d", custoTorre);
    }

    desenharBotao(PAINEL_X, y, linhas, textoTorre, SKYBLUE, aguardandoTorre || podeComprarTorre(), &botaoTorre);
}


//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                FIM DE JOGO
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// verifica se acabaram as vidas
bool jogoPerdido(void) {
    return vidas <= 0;
}

// verifica se o jogo chegou ao fim
bool jogoTerminou(void) {
    return jogoPerdido();
}

// volta tudo para o estado inicial (apertando R na tela final)
void reiniciarJogo(void) {
    memset(inimigos, 0, sizeof(inimigos)); // apaga os inimigos
    memset(torres, 0, sizeof(torres));     // apaga as torres
    memset(projeteis, 0, sizeof(projeteis)); // apaga os tiros
    memset(efeitosMorte, 0, sizeof(efeitosMorte)); // limpa qualquer animação de morte que sobrou

    criados = 0;
    eliminados = 0;
    vidas = VIDAS_INICIAIS;

    // economia volta pro começo também
    pontos = 0;
    moedas = MOEDAS_INICIAIS;
    rendaPorSegundo = 0;
    custoGerador = CUSTO_INICIAL_GERADOR;

    // todos os locais de gerador voltam a ficar livres
    geradoresComprados = 0;

    // torres também
    totalTorres = 0;
    custoTorre = CUSTO_INICIAL_TORRE;
    aguardandoTorre = false;

    tempoCriacao = 0;
    fase = 1;
}

//           _._     _,-'""`-._
//          (,-.`._,'(       |\`-/|
//               `-.-' \ )-`( , o o)        RANKING -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
//                     `-    \`_`"'-

// funcao pra ler ranking.txt. Cada linha é "pontos nome" (ex: "150 Ana"). Se o arquivo ainda nao existe
// (primeira vez que o jogo roda) o ranking só começa vazio
void carregarRanking(void) {
    totalRanking = 0;
 
    FILE *arq = fopen(ARQUIVO_RANKING, "r");
    if (arq == NULL)
        return;
 
    char linha[128];
    while (totalRanking < MAX_RANKING && fgets(linha, sizeof(linha), arq) != NULL) {
        int p, inicio = 0;
 
        // tira o \n e \r do final
        linha[strcspn(linha, "\r\n")] = '\0';
 
       
        if (sscanf(linha, "%d %n", &p, &inicio) < 1 || inicio == 0 || p < 0)
            continue; // linha estragada, ignora
 
        EntradaRanking nova;
        nova.pontos = p;
        strncpy(nova.nome, &linha[inicio], TAM_NOME);
        nova.nome[TAM_NOME] = '\0';
        if (nova.nome[0] == '\0')
            strcpy(nova.nome, "Anonimo"); 
 
        // insertion sort: empurra pra frente quem tem menos pontos, assim o arquivo
        // continua certo mesmo se alguém editar ele na mão fora de ordem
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
 
// escreve o ranking inteiro no arquivo (sobrescreve o anterior). Devolve false se não conseguiu abrir
bool salvarRanking(void) {
    FILE *arq = fopen(ARQUIVO_RANKING, "w");
    if (arq == NULL)
        return false;
 
    for (int i = 0; i < totalRanking; i++)
        fprintf(arq, "%d %s\n", ranking[i].pontos, ranking[i].nome);
 
    fclose(arq);
    return true;
}
 
// a pontuação merece uma vaga? Zero ponto nunca entra; se o ranking está cheio,
// precisa ganhar do último (empate fica com quem chegou primeiro)
bool entraNoRanking(int pts) {
    if (pts <= 0)
        return false;
 
    return totalRanking < MAX_RANKING || pts > ranking[totalRanking - 1].pontos;
}
 
// coloca a pontuação na posição certa, joga o último pra fora se estava cheio e salva no arquivo
void inserirNoRanking(const char *nome, int pts) {
    // acha o primeiro que tem MENOS pontos: é ali que a nova entra (empates ficam atrás de quem já estava)
    int pos = 0;
    while (pos < totalRanking && ranking[pos].pontos >= pts)
        pos++;
 
    // abre espaço puxando todo mundo uma casa pra baixo (se estava cheio o último some)
    int fim = (totalRanking < MAX_RANKING) ? totalRanking : MAX_RANKING - 1;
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
 
// prepara a tela de digitar o nome: campo vazio e sem teclas sobrando do jogo
void iniciarEntradaNome(void) {
    nomeDigitado[0] = '\0';
    tamNome = 0;
 
    // GetCharPressed guarda as letras digitadas numa fila, então esvazia ela pra
    // não aparecerem no nome teclas que o jogador apertou durante a partida
    while (GetCharPressed() > 0) { }
}
 
// chamado todo frame na TELA_NOME: adiciona as letras digitadas e apaga com backspace
void lerNomeDigitado(void) {
    int c;
    while ((c = GetCharPressed()) > 0) {
        // só caracteres ASCII visíveis (o arquivo fica simples), sem espaço no começo
        if (c >= 32 && c <= 126 && tamNome < TAM_NOME && !(c == ' ' && tamNome == 0)) {
            nomeDigitado[tamNome++] = (char)c;
            nomeDigitado[tamNome] = '\0';
        }
    }
 
    if (IsKeyPressed(KEY_BACKSPACE) && tamNome > 0)
        nomeDigitado[--tamNome] = '\0';
}
 
// o jogador apertou ENTER: grava a pontuação com o nome digitado (vazio vira "Anonimo")
void confirmarNome(void) {
    inserirNoRanking(tamNome > 0 ? nomeDigitado : "Anonimo", pontos);
}
 
// chamado uma vez quando a partida acaba: decide se pede o nome ou vai direto pro fim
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
//                                      COLOCAR AS COISAS NA TELA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

void desenharTitulo(void) {
    const char *titulo = "PROTEJA O CASTELO";
    int tamTitulo = 30;
    int larguraTitulo = medirTexto(titulo, tamTitulo);

    // centralizado na área do mapa (à esquerda do painel)
    desenharTexto(titulo, (PAINEL_X - larguraTitulo) / 2, 35, tamTitulo, SKYBLUE);
}

//desenhar pontos
void desenharPontos(void) {
    const char *texto = TextFormat("Pontos: %d", pontos);
    desenharTexto(texto, (PAINEL_X - medirTexto(texto, 20)) / 2, 72, 20, GOLD);
}


// a tela do jogo rodando
void desenharJogo(void) {
    BeginDrawing();

    // talvez dê pra mudar isso depois e fazer um background legal
    ClearBackground(BLACK);

    desenharTitulo();
    desenharPontos();

    // contadores e botões
    int fimContadores = desenharContadores();
    desenharBotoes(fimContadores + SEPARACAO);

    // mapa
    if (mapaOk) {
        desenharMapa();
        desenharInimigos();
        desenharProjeteis();
        desenharEfeitosMorte();
    } else {
        desenharTexto("Erro: nao encontrei o mapa.txt", ORIGEM_X, ORIGEM_Y, 24, RED);
    }

    // aviso embaixo do mapa enquanto o jogador está escolhendo onde colocar a torre
    if (aguardandoTorre)
        desenharTexto("Escolha um terreno livre para a torre (ESC ou botão direito cancela)",
                      ORIGEM_X, ORIGEM_Y + alturaMapa * ESPAC_MAPA + 20, FONT_MENU, SKYBLUE);

    EndDrawing();
}

// escreve um texto centralizado na tela inteira, na altura y
void desenharTextoCentralizado(const char *texto, int y, int tamanho, Color cor) {
    int largura = medirTexto(texto, tamanho);
    desenharTexto(texto, (WIDTH - largura) / 2, y, tamanho, cor);
}

// desenha o cabeçalho e as linhas do ranking, centralizado, a partir da altura y
// a fonte é monoespaçada, então %-*s e %6d deixam as colunas alinhadas
void desenharTabelaRanking(int y) {
    desenharTextoCentralizado(TextFormat("%-3s  %-*s  %6s", "#", TAM_NOME, "NOME", "PONTOS"), y, 22, SKYBLUE);
 
    if (totalRanking == 0) {
        desenharTextoCentralizado("Nenhuma pontuação registrada ainda.", y + 60, 20, GRAY);
        return;
    }
 
    for (int i = 0; i < totalRanking; i++) {
        // a linha da partida que acabou de terminar fica dourada
        Color cor = (i == posicaoNova) ? GOLD : WHITE;
        desenharTextoCentralizado(TextFormat("%2d.  %-*s  %6d", i + 1, TAM_NOME, ranking[i].nome, ranking[i].pontos),
                                  y + 35 + i * 30, 22, cor);
    }
}
 
// a tela de digitar o nome (só aparece quando a pontuação entrou no ranking)
void desenharTelaNome(void) {
    BeginDrawing();
 
    ClearBackground(BLACK);
 
    desenharTextoCentralizado("NOVO RECORDE!", 120, 44, GOLD);
    desenharTextoCentralizado(TextFormat("Pontos: %d", pontos), 190, 28, WHITE);
    desenharTextoCentralizado("Digite seu nome:", 270, 24, SKYBLUE);
 
    // o campo tem sempre TAM_NOME espaços, assim ele não "pula" de lugar a cada letra
    char campo[TAM_NOME + 1];
    memset(campo, ' ', TAM_NOME);
    campo[TAM_NOME] = '\0';
    memcpy(campo, nomeDigitado, tamNome);
 
    // cursor "_" piscando logo depois da última letra (some quando o nome está cheio)
    if (tamNome < TAM_NOME && ((int)(GetTime() * 2.0)) % 2 == 0)
        campo[tamNome] = '_';
 
    desenharTextoCentralizado(TextFormat("[ %s ]", campo), 320, 32, GREEN);
 
    desenharTextoCentralizado("ENTER = confirmar | ESC = não salvar", 420, 20, GRAY);
 
    EndDrawing();
}
 
// a tela final: vitória ou derrota, pontos e o ranking
void desenharTelaFinal(void) {
    BeginDrawing();
 
    ClearBackground(BLACK);
 

    desenharTextoCentralizado("GAME OVER!", 50, 40, RED);
 
    desenharTextoCentralizado(TextFormat("Fase %d | Pontos: %d",fase, pontos), 110, 26, GOLD);
 
    desenharTabelaRanking(165);
 
    if (erroSalvarRanking)
        desenharTextoCentralizado("Não foi possível salvar o ranking.txt", 530, 18, RED);
 
    desenharTextoCentralizado("R = jogar de novo | ESC = menu", 580, 20, SKYBLUE);
 
    EndDrawing();
}
 
// o ranking sozinho, aberto pelo menu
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

    // construindo um castelo que caiba no menu
    int tamCastelo = 34;
    int larguraCastelo = medirTexto("[_]--'--[_]", tamCastelo);
    int casteloX = (WIDTH - larguraCastelo) / 2;
    int casteloY = 115;
    desenharCasteloTam(casteloX, casteloY, tamCastelo, SKYBLUE);

    // desenhando a grama e textos menores (aqui poderia ficar os creditos.)
    desenharTextoCentralizado("~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~", casteloY + 6 * tamCastelo, 24, GREEN);

    desenharTextoCentralizado("Trabalho de LP1", 380, 20, WHITE);
    desenharTextoCentralizado("Texto aqui.", 408, 20, WHITE);

    // (int)(GetTime() * 2) % 2 alterna entre 0 e 1 2x por segundo fazendo o texto piscar
    if (((int)(GetTime() * 2.0)) % 2 == 0)
        desenharTextoCentralizado("Pressione ENTER para iniciar", 480, 28, GREEN);

    desenharTextoCentralizado("TAB para ranking | ESC para sair", 550, 20, GRAY);

    EndDrawing();
}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                          ATUALIZAÇÃO JOGO
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

//Comeca a prox fase
void proximaFase() {
    fase++;
    criados = 0;
    tempoCriacao = 0;
    memset(projeteis, 0, sizeof(projeteis)); //apagar tiros das fases anteriores
}




// vê se o jogador clicou em algum botão do painel e chama a função de cada um
// as áreas dos botões (botaoClique, botaoGerador...) são preenchidas dentro de desenharBotao
void tratarCliques(void) {
    // enquanto escolhe o lugar da torre, os cliques só valem pro mapa
    if (aguardandoTorre) {
        // ESC ou botão direito cancela (como a moeda só é cobrada ao colocar, não tem nada pra devolver)
        if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            aguardandoTorre = false;
            return;
        }

        int x, y;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && PosicaoDoMouse(&x, &y))
            colocarTorre(x, y); // se o lugar for inválido não acontece nada e continua escolhendo

        return;
    }

    // IsMouseButtonPressed é true só no frame em que apertou, então segurar o botão não compra tudo de uma vez
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return;

    Vector2 mouse = GetMousePosition();

    if (CheckCollisionPointRec(mouse, botaoClique)) {
        ganharMoedas();
    } else if (CheckCollisionPointRec(mouse, botaoGerador) && podeComprarGerador()) {
        comprarGerador();
    } else if (CheckCollisionPointRec(mouse, botaoTorre) && podeComprarTorre()) {
        aguardandoTorre = true; // agora o próximo clique no mapa coloca a torre
    }
}

// roda todo frame enquanto o jogo está ativo, controla o tempo de nascer inimigos e de andar
// delta = segundos que passaram desde o frame anterior
void atualizarJogo(float delta) {
    //vê onde o jogador clicou
    tratarCliques();

    // multiplicar por delta faz o ganho ser o mesmo em qualquer taxa de FPS
    // (ex: 1.5 moedas/seg * 0.016 seg = 0.024 moedas por frame)
    moedas += rendaPorSegundo * delta;

    atualizarEfeitosMorte(delta);

    if (tamanhoCaminho == 0)
        return;

    tempoCriacao += delta;
    if (tempoCriacao >= INTERVALO_CRIACAO && criados < inimigosDaFase(fase)) {
        criarInimigo();
        tempoCriacao = 0;
    }

    moverInimigos(delta);
    atacarComTorres(delta);     //Parametros para adaptar as acoes
    atualizarProjeteis(delta);

    if (criados >= inimigosDaFase(fase) && !existemInimigos()) {
        proximaFase();
    }


}

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                MAIN
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

int main(void) {
    InitWindow(WIDTH, HEIGHT, "oieee");
    SetTargetFPS(60);

    // Tira o padrão do esc de fechar a janela
    SetExitKey(KEY_NULL);

    carregarFonte();
    monstruarioTiposInimigos();

    mapaOk = carregarMapa("mapa.txt");
    if (mapaOk) {
        criarCaminho();      // monta o vetor do caminho que os inimigos vão seguir
        carregarGeradores(); // guarda todos os locais de gerador do mapa
    }
    
    carregarRanking(); // lê o ranking.txt (se existir) pra ter as pontuações das sessões anteriores
 
    // em qual tela o programa está. Começa no menu
    Tela telaAtual = TELA_MENU;
    bool sair = false;      // vira true quando o jogador aperta ESC no menu
 
    while (!sair && !WindowShouldClose()) {
 
        switch (telaAtual) {
 
        case TELA_MENU:
            desenharMenuInicial();
 
            // ENTER (ou ENTER do teclado numérico) começa o jogo
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
                reiniciarJogo();   // garante que tudo comece zerado
                telaAtual = TELA_JOGO;
            } else if (IsKeyPressed(KEY_TAB)) {
                posicaoNova = -1;  // nada pra destacar, não tem partida acabando de terminar
                telaAtual = TELA_RANKING;
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                // o ESC normal do raylib foi desligado no começo do main (SetExitKey(KEY_NULL)),
                // então aqui a gente fecha o jogo na mão
                sair = true;
            }
            break;
 
        case TELA_JOGO:
            // GetFrameTime devolve quantos segundos o último frame demorou
            atualizarJogo(GetFrameTime());
            desenharJogo();
 
            // fimDePartida escolhe: pede o nome (se entrou no ranking) ou vai direto pro fim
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
                telaAtual = TELA_FINAL;   // desistiu: não grava nada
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