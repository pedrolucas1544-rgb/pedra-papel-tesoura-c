#ifndef SERVER_H
#define SERVER_H

#include "sqlite3.h"

void iniciar_servidor_http(sqlite3 *db, int porta);

#endif