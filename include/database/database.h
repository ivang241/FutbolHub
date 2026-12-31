
#ifndef FUTBOLHUB_DATABASE_H
#define FUTBOLHUB_DATABASE_H

#include <sqlite3.h>

typedef struct {
    sqlite3 *connection;
} Database;

/*
 * Abre o crea la base de datos.
 * Devuelve 1 si funciona y 0 si ocurre un error.
 */
int database_open(Database *database, const char *path);

/*
 * Cierra la conexión.
 */
void database_close(Database *database);

/*
 * Ejecuta una sentencia SQL.
 */
int database_execute(Database *database, const char *sql);

/*
 * Devuelve la conexión SQLite.
 */
sqlite3 *database_get_connection(Database *database);

#endif
