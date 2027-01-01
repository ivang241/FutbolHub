
#include "api/api_client.h"

#include <curl/curl.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define API_BASE_URL "https://v3.football.api-sports.io"
#define API_KEY_ENV "FOOTBALL_API_KEY"

typedef struct {
    char *data;
    size_t size;
} ResponseBuffer;

static size_t response_write_callback(
    void *contents,
    size_t size,
    size_t nmemb,
    void *user_data
)
{
    ResponseBuffer *buffer = user_data;

    if (size != 0 && nmemb > SIZE_MAX / size) {
        return 0;
    }

    size_t received = size * nmemb;

    if (received > SIZE_MAX - buffer->size - 1) {
        return 0;
    }

    char *new_data = realloc(
        buffer->data,
        buffer->size + received + 1
    );

    if (new_data == NULL) {
        return 0;
    }

    buffer->data = new_data;

    memcpy(
        buffer->data + buffer->size,
        contents,
        received
    );

    buffer->size += received;
    buffer->data[buffer->size] = '\0';

    return received;
}

int api_client_init(ApiClient *client)
{
    if (client == NULL) {
        return -1;
    }

    memset(client, 0, sizeof(*client));

    const char *api_key = getenv(API_KEY_ENV);

        if (api_key == NULL || api_key[0] == '\0') {
        fprintf(
            stderr,
            "[API] No se encontró la variable %s.\n",
            API_KEY_ENV
        );

        return -1;
    }

    CURLcode result = curl_global_init(CURL_GLOBAL_DEFAULT);

    if (result != CURLE_OK) {
        return -1;
    }

    CURL *curl = curl_easy_init();

    if (curl == NULL) {
        curl_global_cleanup();
        return -1;
    }

    client->handle = curl;
    client->api_key = api_key;
    client->initialized = 1;

    printf("[API] Cliente HTTP inicializado.\n");

    return 0;
}

int api_client_get(
    ApiClient *client,
    const char *endpoint,
    ApiResponse *response
)
{
    if (client == NULL ||
    endpoint == NULL ||
    response == NULL ||
    !client->initialized ||
    (client->test_get == NULL && client->handle == NULL)) {
    return -1;
}

    memset(response, 0, sizeof(*response));

    /*
 * Transporte sustituible para pruebas automatizadas.
 * En producción permanece NULL y se utiliza libcurl.
 */
if (client->test_get != NULL) {
    return client->test_get(
        client->test_user_data,
        endpoint,
        response
    );
}

    /*
     * Solo aceptamos rutas relativas del proveedor.
     * Se impide que el llamador cambie el servidor.
     */
    if (endpoint[0] != '/' ||
        strstr(endpoint, "://") != NULL ||
        strchr(endpoint, '\r') != NULL ||
        strchr(endpoint, '\n') != NULL) {
        snprintf(
            response->error,
            sizeof(response->error),
            "Endpoint no válido."
        );

        return -1;
    }

    size_t url_size =
        strlen(API_BASE_URL) + strlen(endpoint) + 1;

    char *url = malloc(url_size);

    if (url == NULL) {
        snprintf(
            response->error,
            sizeof(response->error),
            "No se pudo reservar memoria para la URL."
        );

        return -1;
    }

    snprintf(
        url,
        url_size,
        "%s%s",
        API_BASE_URL,
        endpoint
    );

    ResponseBuffer buffer = {
        .data = NULL,
        .size = 0
    };

    CURL *curl = client->handle;

    struct curl_slist *headers = NULL;

    char *api_header = malloc(
        strlen(client->api_key) + 32
    );

    if (api_header == NULL) {
        free(url);
        return -1;
    }

    sprintf(
        api_header,
        "x-apisports-key: %s",
        client->api_key
    );

    headers = curl_slist_append(headers, api_header);

    free(api_header);

    if (headers == NULL) {
        free(url);
        return -1;
    }

    headers = curl_slist_append(
        headers,
        "Accept: application/json"
    );

    if (headers == NULL) {
        free(url);
        return -1;
    }

    curl_easy_reset(curl);

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);

    curl_easy_setopt(
        curl,
        CURLOPT_WRITEFUNCTION,
        response_write_callback
    );

    curl_easy_setopt(
        curl,
        CURLOPT_WRITEDATA,
        &buffer
    );

    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

    CURLcode result = curl_easy_perform(curl);

    response->transport_code = (int)result;

    if (result == CURLE_OK) {
        curl_easy_getinfo(
            curl,
            CURLINFO_RESPONSE_CODE,
            &response->http_status
        );
    } else {
        snprintf(
            response->error,
            sizeof(response->error),
            "%s",
            curl_easy_strerror(result)
        );
    }

    response->body = buffer.data;
    response->size = buffer.size;

    curl_slist_free_all(headers);
    free(url);

    return result == CURLE_OK ? 0 : -1;
}

void api_response_free(ApiResponse *response)
{
    if (response == NULL) {
        return;
    }

    free(response->body);

    memset(response, 0, sizeof(*response));
}

void api_client_cleanup(ApiClient *client)
{
    if (client == NULL || !client->initialized) {
        return;
    }

    if (client->handle != NULL) {
        curl_easy_cleanup(client->handle);
        client->handle = NULL;
    }

    curl_global_cleanup();

    client->api_key = NULL;
    client->initialized = 0;

    printf("[API] Cliente HTTP liberado.\n");
}
