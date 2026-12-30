#include "jogo.h"
#include <stdlib.h>

const char *nome_jogada(Jogada jogada) {
    switch (jogada) {
        case JOGADA_PEDRA:   return "Pedra";
        case JOGADA_PAPEL:   return "Papel";
        case JOGADA_TESOURA: return "Tesoura";
        default:             return "Desconhecida";
    }
}

const char *nome_resultado(Resultado resultado) {
    switch (resultado) {
        case RESULTADO_VITORIA: return "Vitoria";
        case RESULTADO_DERROTA: return "Derrota";
        case RESULTADO_EMPATE:  return "Empate";
        default:                return "Desconhecido";
    }
}

Jogada sortear_jogada_pc(void) {
    return (Jogada)((rand() % 3) + 1);
}

Resultado avaliar_rodada(Jogada jogador, Jogada pc) {
    if (jogador == pc) {
        return RESULTADO_EMPATE;
    }

    if ((jogador == JOGADA_PEDRA && pc == JOGADA_TESOURA) ||
        (jogador == JOGADA_PAPEL && pc == JOGADA_PEDRA) ||
        (jogador == JOGADA_TESOURA && pc == JOGADA_PAPEL)) {
        return RESULTADO_VITORIA;
    }

    return RESULTADO_DERROTA;
}