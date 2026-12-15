#ifndef TORRES_H
#define TORRES_H

#include "tipos.h"

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                              TAGY-TORRES
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

extern TipoTorre tiposTorre[TIPOS_TORRE];
extern Torre torres[MAX_TORRES];
extern int totalTorres;             // quantas torres já foram colocadas
extern Projetil projeteis[MAX_PROJETEIS];
extern int custoTorre;
extern int custoEvolucao[TIPOS_TORRE];

// -1 = normal | 0 = colocando torre nova | 1 = evoluindo para segunda torre | 2 = evoluindo para terceira torre
extern int modoCompra;

void monstruarioTiposTorre(void);
bool podeComprarTorre(void);
int indiceTorreEm(int x, int y);
bool temTorreParaEvoluir(int tipoDestino);
bool podeEvoluirPara(int tipoDestino);
bool podeColocarTorre(int x, int y);
bool encontrarPosicaoValidaTorre(int cliqueX, int cliqueY, int *saidaX, int *saidaY);
bool encontrarTorreParaEvoluir(int cliqueX, int cliqueY, int tipoDestino, int *saidaIndice);
void colocarTorre(int x, int y);
void evoluirTorre(int indice);
void criarProjetil(int torre, int alvo);
void atacarComTorres(float delta);
void atualizarProjeteis(float delta);

#endif