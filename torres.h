typedef struct {
    int x;
    int y;
    int tipo;            // índice na tabela tiposTorre (0 = básica)
    float tempoAtaque;   // quanto tempo passou desde o último tiro
} Torre;

typedef struct {
    float x;
    float y;
    int alvo;     // índice do inimigo no vetor "inimigos"
    int dano;     // o dano é copiado da torre na hora do tiro (a torre pode evoluir depois)
    int tipo;     // tipo da torre que atirou (só pra pintar o tiro da cor certa)
    bool ativo;
} Projetil;