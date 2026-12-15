#include "jogo.h"
#include "mapa.h"
#include "inimigos.h"
#include "economia.h"
#include "torres.h"
#include "ranking.h"
#include "interface.h"
#include <string.h>
#include <math.h>

//+++++++++++++
//pontuações gerais
//+++++++++++++
int fase = FASE;
int vidas = VIDAS_INICIAIS;
int pontos = 0; // pontuacao da partida (somada por meio de PONTOS_POR_ABATE a cada inimigo morto.)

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
    if (tempoCriacao >= intervaloSpawn) {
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