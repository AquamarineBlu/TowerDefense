#include "economia.h"
#include "mapa.h"
#include <math.h>

//+++++++++++++
//economia
//+++++++++++++

float moedas = MOEDAS_INICIAIS;
int moedasPorClique = MOEDAS_POR_CLIQUE;
int custoUpClique = CUSTO_INICIAL_UP_CLIQUE;
float rendaPorSegundo = 0;
int custoGerador = CUSTO_INICIAL_GERADOR;

// um vetor com TODOS os locais de gerador do mapa (preenchido em carregarGeradores)
Gerador geradores[MAX_GERADORES];
int totalGeradores = 0;          // quantos locais de gerador existem no mapa
int geradoresComprados = 0;      // quantos já foram comprados

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                                TAGY-ECONOMIA
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// lê o mapa UMA vez e guarda todos os locais de gerador no vetor geradores
// a ordem é de cima pra baixo, da esquerda pra direita
void carregarGeradores(void) {
    totalGeradores = 0;
    if (mapa == NULL)
        return;

    for (int y = 0; y < alturaMapa; y++) {
        for (int x = 0; x < larguraMapa; x++) {
            if (mapa[y][x] == 3 && totalGeradores < MAX_GERADORES) {
                geradores[totalGeradores] = (Gerador){ x, y };
                totalGeradores++;
            }
        }
    }

    // se trocou pra um mapa com menos lugares de gerador, ajusta o contador pra não passar do limite
    if (geradoresComprados > totalGeradores)
        geradoresComprados = totalGeradores;
}

// botão de clique
void ganharMoedas(void) {
    moedas += moedasPorClique;
}

// ve se tem moeda pra comprar o upgrade de clique
bool podeComprarUpClique(void) {
    return moedas >= custoUpClique;
}

// aumenta quanto cada clique dá (não aparece no mapa)
void comprarUpClique(void) {
    if (!podeComprarUpClique())
        return;

    moedas -= custoUpClique;
    moedasPorClique = (int)ceilf(moedasPorClique * MULT_GANHO_UP_CLIQUE);
    custoUpClique = (int)ceilf(custoUpClique * MULT_CUSTO_UP_CLIQUE);
}

// ve ainda sobrou algum local de gerador livre no mapa
bool temLocalGerador(void) {
    return geradoresComprados < totalGeradores;
}

// serve pra saber se já tem um gerador comprado naquele "+"
// (usado pra desenhar o ♗ no lugar do +)
// só olha até geradoresComprados porque o resto do vetor ainda não foi comprado
bool temGeradorEm(int x, int y) {
    for (int i = 0; i < geradoresComprados && i < totalGeradores; i++) {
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
    if (!podeComprarGerador())
        return;

    geradoresComprados++;
    moedas -= custoGerador;
    rendaPorSegundo += RENDA_GERADOR;
    custoGerador = (int)ceilf(custoGerador * MULT_CUSTO_GERADOR);
}