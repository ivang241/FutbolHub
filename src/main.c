#include <gtk/gtk.h>

static void activate(GtkApplication *app, gpointer data)
{
    (void)data;

    GtkWidget *window;
    GtkWidget *container;
    GtkWidget *title;
    GtkWidget *subtitle;

    window = gtk_application_window_new(app);

    gtk_window_set_title(GTK_WINDOW(window), "FutbolHub");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 750);

    container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);

    gtk_widget_set_margin_top(container, 40);
    gtk_widget_set_margin_start(container, 40);
    gtk_widget_set_margin_end(container, 40);

    title = gtk_label_new("FutbolHub");
    gtk_widget_add_css_class(title, "app-title");

    subtitle = gtk_label_new(
        "Tu centro de informacion futbolistica"
    );

    gtk_widget_add_css_class(subtitle, "app-subtitle");

    gtk_box_append(GTK_BOX(container), title);
    gtk_box_append(GTK_BOX(container), subtitle);

    gtk_window_set_child(GTK_WINDOW(window), container);

    GtkCssProvider *provider = gtk_css_provider_new();

    gtk_css_provider_load_from_path(
        provider,
        "assets/styles/style.css"
    );

    gtk_style_context_add_provider_for_display(
        gtk_widget_get_display(window),
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );

    g_object_unref(provider);

    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv)
{
    GtkApplication *app;
    int status;

    app = gtk_application_new(
        "com.futbolhub.desktop",
        G_APPLICATION_DEFAULT_FLAGS
    );

    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);

    status = g_application_run(
        G_APPLICATION(app),
        argc,
        argv
    );

    g_object_unref(app);

    return status;
}
