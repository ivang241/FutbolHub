
#include "api/api_client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int calls = 0;

static int mock_get(
    void *user_data,
    const char *endpoint,
    ApiResponse *response
)
{
    (void)user_data;

    calls++;

    if (endpoint == NULL || response == NULL) {
        return -1;
    }

    if (strcmp(endpoint, "/leagues?id=39") != 0) {
        return -1;
    }

    const char *json =
        "{\"errors\":{},"
        "\"results\":1,"
        "\"paging\":{\"current\":1,\"total\":1},"
        "\"response\":[{"
        "\"league\":{\"id\":39,\"name\":\"Premier League\","
        "\"type\":\"League\"},"
        "\"country\":{\"name\":\"England\",\"code\":\"GB\"},"
        "\"seasons\":[{\"year\":2025,\"current\":true}]"
        "}]}";

    response->body = malloc(strlen(json) + 1);

    if (response->body == NULL) {
        return -1;
    }

    strcpy(response->body, json);

    response->size = strlen(json);
    response->http_status = 200;
    response->transport_code = 0;

    return 0;
}

int main(void)
{
    int passed = 0;
    int failed = 0;

#define CHECK(condition, message) do { \
    if (condition) { \
        printf("[OK] %s\n", message); \
        passed++; \
    } else { \
        printf("[ERROR] %s\n", message); \
        failed++; \
    } \
} while (0)

    ApiClient client = {0};

    client.initialized = 1;
    client.test_get = mock_get;

    ApiResponse response = {0};

    CHECK(
        api_client_get(
            &client,
            "/leagues?id=39",
            &response
        ) == 0,
        "Transporte simulado ejecutado"
    );

    CHECK(
        calls == 1,
        "Se contabilizó una petición"
    );

    CHECK(
        response.http_status == 200,
        "Código HTTP simulado correcto"
    );

    CHECK(
        response.body != NULL &&
        strstr(response.body, "Premier League") != NULL,
        "Respuesta JSON recibida correctamente"
    );

    api_response_free(&response);

    CHECK(
        response.body == NULL,
        "Memoria de respuesta liberada"
    );

    CHECK(
        calls == 1,
        "No se realizaron peticiones adicionales"
    );

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
