
#ifndef FUTBOLHUB_API_CLIENT_H
#define FUTBOLHUB_API_CLIENT_H

#include <stddef.h>

typedef struct {
    char *body;
    size_t size;
    long http_status;
    int transport_code;
    char error[256];
} ApiResponse;

typedef int (*ApiClientGetOverride)(
    void *user_data,
    const char *endpoint,
    ApiResponse *response
);

typedef struct {
    void *handle;
    const char *api_key;
    int initialized;
    ApiClientGetOverride test_get;
    void *test_user_data;
} ApiClient;

/*
 * Inicializa el cliente utilizando la variable de entorno
 * FOOTBALL_API_KEY.
 *
 * Devuelve 0 si funciona, -1 si ocurre un error.
 */
int api_client_init(ApiClient *client);

/*
 * Realiza una petición GET a un endpoint de API-Football.
 *
 * Ejemplo:
 * /leagues?id=39
 *
 * Devuelve 0 si la comunicación HTTP se completó.
 * El código HTTP se consulta en response->http_status.
 */
int api_client_get(
    ApiClient *client,
    const char *endpoint,
    ApiResponse *response
);

/*
 * Libera los recursos de una respuesta.
 */
void api_response_free(ApiResponse *response);

/*
 * Libera el cliente HTTP.
 */
void api_client_cleanup(ApiClient *client);

#endif
