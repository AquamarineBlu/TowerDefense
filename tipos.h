#ifndef TIPOS_H
#define TIPOS_H

#include "raylib.h"
#include <stdbool.h>
#include <stddef.h>

//// Todas as cores são escritas em letra maiúscula a partir da própria lib. Se você
// quiser mudar é só inventar uma cor legal e escrever, tem várias variantes maneiras
// tipo SKYBLUE

// Organizei de forma que seja fácil de encontrar as coisas: em cima tá o que é necessário pro resto
// das funções rodarem, como mapa e fonte; mais pra baixo vão ficando as coisas mais chatas,
// como a atualização de frames

//geral
#define FASE 1

// espaçamento do mapa (tamanho em pixels de cada quadradinho)
#define ESPAC_MAPA 26

// onde começa o mapa
#define ORIGEM_X 35
#define ORIGEM_Y 110

// tamanho da tela
#define WIDTH 1060
#define HEIGHT 650

// tamanho das fontes
#define FONT_MAP 18
#define TAM_ATLAS 96
// tamanho em que cada letra é gerada na memória. Precisa ser >= ao maior tamanho de qualquer caracter
// (senão o raylib estica a imagem e fica borrado)

// botões direitos
#define FONT_MENU 18         // tamanho da letra do painel
#define ALTURA_LINHA 18      // distância entre as linhas de texto

#define PAINEL_X 810         // onde começa o painel (coluna da direita)
#define PAINEL_Y 30          // topo do painel
#define PAINEL_FIM 610       // base do painel

#define CONTADOR_LARGURA 21  // largura dos contadores em caracteres (use sempre ímpar porque a borda alterna entre espaço e traço)
#define ESPACO_CONTADORES 8  // espaço entre um contador e o próximo
#define SEPARACAO 20         // espaço entre o último contador e o primeiro botão
#define BOTAO_LARGURA 21     // largura dos botões em caracteres
#define QTD_BOTOES 3

// inimigos
#define MAX_INIMIGOS 100
#define INTERVALO_CRIACAO 5.0f      // segundos entre o nascimento de um inimigo na fase 1 (diminui nas próximas)
#define VIDAS_INICIAIS 50

#define TIPOS_INIMIGOS 4
#define VIDA_BASE 2        // vida base dos inimigos (cresce junto com a fase)
#define VIDA_POR_FASE 3

// animação de impacto/explosão
#define MAX_EFEITOS 80
#define TEMPO_QUADRO_MORTE 0.09f     // quanto tempo fica cada símbolo da explosão

// economia
#define MOEDAS_INICIAIS 10
#define MOEDAS_POR_CLIQUE 1          // quanto o botão de clique dá no começo
#define CUSTO_INICIAL_UP_CLIQUE 20   // preço inicial do gerador que aumenta moedas por clique
#define MULT_GANHO_UP_CLIQUE 1.8f
#define MULT_CUSTO_UP_CLIQUE 1.5f    // a cada compra o próximo upgrade de clique custa isso vezes mais
#define MOEDAS_POR_ABATE 100         // quanto cada inimigo morto dá
#define MAX_GERADORES 50             // máximo de locais de gerador no mapa
#define CUSTO_INICIAL_GERADOR 80
#define RENDA_GERADOR 3.0f           // moedas por segundo que cada gerador dá
#define MULT_CUSTO_GERADOR 5.0f      // a cada compra o próximo gerador custa isso vezes mais

// torres
#define TIPOS_TORRE 3
#define MAX_TORRES 200
#define MAX_PROJETEIS 500
#define CUSTO_INICIAL_TORRE 120
#define MULT_CUSTO_TORRE 1.7f        // a cada compra a próxima torre custa isso vezes mais
#define CUSTO_INICIAL_EVOLUCAO_1 250 // preço inicial para evoluir ♖ -> ☦
#define CUSTO_INICIAL_EVOLUCAO_2 600 // preço inicial para evoluir ☦ -> ☬
#define MULT_CUSTO_EVOLUCAO 1.6f     // a cada evolução o próximo upgrade daquele tipo custa isso vezes mais
#define VELOCIDADE_PROJETIL 14.0f    // blocos por segundo

// pontuacao & ranking
#define PONTOS_POR_ABATE 1           // cada inimigo morto dá 1 ponto de ranking
#define MAX_RANKING 10               // quantas pontuaçoes o ranking guarda
#define TAM_NOME 12                  // maximo de letras do nome
#define ARQUIVO_RANKING "ranking.txt" // arquivo de ranking


typedef struct {
    int x;                        // coluna atual do inimigo no mapa
    int y;                        // linha atual do inimigo no mapa
    int anteriorX;                // graminha de onde acabou de vir (pra não voltar à toa e saber virar nos becos sem saída)
    int anteriorY;
    int passos;                   // quantos passos já andou (ajuda a torre a mirar em quem está mais avançado)
    int vida;
    int tipo;                     // indice na tabela de inimigos
    float tempoMovimento;         // cronômetro próprio desse inimigo pra saber quando dar o próximo passo
    bool ativo;                   // true = vivo no mapa | false = morreu ou já entrou no castelo
} Inimigo;

typedef struct {
    const char *simbolo;
    Color cor;
    float multiplicador_de_vida; // Multiplica isso pela vida da fase
    float intervalo_mov;         // tempo p andar
    int recompensa;              // Grana quando morre
    int desbloqueia_em;          // quando comeca a aparecer
    int variante;                // tamanho extra somado ao FONT_MAP
} TipoInimigo;

// animação de explosão quando o ataque da torre acerta
typedef struct {
    int x;
    int y;
    int tipo;     // qual torre atirou (define os 4 símbolos e a cor da explosão)
    float tempo;  // quanto tempo já ficou no símbolo atual
    int passo;    // qual símbolo da sequência está aparecendo agora
    bool ativo;
} EfeitoMorte;

// um local de gerador do mapa (um "3")
typedef struct {
    int x;
    int y;
} Gerador;

typedef struct {
    const char *simbolo;
    const char *simboloTiro;
    const char *explosao[4]; // os 4 símbolos da animação de explosão
    Color corTorre;
    Color corTiro;
    Color corExplosao;
    float alcance;           // distância máxima em blocos que a torre alcança
    int dano;
    float intervaloAtaque;   // tempo de espera entre um tiro e outro
    int variante;            // tamanho extra somado ao FONT_MAP
} TipoTorre;

// uma torre construída no mapa
typedef struct {
    int x;
    int y;
    int tipo;            // índice na tabela tiposTorre (0 = básica, 1 = ☦, 2 = ☬)
    float tempoAtaque;   // quanto tempo passou desde o último tiro
} Torre;

typedef struct {
    float x;      // posição do tiro (usa float pra andar suave entre os blocos)
    float y;
    int alvo;     // índice do inimigo no vetor "inimigos"
    int dano;     // o dano é copiado da torre na hora do tiro (a torre pode evoluir depois)
    int tipo;     // tipo da torre que atirou (só pra pintar o tiro da cor certa)
    bool ativo;
} Projetil;

typedef struct {
    char nome[TAM_NOME + 1]; // +1 pro null
    int pontos;
} EntradaRanking;

//tipos de tela que vao aparecer. da pra adicionar mais se precisar.
typedef enum {
    TELA_MENU,
    TELA_JOGO,
    TELA_NOME,
    TELA_FINAL,
    TELA_RANKING
} Tela;

#endif