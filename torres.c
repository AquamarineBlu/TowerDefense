#include "torres.h"
#include "mapa.h"
#include "economia.h"
#include "inimigos.h"
#include "jogo.h"
#include <math.h>
#include <limits.h>

//+++++++++++++
//torres e tiros
//+++++++++++++

TipoTorre tiposTorre[TIPOS_TORRE];
Torre torres[MAX_TORRES];
int totalTorres = 0;             // quantas torres já foram colocadas
Projetil projeteis[MAX_PROJETEIS];
int custoTorre = CUSTO_INICIAL_TORRE;
int custoEvolucao[TIPOS_TORRE] = { 0, CUSTO_INICIAL_EVOLUCAO_1, CUSTO_INICIAL_EVOLUCAO_2 };

// -1 = normal | 0 = colocando torre nova | 1 = evoluindo para segunda torre | 2 = evoluindo para terceira torre
int modoCompra = -1;

//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･
//                                              TAGY-TORRES
//°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･°❀⋆.ೃ࿔*:･

// declara os tipos de torre, o tamanho (variante), a bala e a animação de explosão de cada uma
void monstruarioTiposTorre(void) {
    tiposTorre[0] = (TipoTorre) {
        "♖", "*", { "✱", "✦", "✶", "✫" },
        SKYBLUE, YELLOW, ORANGE,
        4.0f, 1, 0.50f, 30
    }; // Básica

    tiposTorre[1] = (TipoTorre) {
        "☦", "✖", { "✜", "✝", "✞", "✟" },
        LIME, LIME, GREEN,
        5.5f, 2, 0.45f, 38
    }; // Evolução 1

    tiposTorre[2] = (TipoTorre) {
        "☬", "✿", { "✼", "✽", "✾", "❀" },
        MAGENTA, MAGENTA, PINK,
        7.0f, 4, 0.40f, 44
    }; // Evolução 2
}

// precisa de moedas e de espaço no vetor de torres
bool podeComprarTorre(void) {
    return moedas >= custoTorre && totalTorres < MAX_TORRES;
}

// devolve o índice da torre nesse terreno, ou -1 se não tiver nenhuma
int indiceTorreEm(int x, int y) {
    for (int i = 0; i < totalTorres; i++) {
        if (torres[i].x == x && torres[i].y == y)
            return i;
    }

    return -1;
}

// verifica se existe no mapa alguma torre do nível anterior pronta para virar tipoDestino (1 = ☦, 2 = ☬)
bool temTorreParaEvoluir(int tipoDestino) {
    for (int i = 0; i < totalTorres; i++) {
        if (torres[i].tipo == tipoDestino - 1)
            return true;
    }

    return false;
}

// só libera o botão de evoluir se tiver torre elegível no mapa E moedas suficientes
bool podeEvoluirPara(int tipoDestino) {
    return moedas >= custoEvolucao[tipoDestino] && temTorreParaEvoluir(tipoDestino);
}

// verifica se tá tentando colocar a torre em um espaço livre "0", múltiplo de 3 e que ainda não tenha outra torre
bool podeColocarTorre(int x, int y) {
    if (mapa == NULL || x < 0 || x >= larguraMapa || y < 0 || y >= alturaMapa)
        return false;

    // só aceita múltiplos de 3 pras torres não ficarem coladas nem se sobrepondo
    if (x % 3 != 0 || y % 3 != 0)
        return false;

    return mapa[y][x] == 0 && indiceTorreEm(x, y) == -1;
}

// procura o terreno livre (múltiplo de 3) mais perto de onde o mouse tá apontando
// devolve false só se não sobrar nenhum lugar válido no mapa inteiro
bool encontrarPosicaoValidaTorre(int cliqueX, int cliqueY, int *saidaX, int *saidaY) {
    if (mapa == NULL)
        return false;

    int melhorX = -1;
    int melhorY = -1;
    int menorDistanciaAoQuadrado = INT_MAX; // guarda a menor distância ao quadrado pra não precisar ficar calculando raiz

    // pula de 3 em 3 pra garantir que as torres nunca fiquem grudadas umas nas outras
    for (int y = 0; y < alturaMapa; y += 3) {
        for (int x = 0; x < larguraMapa; x += 3) {
            if (!podeColocarTorre(x, y))
                continue;

            int diffX = x - cliqueX;
            int diffY = y - cliqueY;
            int distanciaAoQuadrado = diffX * diffX + diffY * diffY;

            // se achou uma vaga ainda mais perto do mouse, guarda ela como a melhor opção
            if (distanciaAoQuadrado < menorDistanciaAoQuadrado) {
                menorDistanciaAoQuadrado = distanciaAoQuadrado;
                melhorX = x;
                melhorY = y;
            }
        }
    }

    if (melhorX == -1)
        return false;

    *saidaX = melhorX;
    *saidaY = melhorY;
    return true;
}

