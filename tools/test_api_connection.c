
#include <stdio.h>
#include <string.h>
#include <json-c/json.h>

#include "api/api_client.h"

int main(void)
{
    ApiClient client = {0};
    ApiResponse response = {0};

    printf("=================================\n");
    printf("       FUTBOLHUB API TEST\n");
    printf("=================================\n");

    if (api_client_init(&client) != 0) {
        fprintf(stderr, "[ERROR] No se pudo inicializar ApiClient.\n");
        return 1;
    }

    printf("[OK] Cliente HTTP inicializado.\n");
    printf("[INFO] Consultando API-Football /status...\n");

    if (api_client_get(
            &client,
            "/status",
            &response
        ) != 0) {

        fprintf(
            stderr,
            "[ERROR] Fallo de transporte: %s\n",
            response.error
        );

        api_response_free(&response);
        api_client_cleanup(&client);
        return 1;
    }

    printf("[HTTP] Codigo recibido: %ld\n", response.http_status);

    if (response.http_status != 200) {
        fprintf(stderr, "[ERROR] La API no devolvio HTTP 200.\n");

        api_response_free(&response);
        api_client_cleanup(&client);
        return 1;
    }

    struct json_object *root = json_tokener_parse(
        response.body != NULL ? response.body : ""
    );

    if (root == NULL) {
        fprintf(stderr, "[ERROR] Respuesta JSON no valida.\n");

        api_response_free(&response);
        api_client_cleanup(&client);
        return 1;
    }

    struct json_object *errors = NULL;

    if (json_object_object_get_ex(root, "errors", &errors) &&
        json_object_get_type(errors) == json_type_object &&
        json_object_object_length(errors) > 0) {

        fprintf(stderr, "[ERROR] API-Football reporto errores.\n");

        json_object_put(root);
        api_response_free(&response);
        api_client_cleanup(&client);
        return 1;
    }

    struct json_object *results = NULL;

    if (json_object_object_get_ex(root, "results", &results)) {
        printf(
            "[OK] Respuesta valida. Resultados: %d\n",
            json_object_get_int(results)
        );
    }

    struct json_object *data = NULL;
    struct json_object *requests = NULL;
    struct json_object *current = NULL;
    struct json_object *limit = NULL;

    if (json_object_object_get_ex(root, "response", &data) &&
        json_object_object_get_ex(data, "requests", &requests)) {

        if (json_object_object_get_ex(requests, "current", &current) &&
            json_object_object_get_ex(requests, "limit_day", &limit)) {

            printf(
                "[CUOTA] Solicitudes utilizadas: %d / %d\n",
                json_object_get_int(current),
                json_object_get_int(limit)
            );
        }
    }

    printf("[SUCCESS] Conexion con API-Football verificada.\n");

    json_object_put(root);
    api_response_free(&response);
    api_client_cleanup(&client);

    return 0;
}
