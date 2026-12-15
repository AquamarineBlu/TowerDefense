# TERMINAL TEXT TOWERS

Jogo de tower defense feito em C com a raylib. Este guia mostra como rodar no CLion (Windows).

## O que precisa ter instalado

- CLion (já traz o CMake e o compilador MinGW)
- Git (https://git-scm.com/downloads)
- Internet na primeira vez, pra baixar a raylib

## Passo a passo

**1. Baixar o projeto**

No terminal:

```
git clone https://github.com/AquamarineBlu/TowerDefense.git
```

**2. Abrir no CLion**

`File > Open`, escolha o arquivo `CMakeLists.txt` e clique em **Open as Project**.

**3. Esperar o CMake carregar**

Na primeira vez ele baixa a raylib, então pode demorar alguns minutos. Dá pra acompanhar na aba **CMake** (`View > Tool Windows > CMake`).

**4. Rodar**

No canto superior direito, selecione a configuração **TowerDefense** e clique no botão verde ▶.

## Se o CMake ficar travado em "Loading CMake project..."

Isso acontece quando o download da raylib falha ou demora demais. Dá pra resolver baixando ela manualmente:

**1.** Abra o Terminal do CLion (ícone `>_` na barra lateral) e rode:

```
git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git C:\libs\raylib-5.5
```

**2.** Vá em `File > Settings > Build, Execution, Deployment > CMake` e, no campo **CMake options**, deixe só isto:

```
-G Ninja -DFETCHCONTENT_SOURCE_DIR_RAYLIB=C:/libs/raylib-5.5
```

Use barras normais (`/`) no caminho. Se já houver algo como `-DCMAKE_TOOLCHAIN_FILE=...vcpkg...` ou `-DVCPKG_TARGET_TRIPLET=...` nesse campo, apague, o projeto não usa vcpkg.

**3.** Clique em OK e vá em `Tools > CMake > Reset Cache and Reload Project`. Depois é só rodar no ▶ como no passo 4.



## Funcionalidades Implementadas

### 1. Leitura Dinâmica de Mapas
Os cenários são carregados a partir de arquivos de texto (`.txt`) e armazenados em uma matriz alocada dinamicamente (`int **mapa`), permitindo mapas de qualquer dimensão com ajuste automático de escala na tela:

| Caractere no `.txt` |      Exibição no Jogo       | Função |
| :---: |:---------------------------:| :--- |
| `0` |        Espaço vazio         | Terreno livre para construção de torres (em coordenadas múltiplas de 3 para evitar sobreposição) |
| `1` |       `~` (graminha)        | Caminho percorrido pelos inimigos até o castelo (suporta bifurcações e becos sem saída) |
| `2` | Castelo   | Base defendida pelo jogador |
| `3` | `+` / `♗` | Locais disponíveis para compra de geradores de moedas |

* **Troca automática de cenários:** Fases 1 a 3 carregam `mapa.txt`, fases 4 a 6 carregam `mapa2.txt` e a partir da fase 7 carregam `mapa3.txt` (com retorno automático para `mapa.txt` caso os arquivos extras não estejam presentes).

### 2. Sistema de Torres e Evoluções
O jogador pode comprar torres básicas e evoluí-las em campo em até **3 níveis distintos**, cada um com alcance, dano, cadência de tiro e efeitos visuais próprios:

| Torre | Símbolo | Custo Inicial | Dano | Alcance | Cadência | Projétil |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Básica** | `♖` | 120 moedas | 1 | 4.0 blocos | 0.50s | `*` |
| **Evolução 1** | `☦` | 250 moedas | 2 | 5.5 blocos | 0.45s | `✖` |
| **Evolução 2** | `☬` | 600 moedas | 4 | 7.0 blocos | 0.40s | `✿` |

* **Mira inteligente:** Cada torre identifica automaticamente os inimigos dentro do seu raio de alcance e prioriza o alvo mais avançado no percurso (maior número de passos dados).
* **Escalonamento de custos:** Cada nova torre construída multiplica o preço da próxima por `1.7x`, e cada evolução multiplica o custo daquele nível por `1.6x`.

### 3. Inimigos e Dificuldade Progressiva
Existem **4 tipos de inimigos**, desbloqueados gradualmente conforme as fases avançam:

| Inimigo | Símbolo | Desbloqueio | Multiplicador de Vida | Velocidade Base | Recompensa |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Cavalo** (Normal) | `♘` | Fase 1 | 1.0x | 0.30s / bloco | 100 moedas + 1 pt |
| **Peão** (Rápido) | `♙` | Fase 2 | 0.5x | 0.18s / bloco | 100 moedas + 1 pt |
| **Rei** (Tanque) | `♚` | Fase 4 | 3.0x | 0.62s / bloco | 100 moedas + 1 pt |
| **Rainha** (Chefe) | `♥` | Fase 7 | 5.0x | 0.82s / bloco | 100 moedas + 1 pt |

* A cada fase, a vida base dos inimigos aumenta, a velocidade cresce em **+15%** e o intervalo de surgimento diminui (de `5.0s` até o mínimo de `1.2s`).

### 4. Economia Ativa e Passiva
Além das **100 moedas** ganhas por inimigo abatido, o painel lateral oferece três mecanismos econômicos:
* **`CLIQUE`:** Gera moedas instantaneamente a cada clique do jogador (inicia em `+1` moeda/clique).
* **`+CLIQUE` (inicial: 20 moedas):** Aumenta a quantidade de moedas obtidas por clique (`1.8x` por melhoria).
* **`GERADOR` (inicial: 80 moedas):** Ocupa um ponto `+` livre no mapa e gera **+3.0 moedas por segundo** de forma contínua.

### 5. Ranking Persistente em Arquivo
* As **10 melhores pontuações** são salvas em ordem decrescente no arquivo `ranking.txt`.
* Ao fim da partida, se o jogador atingir uma pontuação suficiente para entrar no Top 10, uma tela permite digitar seu nome (até 12 caracteres) antes de exibir o placar atualizado.

---

## Controles

* **Menu Inicial:**
    * `ENTER`: Inicia uma nova partida
    * `TAB`: Exibe a tabela de ranking
    * `ESC`: Fecha o jogo
* **Durante a Partida:**
    * `Botão Esquerdo do Mouse`: Interage com os botões do painel direito (`CLIQUE`, `+CLIQUE`, `GERADOR`, `TORRE`), botões inferiores (`EVOLUIR ☦`, `EVOLUIR ☬`) e seleciona o terreno ou torre no mapa
    * `Botão Direito do Mouse` ou `ESC`: Cancela o modo de posicionamento ou evolução de torre
* **Tela de Novo Recorde / Game Over / Ranking:**
    * `Teclado` + `ENTER`: Digita e confirma o nome no ranking (`BACKSPACE` apaga)
    * `R`: Reinicia imediatamente na tela de Game Over
    * `ESC`: Retorna ao menu inicial

---

## Estrutura do Projeto

* `main.c` — Código-fonte completo do jogo (lógica, renderização, leitura de mapas e ranking)
* `CMakeLists.txt` — Configuração de compilação e download automático da Raylib 5.5
* `mapa.txt`, `mapa2.txt`, `mapa3.txt` — Matrizes de texto dos mapas das fases
* `ranking.txt` — Arquivo de persistência do Top 10 pontuações

---

**Como garantir que funcione em qualquer computador:**
- O jogo procura primeiro pelo arquivo `fonte.ttf` na mesma pasta do executável (ESSA FONTE É MUITO IMPORTANTE PARA A EXPERIÊNCIA NO JOGO) e, caso não encontre, busca o `DejaVuSansMono.ttf` nas pastas padrão do Windows (`C:/Windows/Fonts/`) ou Linux.
- Se o computador não tiver essa fonte instalada, baixe o arquivo **`DejaVuSansMono.ttf`**, renomeie-o para **`fonte.ttf`** e coloque-o na pasta raiz do projeto (o `CMakeLists.txt` copia o arquivo automaticamente para a pasta de execução) ou junto do `.exe` ao compartilhar o jogo.

---

## Estrutura do Projeto

- `main.c` — Ponto de entrada e loop principal do jogo
- `tipos.h` — Definições de constantes, `structs` e `enums` compartilhados
- `fonte.h` / `fonte.c` — Carregamento da fonte monoespaçada e renderização de texto e símbolos Unicode
- `mapa.h` / `mapa.c` — Leitura dinâmica dos mapas `.txt`, escala automática e coordenadas do mouse
- `inimigos.h` / `inimigos.c` — Criação, movimentação, progressão de ondas e efeitos de impacto
- `economia.h` / `economia.c` — Gerenciamento de moedas, cliques e geradores passivos
- `torres.h` / `torres.c` — Construção, evolução, mira e projéteis das torres
- `ranking.h` / `ranking.c` — Leitura, ordenação e gravação do Top 10 em `ranking.txt`
- `interface.h` / `interface.c` — Desenho do mapa, HUD, botões e telas do jogo
- `jogo.h` / `jogo.c` — Controle de estado da partida, cliques e transição de fases
- `CMakeLists.txt` — Configuração de compilação, download da Raylib 5.5 e cópia dos recursos
- `fonte.ttf` — Fonte monoespaçada (*DejaVu Sans Mono*) para exibição dos caracteres e símbolos
- `mapa.txt`, `mapa2.txt`, `mapa3.txt` — Matrizes de texto dos mapas das fases
- `ranking.txt` — Arquivo de persistência do Top 10 pontuações