#include "database.h"
#include "server.h"
#include <stdlib.h>
#include <time.h>

int main(void) {
    sqlite3 *db = NULL;
    if (!db_abrir_e_inicializar(&db, "database/jogo.db")) {
        return 1;
    }

    srand((unsigned int)time(NULL));
    iniciar_servidor_http(db, 8080);

    db_fechar(db);
    return 0;
}