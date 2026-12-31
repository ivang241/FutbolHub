#include "ui/window.h"
#include "ui/sidebar.h"
#include "ui/home_view.h"

GtkWidget *window_create(GtkApplication *app)
{
    GtkWidget *window;
    GtkWidget *layout;
    GtkWidget *sidebar;
    GtkWidget *content;
    GtkCssProvider *provider;

    window = gtk_application_window_new(app);

    gtk_window_set_title(
        GTK_WINDOW(window),
        "FutbolHub"
    );

    gtk_window_set_default_size(
        GTK_WINDOW(window),
        1200,
        750
    );

    layout = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    sidebar = sidebar_create();

    content = home_view_create();

    gtk_widget_set_hexpand(content, TRUE);
    gtk_widget_set_vexpand(content, TRUE);

    gtk_box_append(GTK_BOX(layout), sidebar);
    gtk_box_append(GTK_BOX(layout), content);

    gtk_window_set_child(GTK_WINDOW(window), layout);

    provider = gtk_css_provider_new();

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

    return window;
}
