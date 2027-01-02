
#include "api/api_standings_mapper.h"

#include <stdio.h>
#include <string.h>
#include <json-c/json.h>

static int passed = 0;
static int failed = 0;

#define TEST(name, condition) do { \
    if (condition) { \
        printf("[OK] %s\n", name); \
        passed++; \
    } else { \
        printf("[ERROR] %s\n", name); \
        failed++; \
    } \
} while (0)

static const char *valid_json =
"{"
"  \"league\": {"
"    \"id\": 39,"
"    \"season\": 2025,"
"    \"standings\": [["
"      {"
"        \"rank\": 1,"
"        \"team\": {"
"          \"id\": 42,"
"          \"name\": \"Arsenal\","
"          \"logo\": \"https://example.com/arsenal.png\""
"        },"
"        \"points\": 75,"
"        \"goalsDiff\": 35,"
"        \"all\": {"
"          \"played\": 30,"
"          \"win\": 23,"
"          \"draw\": 6,"
"          \"lose\": 1,"
"          \"goals\": {"
"            \"for\": 70,"
"            \"against\": 35"
"          }"
"        }"
"      },"
"      {"
"        \"rank\": 2,"
"        \"team\": {"
"          \"id\": 33,"
"          \"name\": \"Manchester United\","
"          \"logo\": \"https://example.com/manutd.png\""
"        },"
"        \"points\": 60,"
"        \"goalsDiff\": 12,"
"        \"all\": {"
"          \"played\": 30,"
"          \"win\": 18,"
"          \"draw\": 6,"
"          \"lose\": 6,"
"          \"goals\": {"
"            \"for\": 55,"
"            \"against\": 43"
"          }"
"        }"
"      }"
"    ]]"
"  }"
"}";

static struct json_object *parse_json(const char *json)
{
    return json_tokener_parse(json);
}

int main(void)
{
    printf("\n====================================\n");
    printf(" FUTBOLHUB - API STANDINGS MAPPER\n");
    printf("====================================\n\n");

    ApiStandings result;

    /* 1. JSON válido */
    struct json_object *root = parse_json(valid_json);

    TEST(
        "Acepta JSON valido",
        root != NULL &&
        api_standings_mapper_read(root, &result) == 0
    );

    if (root != NULL) {
        json_object_put(root);
    }

    /* 2. Datos generales */
    TEST(
        "Lee identificador de competicion",
        result.external_league_id == 39
    );

    TEST(
        "Lee temporada",
        result.season_year == 2025
    );

    TEST(
        "Lee cantidad de equipos",
        result.standing_count == 2
    );

    /* 3. Primer equipo */
    TEST(
        "Lee posicion del Arsenal",
        result.standings[0].position == 1
    );

    TEST(
        "Lee identificador del Arsenal",
        result.standings[0].external_team_id == 42
    );

    TEST(
        "Lee nombre del Arsenal",
        strcmp(result.standings[0].team_name, "Arsenal") == 0
    );

    TEST(
        "Lee puntos del Arsenal",
        result.standings[0].points == 75
    );

    TEST(
        "Calcula diferencia de goles",
        result.standings[0].goal_difference == 35
    );

    TEST(
        "Lee estadisticas de victorias y derrotas",
        result.standings[0].won == 23 &&
        result.standings[0].drawn == 6 &&
        result.standings[0].lost == 1
    );

    /* 4. Segundo equipo */
    TEST(
        "Lee segundo equipo",
        strcmp(
            result.standings[1].team_name,
            "Manchester United"
        ) == 0
    );

    TEST(
        "Lee logo del equipo",
        strcmp(
            result.standings[0].logo_url,
            "https://example.com/arsenal.png"
        ) == 0
    );

    /* 5. JSON incorrecto */
    root = parse_json(
        "{\"league\":{\"id\":39,\"season\":2025,\"standings\":[]}}"
    );

    TEST(
        "Rechaza clasificacion vacia",
        root != NULL &&
        api_standings_mapper_read(root, &result) != 0
    );

    if (root != NULL) {
        json_object_put(root);
    }

    /* 6. Equipo sin nombre */
    root = parse_json(
        "{"
        "\"league\":{"
        "\"id\":39,"
        "\"season\":2025,"
        "\"standings\":[["
        "{"
        "\"rank\":1,"
        "\"team\":{\"id\":42},"
        "\"points\":10,"
        "\"goalsDiff\":0,"
        "\"all\":{"
        "\"played\":2,"
        "\"win\":1,"
        "\"draw\":1,"
        "\"lose\":0,"
        "\"goals\":{\"for\":2,\"against\":2}"
        "}"
        "}"
        "]]"
        "}"
        "}"
    );

    TEST(
        "Rechaza equipo sin nombre",
        root != NULL &&
        api_standings_mapper_read(root, &result) != 0
    );

    if (root != NULL) {
        json_object_put(root);
    }

    /* 7. Estadísticas inconsistentes */
    root = parse_json(
        "{"
        "\"league\":{"
        "\"id\":39,"
        "\"season\":2025,"
        "\"standings\":[["
        "{"
        "\"rank\":1,"
        "\"team\":{\"id\":42,\"name\":\"Arsenal\"},"
        "\"points\":10,"
        "\"goalsDiff\":0,"
        "\"all\":{"
        "\"played\":10,"
        "\"win\":5,"
        "\"draw\":2,"
        "\"lose\":1,"
        "\"goals\":{\"for\":10,\"against\":10}"
        "}"
        "}"
        "]]"
        "}"
        "}"
    );

    TEST(
        "Rechaza estadisticas inconsistentes",
        root != NULL &&
        api_standings_mapper_read(root, &result) != 0
    );

    if (root != NULL) {
        json_object_put(root);
    }

    /* 8. Argumentos inválidos */
    TEST(
        "Rechaza argumentos nulos",
        api_standings_mapper_read(NULL, &result) != 0 &&
        api_standings_mapper_read(NULL, NULL) != 0
    );

    printf("\nResultados: %d correctas, %d fallidas.\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}
