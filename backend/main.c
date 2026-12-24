#include "database.h"
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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

typedef struct {
    int vitorias;
    int derrotas;
    int empates;
} Placar;

static const char *nome_jogada(Jogada jogada) {
    switch (jogada) {
        case JOGADA_PEDRA:   return "Pedra";
        case JOGADA_PAPEL:   return "Papel";
        case JOGADA_TESOURA: return "Tesoura";
        default:             return "Desconhecida";
    }
}

static const char *nome_resultado(Resultado resultado) {
    switch (resultado) {
        case RESULTADO_VITORIA: return "Vitoria";
        case RESULTADO_DERROTA: return "Derrota";
        case RESULTADO_EMPATE:  return "Empate";
        default:                return "Desconhecido";
    }
}

static void descartar_linha_restante(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* Descarta caracteres excedentes do buffer */
    }
}

static bool ler_inteiro_faixa(const char *prompt, int min, int max, int *saida) {
    char buffer[64];

    while (true) {
        printf("%s", prompt);

        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            return false;
        }

        if (strchr(buffer, '\n') == NULL) {
            descartar_linha_restante();
            printf("Entrada muito longa. Digite um numero entre %d e %d.\n", min, max);
            continue;
        }

        errno = 0;
        char *fim = NULL;
        long valor = strtol(buffer, &fim, 10);

        while (fim != NULL && isspace((unsigned char)*fim)) {
            fim++;
        }

        if (errno == ERANGE || fim == buffer || *fim != '\0' || valor < min || valor > max) {
            printf("Opcao invalida! Digite um numero entre %d e %d.\n", min, max);
            continue;
        }

        *saida = (int)valor;
        return true;
    }
}

static Jogada sortear_jogada_pc(void) {
    return (Jogada)((rand() % 3) + 1);
}

static Resultado avaliar_rodada(Jogada jogador, Jogada pc) {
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

static void atualizar_placar(Placar *placar, Resultado resultado) {
    switch (resultado) {
        case RESULTADO_VITORIA:
            placar->vitorias++;
            break;
        case RESULTADO_DERROTA:
            placar->derrotas++;
            break;
        case RESULTADO_EMPATE:
            placar->empates++;
            break;
    }
}

static void exibir_placar(const Placar *placar) {
    int total = placar->vitorias + placar->derrotas + placar->empates;
    double aproveitamento = (total > 0) ? ((double)placar->vitorias * 100.0 / total) : 0.0;

    printf("\n--- PLACAR DA SESSAO ---\n");
    printf("Partidas: %d | Vitorias: %d | Derrotas: %d | Empates: %d\n",
           total, placar->vitorias, placar->derrotas, placar->empates);
    printf("Aproveitamento: %.1f%%\n", aproveitamento);
    printf("------------------------\n");
}

static void exibir_menu(void) {
    printf("\n=== PEDRA, PAPEL E TESOURA ===\n");
    printf("1 - Pedra\n");
    printf("2 - Papel\n");
    printf("3 - Tesoura\n");
    printf("0 - Sair\n");
}
int main(void) {
    sqlite3 *db = NULL;
    if (!db_abrir_e_inicializar(&db, "database/jogo.db")) {
        return 1;
    }

    PlacarBanco historico = {0};
    if (db_carregar_placar(db, &historico)) {
        printf("Historico geral no banco -> Partidas: %d | Vitorias: %d | Derrotas: %d | Empates: %d\n",
               historico.total_partidas, historico.vitorias,
               historico.derrotas, historico.empates);
    }

    // 1) Garante que o frontend/dados.js já fique atualizado ao abrir o jogo
    db_exportar_dados_js(db, "frontend/dados.js");

    Placar placar = {0, 0, 0};
    int opcao = 0;

    srand((unsigned int)time(NULL));

    while (true) {
        exibir_menu();

        if (!ler_inteiro_faixa("Escolha sua jogada: ", 0, 3, &opcao) || opcao == 0) {
            break;
        }

        Jogada jogador = (Jogada)opcao;
        Jogada pc = sortear_jogada_pc();
        Resultado resultado = avaliar_rodada(jogador, pc);

        printf("\nVoce escolheu: %s\n", nome_jogada(jogador));
        printf("PC escolheu:   %s\n", nome_jogada(pc));
        printf("Resultado:     %s\n", nome_resultado(resultado));

        if (!db_salvar_partida(db, "Jogador",
                               nome_jogada(jogador),
                               nome_jogada(pc),
                               nome_resultado(resultado))) {
            fprintf(stderr, "Aviso: nao foi possivel salvar esta rodada no banco.\n");
        } else {
            // 2) Atualiza o frontend/dados.js toda vez que uma rodada é salva
            db_exportar_dados_js(db, "frontend/dados.js");
        }

        atualizar_placar(&placar, resultado);
        exibir_placar(&placar);
    }

    db_fechar(db);

    printf("\nJogo encerrado!\n");
    exibir_placar(&placar);

    return 0;
}