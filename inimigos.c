#include "inimigos.h"
#include "mapa.h"
#include "jogo.h"
#include <math.h>

//+++++++++++++
//inimigos
//+++++++++++++

Inimigo inimigos[MAX_INIMIGOS];
int criados = 0;                 // quantas posições do vetor de inimigos já foram usadas

TipoInimigo tiposInimigo[TIPOS_INIMIGOS];
EfeitoMorte efeitosMorte[MAX_EFEITOS];
float tempoCriacao = 0;          // cronômetro pra saber quando nasce o próximo inimigo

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

// faz nascer o próximo inimigo na entrada do caminho (reaproveitando posições de quem já morreu)
void criarInimigo(void) {
    if (entradaX == -1 || entradaY == -1)
        return;

    // procura um espaço livre no vetor (de algum inimigo que já morreu ou entrou no castelo)
    int indice = -1;
    for (int i = 0; i < criados; i++) {
        if (!inimigos[i].ativo) {
            indice = i;
            break;
        }
    }

    // se todos os já criados ainda estão vivos, pega a próxima posição nova do vetor
    if (indice == -1) {
        if (criados >= MAX_INIMIGOS)
            return;
        indice = criados;
        criados++;
    }

    int tipo = sorteiaTipo();

    inimigos[indice].x = entradaX;
    inimigos[indice].y = entradaY;
    inimigos[indice].anteriorX = -1; // -1 porque acabou de nascer e ainda não veio de lugar nenhum
    inimigos[indice].anteriorY = -1;
    inimigos[indice].passos = 0;
    inimigos[indice].tipo = tipo;
    inimigos[indice].vida = (int)ceilf(vidaDaFase(fase) * tiposInimigo[tipo].multiplicador_de_vida);
    inimigos[indice].tempoMovimento = 0;
    inimigos[indice].ativo = true;
}

// anda uma graminha com cada inimigo vivo; fica mais rápido a cada fase (+15% por fase)
// delta = tempo em segundos que passou desde o último frame
void moverInimigos(float delta) {
    if (mapa == NULL)
        return;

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
                                         // simbolo  cor         vida base  velo base  grana             libera  variante
    tiposInimigo[0] = (TipoInimigo) { "♘", RED,        1.0f, 0.30f, MOEDAS_POR_ABATE, 1, 50 }; // Cavalo (Normal)
    tiposInimigo[1] = (TipoInimigo) { "♙", ORANGE,     0.5f, 0.18f, MOEDAS_POR_ABATE, 2, 36 }; // Peao (rapido)
    tiposInimigo[2] = (TipoInimigo) { "♚", MAROON,     3.0f, 0.62f, MOEDAS_POR_ABATE, 4, 58 }; // Rei (tank)
    tiposInimigo[3] = (TipoInimigo) { "♥", DARKPURPLE, 5.0f, 0.82f, MOEDAS_POR_ABATE, 7, 58 }; // Copas_Queen (Boss)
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