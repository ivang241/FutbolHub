
#include "ui/window.h"

#include "ui/sidebar.h"
#include "ui/home_view.h"
#include "ui/topbar.h"
#include "ui/live_view.h"
#include "ui/search_view.h"
#include "ui/calendar_view.h"
#include "ui/countries_view.h"
#include "ui/scroll_view.h"

static GtkWidget *create_window_titlebar(void)
{
    GtkWidget *header_bar;
    GtkWidget *title;

    header_bar = gtk_header_bar_new();

    gtk_widget_add_css_class(
        header_bar,
        "app-titlebar"
    );

    title = gtk_label_new("FutbolHub");

    gtk_widget_add_css_class(
        title,
        "app-title"
    );

    gtk_header_bar_set_title_widget(
        GTK_HEADER_BAR(header_bar),
        title
    );

    gtk_header_bar_set_show_title_buttons(
        GTK_HEADER_BAR(header_bar),
        TRUE
    );

    return header_bar;
}

static GtkWidget *create_placeholder_page(
    const char *title_text,
    const char *description_text
)
{
    GtkWidget *page;
    GtkWidget *title;
    GtkWidget *description;

    page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_add_css_class(page, "home-view");

    title = gtk_label_new(title_text);
    gtk_widget_add_css_class(title, "page-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    description = gtk_label_new(description_text);
    gtk_widget_add_css_class(description, "page-subtitle");
    gtk_widget_set_halign(description, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(page), title);
    gtk_box_append(GTK_BOX(page), description);

    return scroll_view_create(page);
}

GtkWidget *window_create(GtkApplication *app)
{
    GtkWidget *window;
    GtkWidget *root;
    GtkWidget *body;
    GtkWidget *sidebar;
    GtkWidget *content;
    GtkWidget *topbar;
    GtkWidget *search_page;
    GtkWidget *titlebar;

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

    /*
     * Custom titlebar
     */

    titlebar = create_window_titlebar();

    gtk_window_set_titlebar(
        GTK_WINDOW(window),
        titlebar
    );

    /*
     * Root layout
     */

    root = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        0
    );

    /*
     * Main body
     */

    body = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        0
    );

    gtk_widget_set_vexpand(body, TRUE);

    /*
     * Content stack
     */

    content = gtk_stack_new();

    search_page = search_view_create();

    gtk_widget_set_hexpand(content, TRUE);
    gtk_widget_set_vexpand(content, TRUE);

    gtk_stack_set_transition_type(
        GTK_STACK(content),
        GTK_STACK_TRANSITION_TYPE_CROSSFADE
    );

    gtk_stack_set_transition_duration(
        GTK_STACK(content),
        180
    );

    gtk_stack_add_named(
        GTK_STACK(content),
        home_view_create(),
        "home"
    );

    gtk_stack_add_named(
        GTK_STACK(content),
        live_view_create(),
        "live"
    );

    gtk_stack_add_named(
        GTK_STACK(content),
        calendar_view_create(),
        "calendar"
    );

    gtk_stack_add_named(
        GTK_STACK(content),
        countries_view_create(),
        "countries"
    );

    gtk_stack_add_named(
        GTK_STACK(content),
        create_placeholder_page(
            "Competiciones",
            "Explora las competiciones disponibles."
        ),
        "competitions"
    );

    gtk_stack_add_named(
        GTK_STACK(content),
        create_placeholder_page(
            "Favoritos",
            "Tus equipos y competiciones favoritas."
        ),
        "favorites"
    );

    gtk_stack_add_named(
        GTK_STACK(content),
        search_page,
        "search"
    );

    /*
     * Application topbar
     */

    topbar = topbar_create(
        GTK_STACK(content),
        search_page
    );

    gtk_box_append(
        GTK_BOX(root),
        topbar
    );

    /*
     * Sidebar and content
     */

    sidebar = sidebar_create(GTK_STACK(content));

    gtk_box_append(GTK_BOX(body), sidebar);
    gtk_box_append(GTK_BOX(body), content);

    gtk_box_append(GTK_BOX(root), body);

    gtk_window_set_child(
        GTK_WINDOW(window),
        root
    );

    /*
     * Load CSS
     */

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
