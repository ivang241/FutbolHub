
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sqlite3.h>

#include "database/database.h"
#include "sports/standing.h"
#include "sports/standing_repository.h"

static int passed = 0;
static int failed = 0;

#define CHECK(condition, description) do { \
    if (condition) { \
        printf("[OK] %s\n", description); \
        passed++; \
    } else { \
        printf("[ERROR] %s\n", description); \
        failed++; \
    } \
} while (0)


static int setup_database(Database *database)
{
    const char *schema =
        "PRAGMA foreign_keys = ON;"

        "CREATE TABLE countries ("
        "id INTEGER PRIMARY KEY,"
        "code TEXT NOT NULL UNIQUE,"
        "name TEXT NOT NULL,"
        "region INTEGER NOT NULL"
        ");"

        "CREATE TABLE competitions ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE seasons ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL REFERENCES competitions(id),"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE teams ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE standings ("
        "id INTEGER PRIMARY KEY,"
        "season_id INTEGER NOT NULL REFERENCES seasons(id) "
        "ON DELETE CASCADE,"
        "team_id INTEGER NOT NULL REFERENCES teams(id) "
        "ON DELETE CASCADE,"
        "position INTEGER NOT NULL,"
        "played INTEGER NOT NULL DEFAULT 0,"
        "won INTEGER NOT NULL DEFAULT 0,"
        "drawn INTEGER NOT NULL DEFAULT 0,"
        "lost INTEGER NOT NULL DEFAULT 0,"
        "goals_for INTEGER NOT NULL DEFAULT 0,"
        "goals_against INTEGER NOT NULL DEFAULT 0,"
        "goal_difference INTEGER NOT NULL DEFAULT 0,"
        "points INTEGER NOT NULL DEFAULT 0,"
        "updated_at TEXT,"
        "UNIQUE(season_id, team_id)"
        ");"

        "INSERT INTO competitions(id,name) "
        "VALUES(1,'Premier League');"

        "INSERT INTO seasons(id,competition_id,name) "
        "VALUES(100,1,'2025');"

        "INSERT INTO teams(id,name) VALUES"
        "(10,'Arsenal'),"
        "(20,'Liverpool'),"
        "(30,'Manchester City');";

    int result = database_open(database, ":memory:");

    if (result != SQLITE_OK) {
        return result;
    }

    return database_execute(database, schema);
}


static Standing create_standing(
    int team_id,
    int position,
    int played,
    int won,
    int drawn,
    int lost,
    int goals_for,
    int goals_against,
    int points
)
{
    Standing standing = {0};

    standing.season_id = 100;
    standing.team_id = team_id;
    standing.position = position;
    standing.played = played;
    standing.won = won;
    standing.drawn = drawn;
    standing.lost = lost;
    standing.goals_for = goals_for;
    standing.goals_against = goals_against;
    standing.goal_difference = goals_for - goals_against;
    standing.points = points;

    return standing;
}

int main(void)
{
    Database database = {0};

    printf("\n====================================\n");
    printf(" FUTBOLHUB - STANDING REPOSITORY TEST\n");
    printf("====================================\n\n");

    int setup_result = setup_database(&database);

    CHECK(
        database_get_connection(&database) != NULL &&
        setup_result != SQLITE_MISUSE,
        "Crea base de datos temporal"
    );

    if (database_get_connection(&database) == NULL) {
        printf("No fue posible inicializar SQLite.\n");
        return EXIT_FAILURE;
    }

    Standing arsenal = create_standing(
        10, 1, 20, 15, 3, 2, 45, 18, 48
    );

    Standing liverpool = create_standing(
        20, 2, 20, 14, 4, 2, 42, 20, 46
    );

    Standing city = create_standing(
        30, 3, 20, 12, 4, 4, 39, 22, 40
    );

    CHECK(
        standing_repository_save(&database, &arsenal) == SQLITE_OK,
        "Guarda clasificación de Arsenal"
    );

    CHECK(
        standing_repository_save(&database, &liverpool) == SQLITE_OK,
        "Guarda clasificación de Liverpool"
    );

    CHECK(
        standing_repository_save(&database, &city) == SQLITE_OK,
        "Guarda clasificación de Manchester City"
    );

    Standing result = {0};

    CHECK(
        standing_repository_get_by_team(
            &database, 100, 10, &result
        ) == SQLITE_OK,
        "Consulta clasificación por equipo"
    );

    CHECK(
        result.team_id == 10 &&
        result.position == 1 &&
        result.points == 48,
        "Recupera correctamente los datos de Arsenal"
    );

    Standing standings[10] = {0};

    size_t count = standing_repository_get_by_season(
        &database,
        100,
        standings,
        10
    );

    CHECK(
        count == 3,
        "Obtiene los tres equipos de la temporada"
    );

    CHECK(
        count == 3 &&
        standings[0].team_id == 10 &&
        standings[1].team_id == 20 &&
        standings[2].team_id == 30,
        "Ordena la clasificación por posición"
    );

    CHECK(
        standing_repository_get_by_team(
            &database, 100, 999, &result
        ) == SQLITE_NOTFOUND,
        "Devuelve NOTFOUND para un equipo inexistente"
    );

    Standing updated_arsenal = create_standing(
        10, 1, 21, 16, 3, 2, 48, 19, 51
    );

    CHECK(
        standing_repository_save(
            &database, &updated_arsenal
        ) == SQLITE_OK,
        "Actualiza la clasificación existente"
    );

    CHECK(
        standing_repository_get_by_team(
            &database, 100, 10, &result
        ) == SQLITE_OK &&
        result.played == 21 &&
        result.points == 51 &&
        result.goals_for == 48,
        "Conserva los datos actualizados"
    );

    count = standing_repository_get_by_season(
        &database,
        100,
        standings,
        10
    );

    CHECK(
        count == 3,
        "No duplica equipos al actualizar"
    );

    Standing invalid = create_standing(
        10, 1, 10, 8, 2, 1, 20, 10, 26
    );

    CHECK(
        standing_repository_save(
            &database, &invalid
        ) == SQLITE_CONSTRAINT,
        "Rechaza estadísticas con partidos inconsistentes"
    );

    invalid = create_standing(
        10, 1, 10, 8, 2, 0, 20, 10, 26
    );

    invalid.goal_difference = 99;

    CHECK(
        standing_repository_save(
            &database, &invalid
        ) == SQLITE_CONSTRAINT,
        "Rechaza una diferencia de goles incorrecta"
    );

    invalid = create_standing(
        10, 0, 20, 15, 3, 2, 45, 18, 48
    );

    CHECK(
        standing_repository_save(
            &database, &invalid
        ) == SQLITE_MISUSE,
        "Rechaza una posición inválida"
    );

    CHECK(
        standing_repository_get_by_season(
            &database, 100, standings, 2
        ) == 2,
        "Respeta la capacidad del arreglo de resultados"
    );

    CHECK(
        standing_repository_delete_by_season(
            &database, 100
        ) == SQLITE_OK,
        "Elimina la clasificación de una temporada"
    );

    CHECK(
        standing_repository_get_by_season(
            &database, 100, standings, 10
        ) == 0,
        "Confirma que la clasificación fue eliminada"
    );

    database_close(&database);

    printf("\nResultados: %d correctas, %d fallidas.\n",
           passed, failed);

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
