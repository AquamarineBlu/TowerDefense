#ifndef MAPA_H
#define MAPA_H

#include "tipos.h"

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                TAGY-MAPA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// mapa: 0 = livre, 1 = caminho, 2 = base, 3 = local de gerador
// alocado dinamicamente a partir do mapa.txt pra você poder desenhar do tamanho que quiser
extern int **mapa;
extern int larguraMapa;
extern int alturaMapa;
extern int entradaX;               // coluna onde os inimigos nascem
extern int entradaY;               // linha onde os inimigos nascem
extern bool mapaOk;                // true se o arquivo do mapa carregou direitinho
extern float espacMapa;            // tamanho atual (em pixels) de cada quadradinho do mapa
extern int fontMap;                // tamanho atual da fonte usada nos símbolos do mapa
extern char mapaAtual[64];         // guarda o nome do arquivo de mapa carregado agora (ex: "mapa.txt")

void liberarMapa(void);
bool carregarMapa(const char *nomeArquivo);
void encontrarEntrada(void);
void obterArquivoMapaFase(int faseAtual, char *destino);
void atualizarEscalaMapa(void);
bool carregarMapaDaFase(int faseAtual, bool forcar);
bool PosicaoDoMouse(int *x, int *y);

#endif