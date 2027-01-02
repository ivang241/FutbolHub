#include "api/api_mappers.h"

#include <stdio.h>
#include <string.h>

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

static void test_league_mapper(void)
{
    const char *json =
        "{"
        "  \"league\": {"
        "    \"id\": 39,"
        "    \"name\": \"Premier League\","
        "    \"type\": \"League\""
        "  },"
        "  \"country\": {"
        "    \"name\": \"England\","
        "    \"code\": \"GB\""
        "  },"
        "  \"seasons\": ["
        "    {\"year\": 2024, \"current\": false},"
        "    {\"year\": 2025, \"current\": true}"
        "  ]"
        "}";

    struct json_object *item = json_tokener_parse(json);
    ApiLeague league = {0};

    CHECK(item != NULL, "JSON de liga válido");

    CHECK(
        api_mapper_read_league(item, &league) == 0,
        "Conversión de liga correcta"
    );

    CHECK(league.external_id == 39, "ID externo de liga correcto");

    CHECK(
        strcmp(league.name, "Premier League") == 0,
        "Nombre de liga correcto"
    );

    CHECK(
        strcmp(league.type, "League") == 0,
        "Tipo de competición correcto"
    );

    CHECK(
        strcmp(league.country_name, "England") == 0,
        "Nombre del país correcto"
    );

    CHECK(
        strcmp(league.country_code, "GB") == 0,
        "Código del país correcto"
    );

    CHECK(league.season_count == 2, "Detecta dos temporadas");

    CHECK(
        league.current_season == 2025,
        "Temporada actual correcta"
    );

    CHECK(
        league.seasons[0].year == 2024 &&
        league.seasons[0].is_current == 0,
        "Primera temporada correcta"
    );

    CHECK(
        league.seasons[1].year == 2025 &&
        league.seasons[1].is_current == 1,
        "Segunda temporada correcta"
    );

    CHECK(
        api_mapper_read_league(NULL, &league) == -1,
        "Rechaza liga nula"
    );

    struct json_object *invalid =
        json_tokener_parse("{\"country\":{}}");

    CHECK(
        api_mapper_read_league(invalid, &league) == -1,
        "Rechaza respuesta sin liga"
    );

    if (item != NULL) {
        json_object_put(item);
    }

    if (invalid != NULL) {
        json_object_put(invalid);
    }
}

static void test_team_mapper(void)
{
    const char *json =
        "{"
        "  \"team\": {"
        "    \"id\": 33,"
        "    \"name\": \"Manchester United\","
        "    \"code\": \"MUN\","
        "    \"country\": \"England\","
        "    \"founded\": 1878,"
        "    \"national\": false,"
        "    \"logo\": \"https://example.com/manchester.png\""
        "  },"
        "  \"venue\": {"
        "    \"name\": \"Old Trafford\""
        "  }"
        "}";

    struct json_object *item = json_tokener_parse(json);
    ApiTeam team = {0};

    CHECK(item != NULL, "JSON de equipo válido");

    CHECK(
        api_mapper_read_team(item, &team) == 0,
        "Conversión de equipo correcta"
    );

    CHECK(team.external_id == 33, "ID externo de equipo correcto");

    CHECK(
        strcmp(team.name, "Manchester United") == 0,
        "Nombre de equipo correcto"
    );

    CHECK(
        strcmp(team.code, "MUN") == 0,
        "Código de equipo correcto"
    );

    CHECK(
        strcmp(team.country_name, "England") == 0,
        "País del equipo correcto"
    );

    CHECK(
        team.founded == 1878,
        "Año de fundación correcto"
    );

    CHECK(
        strcmp(
            team.logo_url,
            "https://example.com/manchester.png"
        ) == 0,
        "URL del escudo correcta"
    );

    CHECK(
        api_mapper_read_team(NULL, &team) == -1,
        "Rechaza equipo nulo"
    );

    struct json_object *invalid =
        json_tokener_parse("{\"venue\":{}}");

    CHECK(
        api_mapper_read_team(invalid, &team) == -1,
        "Rechaza respuesta sin equipo"
    );

    struct json_object *missing_id =
        json_tokener_parse(
            "{\"team\":{\"name\":\"Manchester United\"}}"
        );

    CHECK(
        api_mapper_read_team(missing_id, &team) == -1,
        "Rechaza equipo sin ID externo"
    );

    struct json_object *missing_name =
        json_tokener_parse(
            "{\"team\":{\"id\":33}}"
        );

    CHECK(
        api_mapper_read_team(missing_name, &team) == -1,
        "Rechaza equipo sin nombre"
    );

    if (item != NULL) {
        json_object_put(item);
    }

    if (invalid != NULL) {
        json_object_put(invalid);
    }

    if (missing_id != NULL) {
        json_object_put(missing_id);
    }

    if (missing_name != NULL) {
        json_object_put(missing_name);
    }
}

int main(void)
{
    printf("\n====================================\n");
    printf(" FUTBOLHUB - API MAPPERS TEST\n");
    printf("====================================\n\n");

    test_league_mapper();
    test_team_mapper();

    printf(
        "\nResultados: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}