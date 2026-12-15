#ifndef INIMIGOS_H
#define INIMIGOS_H

#include "tipos.h"

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                             TAGY-INIMIGOS
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

extern Inimigo inimigos[MAX_INIMIGOS];
extern int criados;                 // quantas posições do vetor de inimigos já foram usadas

extern TipoInimigo tiposInimigo[TIPOS_INIMIGOS];
extern EfeitoMorte efeitosMorte[MAX_EFEITOS];
extern float tempoCriacao;          // cronômetro pra saber quando nasce o próximo inimigo

int vidaDaFase(int faseAtual);
int rankingNecessarioFase(int faseAtual);
int sorteiaTipo(void);
void criarInimigo(void);
void moverInimigos(float delta);
bool temInimigoEm(int x, int y);
void monstruarioTiposInimigos(void);
void criarEfeitoMorte(int x, int y, int tipo);
void atualizarEfeitosMorte(float delta);

#endif