#ifndef ECONOMIA_H
#define ECONOMIA_H

#include "tipos.h"

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                TAGY-ECONOMIA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

extern float moedas;
extern int moedasPorClique;
extern int custoUpClique;
extern float rendaPorSegundo;
extern int custoGerador;

// um vetor com TODOS os locais de gerador do mapa (preenchido em carregarGeradores)
extern Gerador geradores[MAX_GERADORES];
extern int totalGeradores;          // quantos locais de gerador existem no mapa
extern int geradoresComprados;      // quantos já foram comprados

void carregarGeradores(void);
void ganharMoedas(void);
bool podeComprarUpClique(void);
void comprarUpClique(void);
bool temLocalGerador(void);
bool temGeradorEm(int x, int y);
bool podeComprarGerador(void);
void comprarGerador(void);

#endif