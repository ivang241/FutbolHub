
#include <gtk/gtk.h>
#include <stdlib.h>
#include "sports/country_repository.h"
#include "ui/window.h"
#include "database/database.h"
#include "database/database_migrations.h"
#include "sports/competition_repository.h"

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
