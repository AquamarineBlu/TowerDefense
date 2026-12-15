#include "tipos.h"
#include "fonte.h"
#include "mapa.h"
#include "inimigos.h"
#include "torres.h"
#include "ranking.h"
#include "interface.h"
#include "jogo.h"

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