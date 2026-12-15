#ifndef RANKING_H
#define RANKING_H

#include "tipos.h"

//           _._     _,-'""`-._
//          (,-.`._,'(       |\`-/|
//               `-.-' \ )-`( , o o)        RANKING -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
//                     `-    \`_`"'-

extern EntradaRanking ranking[MAX_RANKING];
extern int totalRanking;            // quantos nomes já estão salvos no ranking
extern int posicaoNova;            // onde a partida atual entrou no ranking (-1 = nao entrou)
extern bool erroSalvarRanking;  // true se nao deu pra escrever o arquivo

// nome sendo digitado na TELA_NOME
extern char nomeDigitado[TAM_NOME + 1];
extern int tamNome;                 // quantas letras já foram digitadas

bool carregarRanking(void);
bool salvarRanking(void);
bool entraNoRanking(int pts);
void inserirNoRanking(const char *nome, int pts);
void iniciarEntradaNome(void);
void lerNomeDigitado(void);
void confirmarNome(void);

#endif