
#include "database/database.h"
#include "sports/competition_repository.h"

#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

#define CHECK(condition, message) do { \
    if (condition) { \
        printf("[OK] %s\n", message); \
        passed++; \
    } else { \
        printf("[ERROR] %s\n", message); \
        failed++; \
    } \
} while (0)

int main(void)
{
    Database database = {0};

    CHECK(
        database_open(&database, ":memory:") == SQLITE_OK,
        "Abre base SQLite temporal"
    );

    sqlite3 *connection = database_get_connection(&database);

    CHECK(
        connection != NULL,
        "Conexión SQLite disponible"
    );

    const char *schema =
        "CREATE TABLE seasons ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL,"
        "name TEXT NOT NULL,"
        "is_current INTEGER NOT NULL DEFAULT 0,"
        "UNIQUE(competition_id, name)"
        ");";

    CHECK(
        database_execute(&database, schema) == SQLITE_OK,
        "Crea esquema de temporadas"
    );

    CHECK(
        competition_repository_add_season(
            &database, 1, "2025", 1
        ) == SQLITE_OK,
        "Inserta primera temporada"
    );

    CHECK(
        competition_repository_add_season(
            &database, 1, "2025", 1
        ) == SQLITE_OK,
        "Repetir temporada no genera duplicados"
    );

    CHECK(
        competition_repository_add_season(
            &database, 1, "2026", 1
        ) == SQLITE_OK,
        "Inserta nueva temporada actual"
    );

    sqlite3_stmt *statement = NULL;

    sqlite3_prepare_v2(
        connection,
        "SELECT COUNT(*), "
        "SUM(is_current), "
        "MAX(CASE WHEN name = '2025' THEN is_current END) "
        "FROM seasons WHERE competition_id = 1;",
        -1,
        &statement,
        NULL
    );

    int count = -1;
    int current_count = -1;
    int old_current = -1;

    if (sqlite3_step(statement) == SQLITE_ROW) {
        count = sqlite3_column_int(statement, 0);
        current_count = sqlite3_column_int(statement, 1);
        old_current = sqlite3_column_int(statement, 2);
    }

    sqlite3_finalize(statement);

    CHECK(count == 2, "Existen solamente dos temporadas");
    CHECK(current_count == 1, "Existe exactamente una temporada actual");
    CHECK(old_current == 0, "La temporada anterior dejó de ser actual");

    database_close(&database);

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
