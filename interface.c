#include "interface.h"
#include "fonte.h"
#include "mapa.h"
#include "inimigos.h"
#include "economia.h"
#include "torres.h"
#include "ranking.h"
#include "jogo.h"
#include <string.h>
#include <math.h>

// áreas dos botões (preenchidas dentro de desenharBotaoLargura)
Rectangle botaoClique, botaoUpClique, botaoGerador, botaoTorre, botaoEvoluir1, botaoEvoluir2;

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

// desenha o contorno colorido no bloco (x, y) onde a torre vai ser colocada ou evoluída
void desenharBordaTorre(int x, int y, Color cor) {
    Rectangle bordaTorre = {
        (float)(ORIGEM_X + x * espacMapa),
        (float)(ORIGEM_Y + y * espacMapa),
        espacMapa,
        espacMapa
    };
    DrawRectangleLinesEx(bordaTorre, 2.0f, cor);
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
        if (encontrarPosicaoValidaTorre(mouseX, mouseY, &vagaX, &vagaY))
            desenharBordaTorre(vagaX, vagaY, GREEN);
        else
            desenharBordaTorre(mouseX, mouseY, RED);
    } else if ((modoCompra == 1 || modoCompra == 2) && PosicaoDoMouse(&mouseX, &mouseY)) {
        int idxAlvo;
        if (encontrarTorreParaEvoluir(mouseX, mouseY, modoCompra, &idxAlvo))
            desenharBordaTorre(torres[idxAlvo].x, torres[idxAlvo].y, GREEN);
        else if (indiceTorreEm(mouseX, mouseY) != -1)
            desenharBordaTorre(mouseX, mouseY, RED);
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
    memset(meio, ' ', CONTADOR_LARGURA);
    meio[0] = '|';
    meio[CONTADOR_LARGURA - 1] = '|';
    meio[CONTADOR_LARGURA] = '\0';

    int interno = CONTADOR_LARGURA - 2; // espaço que sobra dentro da caixinha tirando as duas bordas '|'
    int tamanhoTexto = (int)strlen(texto);
    if (tamanhoTexto > interno)
        tamanhoTexto = interno;

    // copia o texto bem no centro da linha do meio
    int inicio = 1 + (interno - tamanhoTexto) / 2;
    memcpy(&meio[inicio], texto, (size_t)tamanhoTexto);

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

    // mede 10 caracteres juntos pra já incluir o espaçamento entre letras e não invadir o painel direito
    int espacoDisponivel = (PAINEL_X - 25) - ORIGEM_X;
    int larguraChars = (espacoDisponivel * 10) / (medirTexto("==========", FONT_MENU) + 1);
    if (larguraChars > 127)
        larguraChars = 127;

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
        desenharTexto("Clique num terreno livre para a torre (ESC ou dir. cancela)",
                      ORIGEM_X, yAviso, FONT_MENU, SKYBLUE);
    } else if (modoCompra == 1 || modoCompra == 2) {
        desenharTexto(TextFormat("Clique numa torre %s para evoluir (ESC ou dir. cancela)", tiposTorre[modoCompra - 1].simbolo),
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
    memcpy(campo, nomeDigitado, (size_t)tamNome);

    // faz o tracinho '_' piscar no final do nome enquanto digita
    bool cursorVisivel = ((int)(GetTime() * 2.0)) % 2 == 0;
    if (tamNome < TAM_NOME && cursorVisivel)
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

    desenharTextoCentralizado("TERMINAL TEXT TOWERS", 40, 48, SKYBLUE);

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
    bool textoVisivel = ((int)(GetTime() * 2.0)) % 2 == 0;
    if (textoVisivel)
        desenharTextoCentralizado("Pressione ENTER para iniciar", 480, 28, GREEN);

    desenharTextoCentralizado("TAB para ranking | ESC para sair", 550, 20, GRAY);

    EndDrawing();
}