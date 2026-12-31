#include <gtk/gtk.h>
#include "ui/window.h"

static void activate(GtkApplication *app, gpointer data)
{
    (void)data;

    GtkWidget *window = window_create(app);

    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv)
{
    GtkApplication *app;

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

    int status = g_application_run(
        G_APPLICATION(app),
        argc,
        argv
    );

    g_object_unref(app);

    return status;
}
