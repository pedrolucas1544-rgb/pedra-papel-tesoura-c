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

void db_fechar(sqlite3 *db) {
    if (db != NULL) {
        sqlite3_close(db);
    }
}
bool db_exportar_dados_js(sqlite3 *db, const char *caminho_js) {
    PlacarBanco placar = {0};
    if (!db_carregar_placar(db, &placar)) {
        return false;
    }

    FILE *arquivo = fopen(caminho_js, "w");
    if (arquivo == NULL) {
        perror("Erro ao criar frontend/dados.js");
        return false;
    }

    fprintf(arquivo, "// Arquivo gerado automaticamente pelo backend em C\n");
    fprintf(arquivo, "const DADOS_JOGO = {\n");
    fprintf(arquivo, "  placar: {\n");
    fprintf(arquivo, "    total: %d,\n", placar.total_partidas);
    fprintf(arquivo, "    vitorias: %d,\n", placar.vitorias);
    fprintf(arquivo, "    derrotas: %d,\n", placar.derrotas);
    fprintf(arquivo, "    empates: %d\n", placar.empates);
    fprintf(arquivo, "  },\n");
    fprintf(arquivo, "  historico: [\n");

    const char *sql =
        "SELECT escolha_jogador, escolha_pc, resultado, criado_em "
        "FROM partidas "
        "ORDER BY id DESC "
        "LIMIT 20;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "Erro ao consultar historico: %s\n", sqlite3_errmsg(db));
        fclose(arquivo);
        return false;
    }

    bool primeiro = true;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *esc_jog = (const char *)sqlite3_column_text(stmt, 0);
        const char *esc_pc  = (const char *)sqlite3_column_text(stmt, 1);
        const char *res     = (const char *)sqlite3_column_text(stmt, 2);
        const char *data    = (const char *)sqlite3_column_text(stmt, 3);

        if (!primeiro) {
            fprintf(arquivo, ",\n");
        }
        primeiro = false;

        fprintf(arquivo,
                "    { escolhaJogador: \"%s\", escolhaPc: \"%s\", resultado: \"%s\", dataHora: \"%s\" }",
                esc_jog ? esc_jog : "",
                esc_pc  ? esc_pc  : "",
                res     ? res     : "",
                data    ? data    : "");
    }

    sqlite3_finalize(stmt);

    fprintf(arquivo, "\n  ]\n");
    fprintf(arquivo, "};\n");
    fclose(arquivo);

    return true;
}