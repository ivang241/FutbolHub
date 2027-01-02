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


static void test_player_mapper(void)
{
    const char *json =
        "{"
        "  \"player\": {"
        "    \"id\": 276,"
        "    \"name\": \"Kylian Mbappe\","
        "    \"firstname\": \"Kylian\","
        "    \"lastname\": \"Mbappe\","
        "    \"age\": 27,"
        "    \"birth\": {"
        "      \"date\": \"1998-12-20\""
        "    },"
        "    \"nationality\": \"France\","
        "    \"position\": \"Attacker\","
        "    \"photo\": \"https://example.com/mbappe.png\""
        "  }"
        "}";

    struct json_object *item = json_tokener_parse(json);
    ApiPlayer player = {0};

    CHECK(item != NULL, "JSON de jugador válido");

    CHECK(
        api_mapper_read_player(item, &player) == 0,
        "Conversión de jugador correcta"
    );

    CHECK(
        player.external_id == 276,
        "ID externo del jugador correcto"
    );

    CHECK(
        strcmp(player.name, "Kylian Mbappe") == 0,
        "Nombre completo correcto"
    );

    CHECK(
        strcmp(player.first_name, "Kylian") == 0,
        "Nombre de pila correcto"
    );

    CHECK(
        strcmp(player.last_name, "Mbappe") == 0,
        "Apellido correcto"
    );

    CHECK(
        strcmp(player.date_of_birth, "1998-12-20") == 0,
        "Fecha de nacimiento correcta"
    );

    CHECK(
        strcmp(player.nationality, "France") == 0,
        "Nacionalidad correcta"
    );

    CHECK(
        strcmp(player.position, "Attacker") == 0,
        "Posición correcta"
    );

    CHECK(
        strcmp(
            player.photo_url,
            "https://example.com/mbappe.png"
        ) == 0,
        "Fotografía correcta"
    );

    const char *statistics_json =
        "{"
        "  \"player\": {"
        "    \"id\": 33,"
        "    \"name\": \"Player Example\""
        "  },"
        "  \"statistics\": [{"
        "    \"games\": {"
        "      \"position\": \"Defender\""
        "    }"
        "  }]"
        "}";

    struct json_object *statistics_item =
        json_tokener_parse(statistics_json);

    ApiPlayer statistics_player = {0};

    CHECK(
        api_mapper_read_player(
            statistics_item,
            &statistics_player
        ) == 0 &&
        strcmp(statistics_player.position, "Defender") == 0,
        "Lee posición desde statistics cuando está disponible"
    );

    CHECK(
        api_mapper_read_player(NULL, &player) == -1,
        "Rechaza jugador nulo"
    );

    struct json_object *invalid =
        json_tokener_parse("{\"statistics\":[]}");

    CHECK(
        api_mapper_read_player(invalid, &player) == -1,
        "Rechaza respuesta sin objeto player"
    );

    struct json_object *missing_id =
        json_tokener_parse(
            "{\"player\":{\"name\":\"Jugador\"}}"
        );

    CHECK(
        api_mapper_read_player(missing_id, &player) == -1,
        "Rechaza jugador sin ID externo"
    );

    struct json_object *missing_name =
        json_tokener_parse(
            "{\"player\":{\"id\":100}}"
        );

    CHECK(
        api_mapper_read_player(missing_name, &player) == -1,
        "Rechaza jugador sin nombre"
    );

    if (item != NULL) {
        json_object_put(item);
    }

    if (statistics_item != NULL) {
        json_object_put(statistics_item);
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

static void test_match_mapper(void)
{
    const char *json =
        "{"
        "\"fixture\":{"
            "\"id\":123456,"
            "\"date\":\"2026-12-30T20:00:00+00:00\","
            "\"status\":{\"short\":\"FT\"},"
            "\"venue\":{\"name\":\"Santiago Bernabeu\"}"
        "},"
        "\"league\":{"
            "\"id\":140,"
            "\"season\":2026"
        "},"
        "\"teams\":{"
            "\"home\":{\"id\":541,\"name\":\"Real Madrid\"},"
            "\"away\":{\"id\":529,\"name\":\"Barcelona\"}"
        "},"
        "\"goals\":{\"home\":3,\"away\":1}"
        "}";

    struct json_object *item = json_tokener_parse(json);
    ApiMatch match = {0};

    CHECK(item != NULL, "JSON de partido válido");

    CHECK(
        api_mapper_read_match(item, &match) == 0,
        "Convierte partido correctamente"
    );

    CHECK(
        match.external_id == 123456,
        "ID externo del partido correcto"
    );

    CHECK(
        match.competition_external_id == 140,
        "ID externo de competición correcto"
    );

    CHECK(
        match.season_year == 2026,
        "Temporada correcta"
    );

    CHECK(
        match.home_team_external_id == 541 &&
        match.away_team_external_id == 529,
        "Identificadores de equipos correctos"
    );

    CHECK(
        strcmp(match.match_date, "2026-12-30") == 0,
        "Fecha del partido correcta"
    );

    CHECK(
        strcmp(match.status, "FT") == 0,
        "Estado del partido correcto"
    );

    CHECK(
        match.has_score &&
        match.home_score == 3 &&
        match.away_score == 1,
        "Marcador correcto"
    );

    CHECK(
        strcmp(match.venue, "Santiago Bernabeu") == 0,
        "Estadio correcto"
    );

    CHECK(
        api_mapper_read_match(NULL, &match) == -1,
        "Rechaza partido nulo"
    );

    struct json_object *invalid =
        json_tokener_parse("{\"fixture\":{}}");

    CHECK(
        api_mapper_read_match(invalid, &match) == -1,
        "Rechaza partido sin identificador"
    );

    const char *unplayed_json =
        "{"
        "\"fixture\":{"
            "\"id\":123457,"
            "\"date\":\"2026-12-31T20:00:00+00:00\","
            "\"status\":{\"short\":\"NS\"}"
        "},"
        "\"league\":{\"id\":140,\"season\":2026},"
        "\"teams\":{"
            "\"home\":{\"id\":541},"
            "\"away\":{\"id\":529}"
        "},"
        "\"goals\":{\"home\":null,\"away\":null}"
        "}";

    struct json_object *unplayed =
        json_tokener_parse(unplayed_json);

    ApiMatch scheduled = {0};

    CHECK(
        api_mapper_read_match(unplayed, &scheduled) == 0,
        "Acepta partido sin jugar"
    );

    CHECK(
        !scheduled.has_score,
        "No inventa marcador para partido pendiente"
    );

    if (item != NULL) json_object_put(item);
    if (invalid != NULL) json_object_put(invalid);
    if (unplayed != NULL) json_object_put(unplayed);
}


int main(void)
{
    printf("\n====================================\n");
    printf(" FUTBOLHUB - API MAPPERS TEST\n");
    printf("====================================\n\n");

    test_league_mapper();
    test_team_mapper();
    test_player_mapper();
    test_match_mapper();

    printf(
        "\nResultados: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}