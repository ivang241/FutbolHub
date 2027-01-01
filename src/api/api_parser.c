
#include "api/api_parser.h"

#include <stdio.h>
#include <string.h>
#include <limits.h>

static void set_error(
    ApiParsedResponse *parsed,
    const char *message
)
{
    snprintf(
        parsed->error,
        sizeof(parsed->error),
        "%s",
        message
    );
}

static int get_integer(
    struct json_object *object,
    const char *key,
    int *value
)
{
    struct json_object *field = NULL;

    if (!json_object_object_get_ex(object, key, &field)) {
        return 0;
    }

    if (!json_object_is_type(field, json_type_int)) {
        return -1;
    }

    int64_t number = json_object_get_int64(field);

    if (number < INT_MIN || number > INT_MAX) {
        return -1;
    }

    *value = (int)number;

    return 1;
}

int api_parser_parse(
    const char *json,
    ApiParsedResponse *parsed
)
{
    if (parsed == NULL) {
        return -1;
    }

    memset(parsed, 0, sizeof(*parsed));

    if (json == NULL || json[0] == '\0') {
        set_error(parsed, "Respuesta JSON vacia.");
        return -1;
    }

    size_t length = strlen(json);

    if (length > INT_MAX - 1) {
        set_error(parsed, "Respuesta JSON demasiado grande.");
        return -1;
    }

    struct json_tokener *tokener = json_tokener_new();

    if (tokener == NULL) {
        set_error(parsed, "No se pudo crear el parser JSON.");
        return -1;
    }

    json_tokener_set_flags(
        tokener,
        JSON_TOKENER_STRICT
    );

    parsed->root = json_tokener_parse_ex(
        tokener,
        json,
        (int)length + 1
    );

    enum json_tokener_error json_error =
        json_tokener_get_error(tokener);

    json_tokener_free(tokener);

    if (json_error != json_tokener_success ||
        parsed->root == NULL) {

        set_error(parsed, "JSON mal formado.");

        if (parsed->root != NULL) {
            json_object_put(parsed->root);
            parsed->root = NULL;
        }

        return -1;
    }

    if (!json_object_is_type(
            parsed->root,
            json_type_object
        )) {

        set_error(
            parsed,
            "La raiz JSON debe ser un objeto."
        );

        json_object_put(parsed->root);
        parsed->root = NULL;

        return -1;
    }

    /*
     * Obtener response.
     */
    if (json_object_object_get_ex(
            parsed->root,
            "response",
            &parsed->response
        )) {

        if (!json_object_is_type(
                parsed->response,
                json_type_array
            )) {

            set_error(
                parsed,
                "El campo response debe ser un array."
            );

            api_parser_cleanup(parsed);

            return -1;
        }
    }

    /*
     * Obtener errors.
     */
    json_object_object_get_ex(
        parsed->root,
        "errors",
        &parsed->errors
    );

    /*
     * Obtener cantidad de resultados.
     */
    int result_status = get_integer(
        parsed->root,
        "results",
        &parsed->results
    );

    if (result_status < 0 || parsed->results < 0) {
        set_error(
            parsed,
            "El campo results no es valido."
        );

        api_parser_cleanup(parsed);

        return -1;
    }

    /*
     * Obtener información de paginación.
     */
    struct json_object *paging = NULL;

    if (json_object_object_get_ex(
            parsed->root,
            "paging",
            &paging
        )) {

        if (!json_object_is_type(
                paging,
                json_type_object
            )) {

            set_error(
                parsed,
                "El campo paging debe ser un objeto."
            );

            api_parser_cleanup(parsed);

            return -1;
        }

        int current_status = get_integer(
            paging,
            "current",
            &parsed->current_page
        );

        int total_status = get_integer(
            paging,
            "total",
            &parsed->total_pages
        );

        if (current_status < 0 ||
            total_status < 0 ||
            parsed->current_page < 0 ||
            parsed->total_pages < 0) {

            set_error(
                parsed,
                "Informacion de paginacion no valida."
            );

            api_parser_cleanup(parsed);

            return -1;
        }
    }

    parsed->valid = 1;

    return 0;
}

void api_parser_cleanup(ApiParsedResponse *parsed)
{
    if (parsed == NULL) {
        return;
    }

    if (parsed->root != NULL) {
        json_object_put(parsed->root);
    }

    memset(parsed, 0, sizeof(*parsed));
}
