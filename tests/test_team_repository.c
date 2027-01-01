
#include "database/database.h"
#include "sports/team_repository.h"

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
        "Abre SQLite temporal"
    );

    sqlite3 *connection = database_get_connection(&database);

    CHECK(connection != NULL, "Conexión SQLite disponible");

    const char *schema =
        "PRAGMA foreign_keys = ON;"

        "CREATE TABLE countries ("
        "id INTEGER PRIMARY KEY,"
        "code TEXT NOT NULL UNIQUE"
        ");"

        "CREATE TABLE teams ("
        "id INTEGER PRIMARY KEY,"
        "country_id INTEGER REFERENCES countries(id),"
        "name TEXT NOT NULL,"
        "short_name TEXT,"
        "code TEXT,"
        "logo_url TEXT,"
        "founded INTEGER,"
        "created_at TEXT DEFAULT CURRENT_TIMESTAMP"
        ");"

        "INSERT INTO countries (code) VALUES ('ES'), ('GB');";

    CHECK(
        database_execute(&database, schema) == SQLITE_OK,
        "Crea esquema de prueba"
    );

    Team team = {0};

    snprintf(team.country_code, sizeof(team.country_code), "ES");
    snprintf(team.name, sizeof(team.name), "Real Madrid");
    snprintf(team.short_name, sizeof(team.short_name), "R. Madrid");
    snprintf(team.code, sizeof(team.code), "RMA");
    snprintf(team.logo_url, sizeof(team.logo_url),
        "https://example.com/real-madrid.png");
    team.founded = 1902;

    int created_id = 0;

    CHECK(
        team_repository_create(
            &database, &team, &created_id
        ) == SQLITE_OK,
        "Crea un equipo"
    );

    CHECK(created_id > 0, "Genera identificador interno");

    Team retrieved = {0};

    CHECK(
        team_repository_get_by_id(
            &database, created_id, &retrieved
        ) == SQLITE_OK,
        "Consulta equipo por identificador"
    );

    CHECK(
        strcmp(retrieved.name, "Real Madrid") == 0,
        "Recupera nombre correctamente"
    );

    CHECK(
        strcmp(retrieved.country_code, "ES") == 0,
        "Recupera país correctamente"
    );

    CHECK(
        retrieved.founded == 1902,
        "Recupera año de fundación"
    );

    snprintf(team.name, sizeof(team.name), "Real Madrid CF");

    CHECK(
        team_repository_update(
            &database,
            &(Team){
                .id = created_id,
                .country_code = "ES",
                .name = "Real Madrid CF",
                .short_name = "Real Madrid",
                .code = "RMA",
                .logo_url = "https://example.com/real-madrid.png",
                .founded = 1902
            }
        ) == SQLITE_OK,
        "Actualiza equipo existente"
    );

    memset(&retrieved, 0, sizeof(retrieved));

    CHECK(
        team_repository_get_by_id(
            &database, created_id, &retrieved
        ) == SQLITE_OK &&
        strcmp(retrieved.name, "Real Madrid CF") == 0,
        "Verifica actualización"
    );

    Team second = {0};

    snprintf(second.country_code, sizeof(second.country_code), "GB");
    snprintf(second.name, sizeof(second.name), "Arsenal");
    snprintf(second.short_name, sizeof(second.short_name), "Arsenal");
    snprintf(second.code, sizeof(second.code), "ARS");

    int second_id = 0;

    CHECK(
        team_repository_create(
            &database, &second, &second_id
        ) == SQLITE_OK,
        "Crea segundo equipo"
    );

    Team teams[10] = {0};

    CHECK(
        team_repository_get_all(
            &database, teams, 10
        ) == 2,
        "Consulta todos los equipos"
    );

    memset(teams, 0, sizeof(teams));

    CHECK(
        team_repository_get_by_country(
            &database, "ES", teams, 10
        ) == 1 &&
        strcmp(teams[0].name, "Real Madrid CF") == 0,
        "Filtra equipos por país"
    );

    memset(teams, 0, sizeof(teams));

    CHECK(
        team_repository_search(
            &database, "ars", teams, 10
        ) == 1 &&
        strcmp(teams[0].name, "Arsenal") == 0,
        "Busca equipos sin distinguir mayúsculas"
    );

    CHECK(
        team_repository_get_by_id(
            &database, 9999, &retrieved
        ) == SQLITE_NOTFOUND,
        "Rechaza identificador inexistente"
    );

    Team invalid = {0};

    CHECK(
        team_repository_create(
            &database, &invalid, NULL
        ) == SQLITE_MISUSE,
        "Rechaza equipo sin nombre"
    );

    CHECK(
        team_repository_update(
            &database,
            &(Team){ .id = 9999, .name = "Inexistente" }
        ) == SQLITE_NOTFOUND,
        "Rechaza actualización de equipo inexistente"
    );

    database_close(&database);

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
