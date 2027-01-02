
#include "database/database.h"
#include "sports/player_repository.h"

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

static int count_rows(Database *database, const char *sql)
{
    sqlite3_stmt *statement = NULL;
    int count = -1;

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

    if (sqlite3_step(statement) == SQLITE_ROW) {
        count = sqlite3_column_int(statement, 0);
    }

    sqlite3_finalize(statement);

    return count;
}

int main(void)
{
    Database database = {0};

    CHECK(
        database_open(&database, ":memory:") == SQLITE_OK,
        "Abre base de datos temporal"
    );

    const char *schema =
        "PRAGMA foreign_keys = ON;"

        "CREATE TABLE countries ("
        "id INTEGER PRIMARY KEY,"
        "code TEXT NOT NULL UNIQUE,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE teams ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE seasons ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE players ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL,"
        "first_name TEXT,"
        "last_name TEXT,"
        "date_of_birth TEXT,"
        "nationality_id INTEGER REFERENCES countries(id),"
        "position TEXT,"
        "photo_url TEXT,"
        "created_at TEXT DEFAULT CURRENT_TIMESTAMP"
        ");"

        "CREATE TABLE team_players ("
        "id INTEGER PRIMARY KEY,"
        "team_id INTEGER NOT NULL REFERENCES teams(id),"
        "player_id INTEGER NOT NULL REFERENCES players(id),"
        "season_id INTEGER REFERENCES seasons(id),"
        "shirt_number INTEGER,"
        "position TEXT,"
        "joined_at TEXT,"
        "left_at TEXT,"
        "UNIQUE(team_id, player_id, season_id)"
        ");"

        "INSERT INTO countries (id, code, name) "
        "VALUES (1, 'BR', 'Brazil'), (2, 'AR', 'Argentina');"

        "INSERT INTO teams (id, name) "
        "VALUES (10, 'Real Madrid'), (20, 'Arsenal');"

        "INSERT INTO seasons (id, competition_id, name) "
        "VALUES (100, 1, '2025'), (200, 2, '2025');";

    CHECK(
        database_execute(&database, schema) == SQLITE_OK,
        "Crea esquema de prueba"
    );

    Player player = {0};

    snprintf(player.name, sizeof(player.name), "Vinicius Junior");
    snprintf(player.first_name, sizeof(player.first_name), "Vinicius");
    snprintf(player.last_name, sizeof(player.last_name), "Junior");
    snprintf(player.date_of_birth, sizeof(player.date_of_birth), "2000-07-12");
    snprintf(player.nationality_code, sizeof(player.nationality_code), "BR");
    snprintf(player.position, sizeof(player.position), "Attacker");
    snprintf(player.photo_url, sizeof(player.photo_url),
        "https://example.com/vinicius.png");

    int created_id = 0;

    CHECK(
        player_repository_create(
            &database,
            &player,
            &created_id
        ) == SQLITE_OK,
        "Crea jugador"
    );

    CHECK(created_id > 0, "Genera identificador interno");

    Player retrieved = {0};

    CHECK(
        player_repository_get_by_id(
            &database,
            created_id,
            &retrieved
        ) == SQLITE_OK,
        "Consulta jugador por identificador"
    );

    CHECK(
        strcmp(retrieved.name, "Vinicius Junior") == 0,
        "Recupera nombre del jugador"
    );

    CHECK(
        strcmp(retrieved.first_name, "Vinicius") == 0 &&
        strcmp(retrieved.last_name, "Junior") == 0,
        "Recupera nombre y apellido"
    );

    CHECK(
        strcmp(retrieved.nationality_code, "BR") == 0,
        "Recupera nacionalidad"
    );

    CHECK(
        strcmp(retrieved.position, "Attacker") == 0,
        "Recupera posición"
    );

    CHECK(
        strcmp(retrieved.date_of_birth, "2000-07-12") == 0,
        "Recupera fecha de nacimiento"
    );

    Player updated = {0};

    updated.id = created_id;

    snprintf(updated.name, sizeof(updated.name), "Vinicius Junior Jr");
    snprintf(updated.first_name, sizeof(updated.first_name), "Vinicius");
    snprintf(updated.last_name, sizeof(updated.last_name), "Junior");
    snprintf(updated.date_of_birth, sizeof(updated.date_of_birth), "2000-07-12");
    snprintf(updated.nationality_code, sizeof(updated.nationality_code), "BR");
    snprintf(updated.position, sizeof(updated.position), "Left Winger");
    snprintf(updated.photo_url, sizeof(updated.photo_url),
        "https://example.com/vinicius-new.png");

    CHECK(
        player_repository_update(
            &database,
            &updated
        ) == SQLITE_OK,
        "Actualiza jugador"
    );

    memset(&retrieved, 0, sizeof(retrieved));

    CHECK(
        player_repository_get_by_id(
            &database,
            created_id,
            &retrieved
        ) == SQLITE_OK &&
        strcmp(retrieved.name, "Vinicius Junior Jr") == 0,
        "Verifica actualización del jugador"
    );

    CHECK(
        strcmp(retrieved.position, "Left Winger") == 0,
        "Actualiza posición correctamente"
    );

    Player second = {0};

    snprintf(second.name, sizeof(second.name), "Lionel Messi");
    snprintf(second.first_name, sizeof(second.first_name), "Lionel");
    snprintf(second.last_name, sizeof(second.last_name), "Messi");
    snprintf(second.nationality_code, sizeof(second.nationality_code), "AR");
    snprintf(second.position, sizeof(second.position), "Forward");

    int second_id = 0;

    CHECK(
        player_repository_create(
            &database,
            &second,
            &second_id
        ) == SQLITE_OK,
        "Crea segundo jugador"
    );

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM players") == 2,
        "Guarda dos jugadores"
    );

    CHECK(
        database_execute(
            &database,
            "INSERT INTO team_players "
            "(team_id, player_id, season_id, shirt_number, position) "
            "VALUES "
            "(10, 1, 100, 7, 'Left Winger'), "
            "(10, 2, 100, 10, 'Forward'), "
            "(20, 1, 200, 7, 'Left Winger');"
        ) == SQLITE_OK,
        "Relaciona jugadores con equipos y temporadas"
    );

    Player team_players[10] = {0};

    CHECK(
        player_repository_get_by_team(
            &database,
            10,
            100,
            team_players,
            10
        ) == 2,
        "Consulta plantilla de Real Madrid"
    );

    memset(team_players, 0, sizeof(team_players));

    CHECK(
        player_repository_get_by_team(
            &database,
            20,
            200,
            team_players,
            10
        ) == 1 &&
        strcmp(team_players[0].name, "Vinicius Junior Jr") == 0,
        "Consulta jugador en otro equipo y temporada"
    );

    Player all_players[10] = {0};

    CHECK(
        player_repository_get_all(
            &database,
            all_players,
            10
        ) == 2,
        "Consulta todos los jugadores"
    );

    memset(all_players, 0, sizeof(all_players));

    CHECK(
        player_repository_search(
            &database,
            "messi",
            all_players,
            10
        ) == 1 &&
        strcmp(all_players[0].name, "Lionel Messi") == 0,
        "Busca jugadores por nombre"
    );

    memset(all_players, 0, sizeof(all_players));

    CHECK(
        player_repository_search(
            &database,
            "vinicius",
            all_players,
            10
        ) == 1,
        "Busca jugadores sin distinguir mayúsculas"
    );

    CHECK(
        player_repository_get_by_id(
            &database,
            9999,
            &retrieved
        ) == SQLITE_NOTFOUND,
        "Rechaza jugador inexistente"
    );

    CHECK(
        player_repository_update(
            &database,
            &(Player){
                .id = 9999,
                .name = "Inexistente"
            }
        ) == SQLITE_NOTFOUND,
        "Rechaza actualización de jugador inexistente"
    );

    CHECK(
        player_repository_create(
            &database,
            &(Player){0},
            NULL
        ) == SQLITE_MISUSE,
        "Rechaza jugador sin nombre"
    );

    CHECK(
        player_repository_get_by_team(
            &database,
            0,
            100,
            NULL,
            0
        ) == 0,
        "Rechaza consulta con equipo inválido"
    );

    database_close(&database);

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
