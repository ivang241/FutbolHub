
#ifndef FUTBOLHUB_API_PARSER_H
#define FUTBOLHUB_API_PARSER_H

#include <json-c/json.h>

typedef struct {
    struct json_object *root;
    struct json_object *response;
    struct json_object *errors;

    int results;
    int current_page;
    int total_pages;

    char error[256];
    int valid;
} ApiParsedResponse;

/*
 * Interpreta una respuesta JSON de API-Football.
 *
 * Devuelve:
 *  0: JSON válido.
 * -1: JSON inválido o estructura incorrecta.
 *
 * Los objetos response y errors son referencias
 * internas. No deben liberarse por separado.
 */
int api_parser_parse(
    const char *json,
    ApiParsedResponse *parsed
);

/*
 * Libera toda la memoria utilizada por el parser.
 */
void api_parser_cleanup(ApiParsedResponse *parsed);

#endif
