#include "database.h"
#include <stdio.h>

bool db_abrir_e_inicializar(sqlite3 **db, const char *caminho_db) {
    if (sqlite3_open(caminho_db, db) != SQLITE_OK) {
        fprintf(stderr, "Erro ao abrir banco '%s': %s\n",
                caminho_db, *db ? sqlite3_errmsg(*db) : "sem memoria");
        if (*db != NULL) {
            sqlite3_close(*db);
            *db = NULL;
        }
        return false;
    }

    const char *sql_init =
        "CREATE TABLE IF NOT EXISTS partidas ("
        "    id              INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    jogador         TEXT NOT NULL DEFAULT 'Jogador',"
        "    escolha_jogador TEXT NOT NULL CHECK (escolha_jogador IN ('Pedra', 'Papel', 'Tesoura')),"
        "    escolha_pc      TEXT NOT NULL CHECK (escolha_pc IN ('Pedra', 'Papel', 'Tesoura')),"
        "    resultado       TEXT NOT NULL CHECK (resultado IN ('Vitoria', 'Derrota', 'Empate')),"
        "    criado_em       DATETIME NOT NULL DEFAULT (datetime('now', 'localtime'))"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_partidas_criado_em ON partidas (criado_em DESC);"
        "CREATE VIEW IF NOT EXISTS vw_placar_geral AS "
        "SELECT "
        "    COUNT(*) AS total_partidas,"
        "    COALESCE(SUM(CASE WHEN resultado = 'Vitoria' THEN 1 ELSE 0 END), 0) AS vitorias,"
        "    COALESCE(SUM(CASE WHEN resultado = 'Derrota' THEN 1 ELSE 0 END), 0) AS derrotas,"
        "    COALESCE(SUM(CASE WHEN resultado = 'Empate'  THEN 1 ELSE 0 END), 0) AS empates "
        "FROM partidas;";

    char *erro_sql = NULL;
    if (sqlite3_exec(*db, sql_init, NULL, NULL, &erro_sql) != SQLITE_OK) {
        fprintf(stderr, "Erro ao inicializar schema: %s\n", erro_sql);
        sqlite3_free(erro_sql);
        sqlite3_close(*db);
        *db = NULL;
        return false;
    }

    return true;
}

bool db_salvar_partida(sqlite3 *db,
                       const char *jogador,
                       const char *escolha_jogador,
                       const char *escolha_pc,
                       const char *resultado) {
    const char *sql =
        "INSERT INTO partidas (jogador, escolha_jogador, escolha_pc, resultado) "
        "VALUES (?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "Erro ao preparar INSERT: %s\n", sqlite3_errmsg(db));
        return false;
    }

    sqlite3_bind_text(stmt, 1, jogador, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, escolha_jogador, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, escolha_pc, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, resultado, -1, SQLITE_TRANSIENT);

    bool sucesso = (sqlite3_step(stmt) == SQLITE_DONE);
    if (!sucesso) {
        fprintf(stderr, "Erro ao salvar partida: %s\n", sqlite3_errmsg(db));
    }

    sqlite3_finalize(stmt);
    return sucesso;
}

bool db_carregar_placar(sqlite3 *db, PlacarBanco *placar) {
    const char *sql =
        "SELECT total_partidas, vitorias, derrotas, empates FROM vw_placar_geral;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "Erro ao consultar placar: %s\n", sqlite3_errmsg(db));
        return false;
    }

    bool sucesso = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        placar->total_partidas = sqlite3_column_int(stmt, 0);
        placar->vitorias = sqlite3_column_int(stmt, 1);
        placar->derrotas = sqlite3_column_int(stmt, 2);
        placar->empates = sqlite3_column_int(stmt, 3);
        sucesso = true;
    }

    sqlite3_finalize(stmt);
    return sucesso;
}

bool db_limpar_partidas(sqlite3 *db) {
    const char *sql = "DELETE FROM partidas;";
    char *erro_sql = NULL;

    if (sqlite3_exec(db, sql, NULL, NULL, &erro_sql) != SQLITE_OK) {
        fprintf(stderr, "Erro ao limpar historico: %s\n", erro_sql);
        sqlite3_free(erro_sql);
        return false;
    }

    return true;
}

bool db_gerar_json_estado(sqlite3 *db, char *buffer, size_t tamanho_max) {
    PlacarBanco placar = {0};
    if (!db_carregar_placar(db, &placar)) {
        return false;
    }

    size_t pos = 0;
    int escrito = snprintf(
        buffer + pos, tamanho_max - pos,
        "{\"placar\":{\"total\":%d,\"vitorias\":%d,\"derrotas\":%d,\"empates\":%d},\"historico\":[",
        placar.total_partidas, placar.vitorias, placar.derrotas, placar.empates
    );
    if (escrito < 0 || (size_t)escrito >= tamanho_max - pos) {
        return false;
    }
    pos += (size_t)escrito;

    const char *sql =
        "SELECT escolha_jogador, escolha_pc, resultado, criado_em "
        "FROM partidas ORDER BY id DESC LIMIT 20;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return false;
    }

    bool primeiro = true;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *esc_jog = (const char *)sqlite3_column_text(stmt, 0);
        const char *esc_pc  = (const char *)sqlite3_column_text(stmt, 1);
        const char *res     = (const char *)sqlite3_column_text(stmt, 2);
        const char *data    = (const char *)sqlite3_column_text(stmt, 3);

        escrito = snprintf(
            buffer + pos, tamanho_max - pos,
            "%s{\"escolhaJogador\":\"%s\",\"escolhaPc\":\"%s\",\"resultado\":\"%s\",\"dataHora\":\"%s\"}",
            primeiro ? "" : ",",
            esc_jog ? esc_jog : "",
            esc_pc  ? esc_pc  : "",
            res     ? res     : "",
            data    ? data    : ""
        );
        primeiro = false;

        if (escrito < 0 || (size_t)escrito >= tamanho_max - pos) {
            break;
        }
        pos += (size_t)escrito;
    }

    sqlite3_finalize(stmt);

    escrito = snprintf(buffer + pos, tamanho_max - pos, "]}");
    return (escrito >= 0 && (size_t)escrito < tamanho_max - pos);
}

void db_fechar(sqlite3 *db) {
    if (db != NULL) {
        sqlite3_close(db);
    }
}