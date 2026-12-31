
#include "database/database.h"

#include <stdio.h>

int database_open(Database *database, const char *path)
{
    if (database == NULL || path == NULL) {
        fprintf(stderr, "[SQLite] Parámetros inválidos.\n");
        return SQLITE_MISUSE;
    }

    database->connection = NULL;

    int result = sqlite3_open_v2(
        path,
        &database->connection,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
        NULL
    );

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[SQLite] No se pudo abrir: %s\n",
            database->connection
                ? sqlite3_errmsg(database->connection)
                : "No se pudo crear la conexión."
        );

        if (database->connection != NULL) {
            sqlite3_close(database->connection);
            database->connection = NULL;
        }

        return result;
    }

    sqlite3_busy_timeout(database->connection, 5000);

    char *error_message = NULL;

    result = sqlite3_exec(
        database->connection,
        "PRAGMA foreign_keys = ON;"
        "PRAGMA journal_mode = WAL;"
        "PRAGMA synchronous = NORMAL;",
        NULL,
        NULL,
        &error_message
    );

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[SQLite] Error de configuración: %s\n",
            error_message ? error_message : sqlite3_errmsg(database->connection)
        );

        sqlite3_free(error_message);
        sqlite3_close(database->connection);
        database->connection = NULL;

        return result;
    }

    printf("[SQLite] Conexión establecida correctamente.\n");

    return SQLITE_OK;
}

void database_close(Database *database)
{
    if (database != NULL && database->connection != NULL) {
        sqlite3_close(database->connection);
        database->connection = NULL;
    }
}

int database_execute(Database *database, const char *sql)
{
    if (database == NULL || database->connection == NULL || sql == NULL) {
        return SQLITE_MISUSE;
    }

    char *error_message = NULL;

    int result = sqlite3_exec(
        database->connection,
        sql,
        NULL,
        NULL,
        &error_message
    );

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[SQLite] Error SQL: %s\n",
            error_message ? error_message : sqlite3_errmsg(database->connection)
        );

        sqlite3_free(error_message);
    }

    return result;
}

sqlite3 *database_get_connection(Database *database)
{
    return database ? database->connection : NULL;
}
