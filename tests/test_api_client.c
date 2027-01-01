
#include "api/api_client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    printf(" FUTBOLHUB - API CLIENT TEST\n");
    printf("====================================\n\n");

    ApiClient client;

    /*
     * Prueba 1: sin API Key.
     */
    _putenv_s("FOOTBALL_API_KEY", "");

    int result = api_client_init(&client);

    check(
        result == -1,
        "Rechaza inicializacion sin API Key."
    );

    /*
     * Prueba 2: inicialización con una clave ficticia.
     * No se realiza ninguna petición.
     */
    _putenv_s(
    "FOOTBALL_API_KEY",
    "test-key-not-real"
);
    result = api_client_init(&client);

    check(
        result == 0 && client.initialized,
        "Inicializa correctamente con una clave configurada."
    );

    /*
     * Prueba 3: endpoint inválido.
     */
    ApiResponse response;

    result = api_client_get(
        &client,
        "https://example.com",
        &response
    );

    check(
        result == -1,
        "Rechaza URLs externas."
    );

    /*
     * Prueba 4: endpoint relativo inválido.
     */
    result = api_client_get(
        &client,
        "leagues?id=39",
        &response
    );

    check(
        result == -1,
        "Rechaza rutas sin barra inicial."
    );

    /*
     * Prueba 5: limpieza.
     */
    api_client_cleanup(&client);

    check(
        !client.initialized && client.handle == NULL,
        "Libera correctamente el cliente."
    );

    printf("\n====================================\n");
    printf(" PRUEBAS CORRECTAS: %d\n", passed);
    printf(" PRUEBAS FALLIDAS:  %d\n", failed);
    printf("====================================\n");

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
