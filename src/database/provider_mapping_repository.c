#include "database/provider_mapping_repository.h"

#include <stdio.h>
#include <string.h>

static void copy_text(
    char *destination,
    size_t capacity,
    const unsigned char *source
)
{
    if (capacity == 0) {
        return;
    }

    snprintf(
        destination,
        capacity,
        "%s",
        source != NULL ? (const char *)source : ""
    );
}

static void read_mapping(
    sqlite3_stmt *statement,
    ProviderMapping *mapping
)
{
    mapping->id = sqlite3_column_int(statement, 0);

    copy_text(
        mapping->provider,
        sizeof(mapping->provider),
        sqlite3_column_text(statement, 1)
    );

    copy_text(
        mapping->entity_type,
        sizeof(mapping->entity_type),
        sqlite3_column_text(statement, 2)
    );

    mapping->entity_id = sqlite3_column_int(statement, 3);

    copy_text(
        mapping->external_id,
        sizeof(mapping->external_id),
        sqlite3_column_text(statement, 4)
    );
}

int provider_mapping_repository_save(
    Database *database,
    const ProviderMapping *mapping
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        mapping == NULL ||
        mapping->provider[0] == '\0' ||
        mapping->entity_type[0] == '\0' ||
        mapping->entity_id <= 0 ||
        mapping->external_id[0] == '\0') {
        return SQLITE_MISUSE;
    }

    sqlite3 *connection = database_get_connection(database);
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "INSERT INTO provider_mappings "
        "(provider, entity_type, entity_id, external_id) "
        "VALUES (?1, ?2, ?3, ?4) "
        "ON CONFLICT(provider, entity_type, entity_id) "
        "DO UPDATE SET external_id = excluded.external_id;";

    int result = sqlite3_prepare_v2(
        connection,
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[ProviderMapping] %s\n",
            sqlite3_errmsg(connection)
        );
        return result;
    }

    sqlite3_bind_text(
        statement, 1, mapping->provider, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 2, mapping->entity_type, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_int(statement, 3, mapping->entity_id);

    sqlite3_bind_text(
        statement, 4, mapping->external_id, -1, SQLITE_TRANSIENT
    );

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = SQLITE_OK;
    } else {
        fprintf(
            stderr,
            "[ProviderMapping] Error guardando mapeo: %s\n",
            sqlite3_errmsg(connection)
        );
    }

    sqlite3_finalize(statement);

    return result;
}

int provider_mapping_repository_get(
    Database *database,
    const char *provider,
    const char *entity_type,
    int entity_id,
    ProviderMapping *mapping
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL ||
        entity_type == NULL ||
        entity_id <= 0 ||
        mapping == NULL) {
        return SQLITE_MISUSE;
    }

    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT id, provider, entity_type, entity_id, external_id "
        "FROM provider_mappings "
        "WHERE provider = ?1 "
        "AND entity_type = ?2 "
        "AND entity_id = ?3 "
        "LIMIT 1;";

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_text(
        statement, 1, provider, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 2, entity_type, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_int(statement, 3, entity_id);

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        read_mapping(statement, mapping);
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

int provider_mapping_repository_get_by_external_id(
    Database *database,
    const char *provider,
    const char *entity_type,
    const char *external_id,
    ProviderMapping *mapping
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL ||
        entity_type == NULL ||
        external_id == NULL ||
        mapping == NULL) {
        return SQLITE_MISUSE;
    }

    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT id, provider, entity_type, entity_id, external_id "
        "FROM provider_mappings "
        "WHERE provider = ?1 "
        "AND entity_type = ?2 "
        "AND external_id = ?3 "
        "LIMIT 1;";

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_text(
        statement, 1, provider, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 2, entity_type, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 3, external_id, -1, SQLITE_TRANSIENT
    );

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        read_mapping(statement, mapping);
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

int provider_mapping_repository_delete(
    Database *database,
    const char *provider,
    const char *entity_type,
    int entity_id
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL ||
        entity_type == NULL ||
        entity_id <= 0) {
        return SQLITE_MISUSE;
    }

    sqlite3_stmt *statement = NULL;

    const char *sql =
        "DELETE FROM provider_mappings "
        "WHERE provider = ?1 "
        "AND entity_type = ?2 "
        "AND entity_id = ?3;";

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_text(
        statement, 1, provider, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 2, entity_type, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_int(statement, 3, entity_id);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);

    return result;
}