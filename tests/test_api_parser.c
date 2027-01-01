
#include "api/api_parser.h"

#include <stdio.h>
#include <stdlib.h>

static int passed = 0;
static int failed = 0;

static void check(int condition, const char *description)
{
    if (condition) {
        printf("[OK] %s\n", description);
        passed++;
    } else {
        printf("[ERROR] %s\n", description);
        failed++;
    }
}

int main(void)
{
    printf("\n====================================\n");
    printf(" FUTBOLHUB - API JSON PARSER TEST\n");
    printf("====================================\n\n");

    ApiParsedResponse parsed;

    /*
     * Prueba 1: respuesta válida.
     */
    const char *valid_json =
        "{"
        "\"get\":\"leagues\","
        "\"results\":2,"
        "\"paging\":{\"current\":1,\"total\":1},"
        "\"response\":["
            "{\"league\":{\"id\":39,\"name\":\"Premier League\"}},"
            "{\"league\":{\"id\":140,\"name\":\"La Liga\"}}"
        "],"
        "\"errors\":[]"
        "}";

    int result = api_parser_parse(valid_json, &parsed);

    check(
        result == 0 && parsed.valid,
        "Interpreta correctamente un JSON valido."
    );

    check(
        parsed.results == 2,
        "Obtiene correctamente el numero de resultados."
    );

    check(
        parsed.response != NULL &&
        json_object_array_length(parsed.response) == 2,
        "Obtiene correctamente el array response."
    );

    check(
        parsed.current_page == 1 &&
        parsed.total_pages == 1,
        "Interpreta correctamente la paginacion."
    );

    api_parser_cleanup(&parsed);

    /*
     * Prueba 2: respuesta con error del proveedor.
     */
    const char *error_json =
        "{"
        "\"get\":\"leagues\","
        "\"results\":0,"
        "\"errors\":{\"token\":\"Invalid API key\"},"
        "\"response\":[],"
        "\"paging\":{\"current\":1,\"total\":1}"
        "}";

    result = api_parser_parse(error_json, &parsed);

    check(
        result == 0 &&
        parsed.errors != NULL,
        "Reconoce respuestas con errores de API."
    );

    api_parser_cleanup(&parsed);

    /*
     * Prueba 3: JSON mal formado.
     */
    result = api_parser_parse(
        "{\"response\":[}",
        &parsed
    );

    check(
        result == -1,
        "Rechaza JSON mal formado."
    );

    /*
     * Prueba 4: raiz incorrecta.
     */
    result = api_parser_parse(
        "[1,2,3]",
        &parsed
    );

    check(
        result == -1,
        "Rechaza una raiz que no es un objeto."
    );

    /*
     * Prueba 5: response incorrecto.
     */
    result = api_parser_parse(
        "{\"response\":\"incorrecto\"}",
        &parsed
    );

    check(
        result == -1,
        "Rechaza un campo response con tipo incorrecto."
    );

    /*
     * Prueba 6: respuesta vacia.
     */
    result = api_parser_parse("", &parsed);

    check(
        result == -1,
        "Rechaza una respuesta vacia."
    );

    printf("\n====================================\n");
    printf(" PRUEBAS CORRECTAS: %d\n", passed);
    printf(" PRUEBAS FALLIDAS:  %d\n", failed);
    printf("====================================\n");

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
