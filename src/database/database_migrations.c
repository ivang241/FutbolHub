
#include "database/database_migrations.h"

#include <stdio.h>
#include <stdlib.h>

#include <glib.h>

static int create_migrations_table(Database *database)
{
    const char *sql =
        "CREATE TABLE IF NOT EXISTS schema_migrations ("
        "version INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL,"
        "applied_at TEXT NOT NULL DEFAULT "
        "(strftime('%Y-%m-%dT%H:%M:%fZ','now'))"
        ");";

    return database_execute(database, sql);
}

/*
 * Devuelve:
 *  1: migración aplicada
 *  0: migración pendiente
 * -1: error
 */
static int migration_already_applied(Database *database, int version)
{
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT 1 FROM schema_migrations WHERE version = ?1;";

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return -1;
    }

    sqlite3_bind_int(statement, 1, version);

    result = sqlite3_step(statement);

    sqlite3_finalize(statement);

    if (result == SQLITE_ROW) {
        return 1;
    }

    if (result == SQLITE_DONE) {
        return 0;
    }

    return -1;
}

static int execute_migration(
    Database *database,
    int version,
    const char *name,
    const char *path
)
{
    gchar *contents = NULL;
    gsize length = 0;
    GError *error = NULL;

    if (!g_file_get_contents(
        path,
        &contents,
        &length,
        &error
    )) {
        fprintf(
            stderr,
            "[Migraciones] No se pudo leer %s: %s\n",
            path,
            error ? error->message : "Error desconocido"
        );

        g_clear_error(&error);
        return SQLITE_CANTOPEN;
    }

    (void)length;

    int result = database_execute(
        database,
        "BEGIN IMMEDIATE;"
    );

    if (result != SQLITE_OK) {
        g_free(contents);
        return result;
    }

    result = database_execute(database, contents);

    g_free(contents);

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[Migraciones] Error ejecutando %s.\n",
            name
        );

        database_execute(database, "ROLLBACK;");
        return result;
    }

    sqlite3_stmt *statement = NULL;

    const char *insert_sql =
        "INSERT INTO schema_migrations (version, name) "
        "VALUES (?1, ?2);";

    result = sqlite3_prepare_v2(
        database_get_connection(database),
        insert_sql,
        -1,
        &statement,
        NULL
    );

    if (result == SQLITE_OK) {
        sqlite3_bind_int(statement, 1, version);

        sqlite3_bind_text(
            statement,
            2,
            name,
            -1,
            SQLITE_TRANSIENT
        );

        result = sqlite3_step(statement);

        if (result == SQLITE_DONE) {
            result = SQLITE_OK;
        }
    }

    sqlite3_finalize(statement);

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[Migraciones] Error registrando versión %d: %s\n",
            version,
            sqlite3_errmsg(database_get_connection(database))
        );

        database_execute(database, "ROLLBACK;");
        return result;
    }

    result = database_execute(database, "COMMIT;");

    if (result != SQLITE_OK) {
        database_execute(database, "ROLLBACK;");
        return result;
    }

    printf(
        "[Migraciones] Aplicada correctamente: %03d - %s\n",
        version,
        name
    );

    return SQLITE_OK;
}

int database_migrations_run(
    Database *database,
    const char *migrations_directory
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        migrations_directory == NULL) {
        return SQLITE_MISUSE;
    }

    int result = create_migrations_table(database);

    if (result != SQLITE_OK) {
        return result;
    }

    struct {
        int version;
        const char *name;
        const char *filename;
    } migrations[] = {
        {1, "initial_schema", "001_initial_schema.sql"},
        {2, "competition_constraints", "002_competition_constraints.sql"},
        {3, "expand_countries", "003_expand_countries.sql"},
        {4, "initial_competitions", "004_initial_competitions.sql"},
        {5, "competition_confederations", "005_competition_confederations.sql"},
        {6, "api_football_integration", "006_api_football_integration.sql"},
        {7, "api_football_competitions", "007_api_football_competitions.sql"}
    };
    size_t count = sizeof(migrations) / sizeof(migrations[0]);

    for (size_t i = 0; i < count; i++) {
        int applied = migration_already_applied(
            database,
            migrations[i].version
        );

        if (applied < 0) {
            return SQLITE_ERROR;
        }

        if (applied == 1) {
            printf(
                "[Migraciones] Ya aplicada: %03d - %s\n",
                migrations[i].version,
                migrations[i].name
            );

            continue;
        }

        gchar *path = g_build_filename(
            migrations_directory,
            migrations[i].filename,
            NULL
        );

        result = execute_migration(
            database,
            migrations[i].version,
            migrations[i].name,
            path
        );

        g_free(path);

        if (result != SQLITE_OK) {
            return result;
        }
    }

    return SQLITE_OK;
}
