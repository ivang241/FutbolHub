
#include <gtk/gtk.h>
#include <stdlib.h>
#include "sports/country_repository.h"
#include "ui/window.h"
#include "database/database.h"
#include "database/database_migrations.h"
#include "sports/competition_repository.h"
#include <string.h>

#include "api/api_client.h"
#include "sports/competition_sync.h"
#include "sports/team_sync.h"
#include "sports/player_sync.h"
#include "sports/standing_sync.h"

static Database database = {0};

static void activate(GtkApplication *app, gpointer data)
{
    (void)data;

    GtkWidget *window = window_create(app, &database);

    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv)
{
    GtkApplication *app;
    int status;

    /* Crear directorio de datos de FutbolHub */
    char *data_directory = g_build_filename(
        g_get_user_data_dir(),
        "FutbolHub",
        NULL
    );

    if (g_mkdir_with_parents(data_directory, 0755) != 0) {
        g_printerr("No se pudo crear el directorio de datos.\n");
        g_free(data_directory);
        return EXIT_FAILURE;
    }

    /* Ruta persistente de la base de datos */
    char *database_path = g_build_filename(
        data_directory,
        "futbolhub.db",
        NULL
    );

    /* Abrir SQLite */
    if (database_open(&database, database_path) != SQLITE_OK) {
        g_printerr("No se pudo abrir la base de datos.\n");
        g_free(database_path);
        g_free(data_directory);
        return EXIT_FAILURE;
    }

    g_print("Base de datos abierta: %s\n", database_path);

    /* Ejecutar migraciones */
    if (database_migrations_run(
            &database,
            FUTBOLHUB_MIGRATIONS_DIR
        ) != SQLITE_OK) {

        g_printerr("Error al ejecutar las migraciones.\n");

        database_close(&database);
        g_free(database_path);
        g_free(data_directory);

        return EXIT_FAILURE;
    }

    if (country_repository_seed(&database) != SQLITE_OK) {
        g_printerr("No se pudieron inicializar los países.\n");

        database_close(&database);
        return EXIT_FAILURE;
    }

    if (competition_repository_seed(&database) != SQLITE_OK) {
        g_printerr("No se pudieron inicializar las competiciones.\n");

        database_close(&database);
        return EXIT_FAILURE;
    }

    g_print("Migraciones verificadas correctamente.\n");

    /*
 * Sincronización manual de una competición.
 *
 * Uso:
 * FutbolHub.exe --sync-competition ID
 */
if (argc == 3 &&
    strcmp(argv[1], "--sync-competition") == 0) {

    int competition_id = atoi(argv[2]);

    if (competition_id <= 0) {
        g_printerr("ID de competición no válido.\n");

        database_close(&database);
        return EXIT_FAILURE;
    }

    ApiClient client = {0};

    g_print("\n====================================\n");
    g_print(" FUTBOLHUB - SINCRONIZACION API\n");
    g_print("====================================\n");

    if (api_client_init(&client) != 0) {
        g_printerr(
            "No se pudo inicializar el cliente API. "
            "Comprueba FOOTBALL_API_KEY.\n"
        );

        database_close(&database);
        return EXIT_FAILURE;
    }

    g_print(
        "Sincronizando competición interna %d...\n",
        competition_id
    );

    int result = competition_sync_refresh_one(
        &database,
        &client,
        "api-football",
        competition_id
    );

    api_client_cleanup(&client);

    if (result == SQLITE_OK) {
        g_print("\nSincronización completada correctamente.\n");
    } else {
        g_printerr(
            "\nError durante la sincronización. Código: %d\n",
            result
        );
    }

    database_close(&database);

    return result == SQLITE_OK
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}

    /*
     * Sincronización manual de equipos.
     *
     * Uso:
     * FutbolHub.exe --sync-teams COMPETITION_ID SEASON_ID SEASON_YEAR
     */
    if (argc == 5 &&
        strcmp(argv[1], "--sync-teams") == 0) {

        int competition_id = atoi(argv[2]);
        int season_id = atoi(argv[3]);
        int season_year = atoi(argv[4]);

        if (competition_id <= 0 ||
            season_id <= 0 ||
            season_year <= 0) {

            g_printerr("Parámetros de sincronización no válidos.\n");
            database_close(&database);
            return EXIT_FAILURE;
        }

        ApiClient client = {0};
        TeamSyncStats stats = {0};

        g_print("\n====================================\n");
        g_print(" FUTBOLHUB - SINCRONIZACION EQUIPOS\n");
        g_print("====================================\n");

        if (api_client_init(&client) != 0) {
            g_printerr(
                "No se pudo inicializar el cliente API. "
                "Comprueba FOOTBALL_API_KEY.\n"
            );

            database_close(&database);
            return EXIT_FAILURE;
        }

        g_print("Competición interna: %d\n", competition_id);
        g_print("Temporada interna: %d\n", season_id);
        g_print("Año de temporada: %d\n\n", season_year);

        int result = team_sync_refresh(
            &database,
            &client,
            "api-football",
            competition_id,
            season_id,
            season_year,
            &stats
        );

        api_client_cleanup(&client);

        g_print("\n========== RESULTADOS ==========\n");
        g_print("Equipos recibidos: %zu\n", stats.received);
        g_print("Equipos creados:   %zu\n", stats.created);
        g_print("Equipos actualizados: %zu\n", stats.updated);
        g_print("Equipos vinculados: %zu\n", stats.linked);
        g_print("Equipos fallidos: %zu\n", stats.failed);

        if (result == SQLITE_OK) {
            g_print("\nSincronización de equipos completada.\n");
        } else {
            g_printerr(
                "\nError durante la sincronización. Código: %d\n",
                result
            );
        }

        database_close(&database);

        return result == SQLITE_OK
            ? EXIT_SUCCESS
            : EXIT_FAILURE;
    }


    /*
     * Sincronización manual de jugadores.
     *
     * Uso:
     * FutbolHub.exe --sync-players TEAM_ID SEASON_ID
     */
    if (argc == 4 &&
        strcmp(argv[1], "--sync-players") == 0) {

        int team_id = atoi(argv[2]);
        int season_id = atoi(argv[3]);

        if (team_id <= 0 || season_id <= 0) {
            g_printerr(
                "Parámetros de sincronización no válidos.\n"
            );

            database_close(&database);
            return EXIT_FAILURE;
        }

        ApiClient client = {0};
        PlayerSyncStats stats = {0};

        g_print("\n====================================\n");
        g_print(" FUTBOLHUB - SINCRONIZACION JUGADORES\n");
        g_print("====================================\n");

        if (api_client_init(&client) != 0) {
            g_printerr(
                "No se pudo inicializar el cliente API. "
                "Comprueba FOOTBALL_API_KEY.\n"
            );

            database_close(&database);
            return EXIT_FAILURE;
        }

        g_print("Equipo interno: %d\n", team_id);
        g_print("Temporada interna: %d\n\n", season_id);

        int result = player_sync_refresh(
            &database,
            &client,
            "api-football",
            team_id,
            season_id,
            &stats
        );

        api_client_cleanup(&client);

        g_print("\n========== RESULTADOS ==========\n");
        g_print("Jugadores recibidos:    %zu\n", stats.received);
        g_print("Jugadores creados:      %zu\n", stats.created);
        g_print("Jugadores actualizados: %zu\n", stats.updated);
        g_print("Jugadores vinculados:   %zu\n", stats.linked);
        g_print("Jugadores fallidos:     %zu\n", stats.failed);

        if (result == SQLITE_OK) {
            g_print(
                "\nSincronización de jugadores completada.\n"
            );
        } else {
            g_printerr(
                "\nError durante la sincronización. Código: %d\n",
                result
            );
        }

        database_close(&database);

        return result == SQLITE_OK
            ? EXIT_SUCCESS
            : EXIT_FAILURE;
    }

    /*
 * Sincronización manual de clasificación.
 *
 * Uso:
 * FutbolHub.exe --sync-standings COMPETITION_ID SEASON_ID SEASON_YEAR
 */
if (argc == 5 &&
    strcmp(argv[1], "--sync-standings") == 0) {

    int competition_id = atoi(argv[2]);
    int season_id = atoi(argv[3]);
    int season_year = atoi(argv[4]);

    if (competition_id <= 0 ||
        season_id <= 0 ||
        season_year <= 0) {

        g_printerr("Parámetros no válidos.\n");
        database_close(&database);
        return EXIT_FAILURE;
    }

    ApiClient client = {0};
    StandingSyncStats stats = {0};

    g_print("\n====================================\n");
    g_print(" FUTBOLHUB - SINCRONIZACION CLASIFICACION\n");
    g_print("====================================\n");

    if (api_client_init(&client) != 0) {
        g_printerr(
            "No se pudo inicializar el cliente API. "
            "Comprueba FOOTBALL_API_KEY.\n"
        );

        database_close(&database);
        return EXIT_FAILURE;
    }

    g_print("Competición interna: %d\n", competition_id);
    g_print("Temporada interna: %d\n", season_id);
    g_print("Año: %d\n\n", season_year);

    int result = standing_sync_refresh(
        &database,
        &client,
        "api-football",
        competition_id,
        season_id,
        season_year,
        &stats
    );

    api_client_cleanup(&client);

    g_print("\n========== RESULTADOS ==========\n");
    g_print("Posiciones recibidas: %zu\n", stats.received);
    g_print("Posiciones guardadas: %zu\n", stats.saved);
    g_print("Registros fallidos:   %zu\n", stats.failed);

    if (result == SQLITE_OK) {
        g_print("\nClasificación sincronizada correctamente.\n");
    } else {
        g_printerr(
            "\nError al sincronizar clasificación. Código: %d\n",
            result
        );
    }

    database_close(&database);

    return result == SQLITE_OK
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}


    g_free(database_path);
    g_free(data_directory);

    /* Iniciar aplicación GTK */
    app = gtk_application_new(
        "com.futbolhub.desktop",
        G_APPLICATION_DEFAULT_FLAGS
    );

    g_signal_connect(
        app,
        "activate",
        G_CALLBACK(activate),
        NULL
    );

    status = g_application_run(
        G_APPLICATION(app),
        argc,
        argv
    );

    g_object_unref(app);

    /* Cerrar SQLite al salir */
    database_close(&database);

    return status;
}