// acha a torre elegível (tipo == tipoDestino - 1) na posição do mouse ou nos blocos colados ao desenho dela
bool encontrarTorreParaEvoluir(int cliqueX, int cliqueY, int tipoDestino, int *saidaIndice) {
    int melhor = -1;
    int menorDistanciaAoQuadrado = INT_MAX;

    for (int i = 0; i < totalTorres; i++) {
        // pula torres que não estão no nível certo pra essa evolução
        if (torres[i].tipo != tipoDestino - 1)
            continue;

        int diffX = torres[i].x - cliqueX;
        int diffY = torres[i].y - cliqueY;
        int distanciaAoQuadrado = diffX * diffX + diffY * diffY;

        // distanciaAoQuadrado <= 2 deixa clicar na torre ou nos quadradinhos encostados nela (1 bloco pro lado ou na diagonal)
        if (distanciaAoQuadrado <= 2 && distanciaAoQuadrado < menorDistanciaAoQuadrado) {
            menorDistanciaAoQuadrado = distanciaAoQuadrado;
            melhor = i;
        }
    }

    if (melhor == -1)
        return false;

    *saidaIndice = melhor;
    return true;
}

// coloca a torre no lugar escolhido e só agora cobra as moedas
void colocarTorre(int x, int y) {
    if (!podeColocarTorre(x, y) || !podeComprarTorre())
        return;

    torres[totalTorres] = (Torre){ x, y, 0, 0 };
    totalTorres++;

    moedas -= custoTorre;
    custoTorre = (int)ceilf(custoTorre * MULT_CUSTO_TORRE);
    modoCompra = -1; // sai do modo de posicionar torre e volta ao normal
}

// evolui a torre escolhida para o próximo símbolo/ataque e cobra as moedas
void evoluirTorre(int indice) {
    if (indice < 0 || indice >= totalTorres)
        return;

    int novoTipo = torres[indice].tipo + 1;
    if (novoTipo >= TIPOS_TORRE || moedas < custoEvolucao[novoTipo])
        return;

    torres[indice].tipo = novoTipo;
    moedas -= custoEvolucao[novoTipo];
    custoEvolucao[novoTipo] = (int)ceilf(custoEvolucao[novoTipo] * MULT_CUSTO_EVOLUCAO);
    modoCompra = -1; // sai do modo de evolução e volta ao normal
}

// cria um tiro saindo da torre em direção ao inimigo
void criarProjetil(int torre, int alvo) {
    int tipo = torres[torre].tipo;

    // procura um slot livre no vetor de tiros e dispara a partir da posição da torre
    for (int i = 0; i < MAX_PROJETEIS; i++) {
        if (!projeteis[i].ativo) {
            projeteis[i] = (Projetil){
                (float)torres[torre].x,
                (float)torres[torre].y,
                alvo,
                tiposTorre[tipo].dano,
                tipo,
                true
            };
            return;
        }
    }
}

// cada torre espera o tempo de recarga e atira no inimigo mais avançado dentro do alcance
void atacarComTorres(float delta) {
    for (int i = 0; i < totalTorres; i++) {
        TipoTorre *dadosTorre = &tiposTorre[torres[i].tipo];
        torres[i].tempoAtaque += delta;

        // ainda tá recarregando, não atira nesse frame
        if (torres[i].tempoAtaque < dadosTorre->intervaloAtaque)
            continue;

        int melhorAlvo = -1; // guarda o índice do inimigo mais adiantado dentro do alcance

        for (int j = 0; j < criados; j++) {
            if (!inimigos[j].ativo)
                continue;

            float diffX = (float)(inimigos[j].x - torres[i].x);
            float diffY = (float)(inimigos[j].y - torres[i].y);

            // compara distância ao quadrado com alcance ao quadrado (evita usar raiz quadrada todo frame)
            if (diffX * diffX + diffY * diffY <= dadosTorre->alcance * dadosTorre->alcance) {
                // entre os inimigos no alcance, escolhe quem já deu mais passos (está mais perto do castelo)
                if (melhorAlvo == -1 || inimigos[j].passos > inimigos[melhorAlvo].passos) {
                    melhorAlvo = j;
                }
            }
        }
        if (melhorAlvo != -1) {
            criarProjetil(i, melhorAlvo);
            torres[i].tempoAtaque = 0; // zera o cronômetro de recarga após atirar
        }
    }
}

// anda com os tiros em direção ao inimigo; quando chega, toca a explosão daquela torre e tira vida
void atualizarProjeteis(float delta) {
    for (int i = 0; i < MAX_PROJETEIS; i++) {
        if (!projeteis[i].ativo)
            continue;

        int alvo = projeteis[i].alvo;

        // se outra torre matou esse inimigo antes do tiro chegar, cancela o tiro
        if (!inimigos[alvo].ativo) {
            projeteis[i].ativo = false;
            continue;
        }

        float diffX = inimigos[alvo].x - projeteis[i].x;
        float diffY = inimigos[alvo].y - projeteis[i].y;
        float distancia = sqrtf(diffX * diffX + diffY * diffY);
        float passo = VELOCIDADE_PROJETIL * delta;

        // se o tiro já alcançou o inimigo nesse frame, aplica o dano e faz a explosão
        if (distancia <= passo) {
            inimigos[alvo].vida -= projeteis[i].dano;
            criarEfeitoMorte(inimigos[alvo].x, inimigos[alvo].y, projeteis[i].tipo);

            if (inimigos[alvo].vida <= 0) {
                inimigos[alvo].ativo = false;
                pontos += PONTOS_POR_ABATE;
                moedas += tiposInimigo[inimigos[alvo].tipo].recompensa;
            }

            projeteis[i].ativo = false;
            continue;
        }

        // divide diffX e diffY pela distância pra andar na velocidade certinha na direção do inimigo
        projeteis[i].x += (diffX / distancia) * passo;
        projeteis[i].y += (diffY / distancia) * passo;
    }
}