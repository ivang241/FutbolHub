#ifndef FUTBOLHUB_PROVIDER_MAPPING_REPOSITORY_H
#define FUTBOLHUB_PROVIDER_MAPPING_REPOSITORY_H

#include "database/database.h"

typedef struct {
    int id;
    char provider[64];
    char entity_type[32];
    int entity_id;
    char external_id[128];
} ProviderMapping;

/*
 * Registra o actualiza la vinculación de una entidad.
 * Devuelve SQLITE_OK si funciona.
 */
int provider_mapping_repository_save(
    Database *database,
    const ProviderMapping *mapping
);

/*
 * Busca una vinculación mediante proveedor y entidad interna.
 */
int provider_mapping_repository_get(
    Database *database,
    const char *provider,
    const char *entity_type,
    int entity_id,
    ProviderMapping *mapping
);

/*
 * Busca una entidad interna mediante su identificador externo.
 */
int provider_mapping_repository_get_by_external_id(
    Database *database,
    const char *provider,
    const char *entity_type,
    const char *external_id,
    ProviderMapping *mapping
);

/*
 * Elimina una vinculación.
 */
int provider_mapping_repository_delete(
    Database *database,
    const char *provider,
    const char *entity_type,
    int entity_id
);

#endif