#ifndef DATABASE_H
#define DATABASE_H

#include <stdbool.h>
#include <stddef.h>
#include "sqlite3.h"

typedef struct {
    int total_partidas;
    int vitorias;
    int derrotas;
    int empates;
} PlacarBanco;

bool db_abrir_e_inicializar(sqlite3 **db, const char *caminho_db);
bool db_salvar_partida(sqlite3 *db,
                       const char *jogador,
                       const char *escolha_jogador,
                       const char *escolha_pc,
                       const char *resultado);
bool db_carregar_placar(sqlite3 *db, PlacarBanco *placar);
bool db_limpar_partidas(sqlite3 *db);
bool db_gerar_json_estado(sqlite3 *db, char *buffer, size_t tamanho_max);
void db_fechar(sqlite3 *db);

#endif