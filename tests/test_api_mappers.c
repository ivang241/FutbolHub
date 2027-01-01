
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

int main(void)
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

    struct json_object *item =
        json_tokener_parse(json);

    ApiLeague league = {0};

    CHECK(item != NULL, "JSON de prueba válido");

    CHECK(
        api_mapper_read_league(item, &league) == 0,
        "Conversión de liga correcta"
    );

    CHECK(
        league.external_id == 39,
        "Identificador externo correcto"
    );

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

    CHECK(
        league.season_count == 2,
        "Se detectaron las dos temporadas"
    );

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
        "Rechaza un objeto nulo"
    );

    struct json_object *invalid =
        json_tokener_parse("{\"country\":{}}");

    CHECK(
        api_mapper_read_league(invalid, &league) == -1,
        "Rechaza una respuesta sin liga"
    );

    if (item != NULL) {
        json_object_put(item);
    }

    if (invalid != NULL) {
        json_object_put(invalid);
    }

    printf("\nResultados: %d correctas, %d fallidas.\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}
