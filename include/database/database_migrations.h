
#ifndef FUTBOLHUB_DATABASE_MIGRATIONS_H
#define FUTBOLHUB_DATABASE_MIGRATIONS_H

#include "database/database.h"

/*
 * Ejecuta las migraciones pendientes de la carpeta indicada.
 */
int database_migrations_run(
    Database *database,
    const char *migrations_directory
);

#endif
