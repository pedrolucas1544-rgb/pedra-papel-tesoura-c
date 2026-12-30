#ifndef JOGO_H
#define JOGO_H

typedef enum {
    JOGADA_PEDRA = 1,
    JOGADA_PAPEL = 2,
    JOGADA_TESOURA = 3
} Jogada;

typedef enum {
    RESULTADO_EMPATE = 0,
    RESULTADO_VITORIA = 1,
    RESULTADO_DERROTA = 2
} Resultado;

const char *nome_jogada(Jogada jogada);
const char *nome_resultado(Resultado resultado);
Jogada sortear_jogada_pc(void);
Resultado avaliar_rodada(Jogada jogador, Jogada pc);

#endif