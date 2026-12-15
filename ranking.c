#include "ranking.h"
#include "jogo.h"
#include <stdio.h>
#include <string.h>

//           _._     _,-'""`-._
//          (,-.`._,'(       |\`-/|
//               `-.-' \ )-`( , o o)        RANKING -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
//                     `-    \`_`"'-

//ranking sera lido quando o programa for bootado.
EntradaRanking ranking[MAX_RANKING];
int totalRanking = 0;            // quantos nomes já estão salvos no ranking
int posicaoNova = -1;            // onde a partida atual entrou no ranking (-1 = nao entrou)
bool erroSalvarRanking = false;  // true se nao deu pra escrever o arquivo

// nome sendo digitado na TELA_NOME
char nomeDigitado[TAM_NOME + 1];
int tamNome = 0;                 // quantas letras já foram digitadas

bool carregarRanking(void) {
    totalRanking = 0;

    FILE *arq = fopen(ARQUIVO_RANKING, "r");
    if (arq == NULL)
        return false;

    char linha[128];
    while (totalRanking < MAX_RANKING && fgets(linha, sizeof(linha), arq) != NULL) {
        int pontosLidos;
        int inicioNome = 0; // posição na linha onde começa o nome depois dos pontos

        linha[strcspn(linha, "\r\n")] = '\0';

        // lê os pontos e usa %n pra descobrir em qual letra começa o nome do jogador
        if (sscanf(linha, "%d %n", &pontosLidos, &inicioNome) < 1 || inicioNome == 0 || pontosLidos < 0)
            continue;

        EntradaRanking nova;
        nova.pontos = pontosLidos;
        strncpy(nova.nome, &linha[inicioNome], TAM_NOME);
        nova.nome[TAM_NOME] = '\0';
        if (nova.nome[0] == '\0')
            strcpy(nova.nome, "Anonimo");

        // encaixa na ordem do maior pro menor (empurrando os menores pra baixo)
        int i = totalRanking;
        while (i > 0 && ranking[i - 1].pontos < nova.pontos) {
            ranking[i] = ranking[i - 1];
            i--;
        }
        ranking[i] = nova;
        totalRanking++;
    }

    bool erroLeitura = ferror(arq) != 0;
    fclose(arq);
    return !erroLeitura;
}

bool salvarRanking(void) {
    FILE *arq = fopen(ARQUIVO_RANKING, "w");
    if (arq == NULL)
        return false;

    for (int i = 0; i < totalRanking; i++) {
        // verifica se a escrita falhou (ex: disco cheio ou permissão negada)
        if (fprintf(arq, "%d %s\n", ranking[i].pontos, ranking[i].nome) < 0) {
            fclose(arq);
            return false;
        }
    }

    if (fclose(arq) != 0)
        return false;

    return true;
}

bool entraNoRanking(int pts) {
    if (pts <= 0)
        return false;

    // entra se ainda não tem 10 pessoas no ranking OU se bateu a pontuação do 10º colocado
    return totalRanking < MAX_RANKING || pts > ranking[totalRanking - 1].pontos;
}

void inserirNoRanking(const char *nome, int pts) {
    // acha a posição certa onde essa pontuação deve ficar
    int pos = 0;
    while (pos < totalRanking && ranking[pos].pontos >= pts)
        pos++;

    int fim;
    if (totalRanking < MAX_RANKING)
        fim = totalRanking;
    else
        fim = MAX_RANKING - 1;

    // empurra quem ficou atrás uma posição pra baixo pra abrir espaço
    for (int i = fim; i > pos; i--)
        ranking[i] = ranking[i - 1];

    strncpy(ranking[pos].nome, nome, TAM_NOME);
    ranking[pos].nome[TAM_NOME] = '\0';
    ranking[pos].pontos = pts;

    if (totalRanking < MAX_RANKING)
        totalRanking++;

    posicaoNova = pos;
    erroSalvarRanking = !salvarRanking();
}

void iniciarEntradaNome(void) {
    nomeDigitado[0] = '\0';
    tamNome = 0;

    // limpa teclas que ficaram apertadas antes de abrir a tela de nome
    while (GetCharPressed() > 0) { }
}

void lerNomeDigitado(void) {
    int tecla;
    // pega cada letra digitada no teclado (ignora espaço se for a primeira letra)
    while ((tecla = GetCharPressed()) > 0) {
        if (tecla >= 32 && tecla <= 126 && tamNome < TAM_NOME && !(tecla == ' ' && tamNome == 0)) {
            nomeDigitado[tamNome++] = (char)tecla;
            nomeDigitado[tamNome] = '\0';
        }
    }

    // apaga a última letra se apertar Backspace
    if (IsKeyPressed(KEY_BACKSPACE) && tamNome > 0)
        nomeDigitado[--tamNome] = '\0';
}

void confirmarNome(void) {
    if (tamNome > 0)
        inserirNoRanking(nomeDigitado, pontos);
    else
        inserirNoRanking("Anonimo", pontos);
}