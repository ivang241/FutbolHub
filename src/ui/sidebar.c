
#include "ui/sidebar.h"

static void on_navigation_clicked(
    GtkButton *button,
    gpointer user_data
)
{
    GtkStack *stack = GTK_STACK(user_data);

    const char *page_name =
        g_object_get_data(G_OBJECT(button), "page-name");

    if (page_name == NULL) {
        return;
    }

    gtk_stack_set_visible_child_name(stack, page_name);

    GtkWidget *navigation = gtk_widget_get_parent(
        GTK_WIDGET(button)
    );

    GtkWidget *child = gtk_widget_get_first_child(navigation);

    while (child != NULL) {
        gtk_widget_remove_css_class(child, "active");
        child = gtk_widget_get_next_sibling(child);
    }

    gtk_widget_add_css_class(
        GTK_WIDGET(button),
        "active"
    );
}

static GtkWidget *create_nav_button(
    const char *label,
    const char *page_name,
    GtkStack *stack,
    gboolean active
)
{
    GtkWidget *button = gtk_button_new_with_label(label);

    gtk_widget_add_css_class(button, "nav-button");

    if (active) {
        gtk_widget_add_css_class(button, "active");
    }

    g_object_set_data(
        G_OBJECT(button),
        "page-name",
        (gpointer)page_name
    );

    g_signal_connect(
        button,
        "clicked",
        G_CALLBACK(on_navigation_clicked),
        stack
    );

    gtk_widget_set_halign(button, GTK_ALIGN_FILL);

    return button;
}

GtkWidget *sidebar_create(GtkStack *stack)
{
    GtkWidget *sidebar;
    GtkWidget *brand;
    GtkWidget *navigation;
    GtkWidget *section_label;

    sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_add_css_class(sidebar, "sidebar");

    brand = gtk_label_new("FutbolHub");
    gtk_widget_add_css_class(brand, "brand");
    gtk_widget_set_halign(brand, GTK_ALIGN_START);

    section_label = gtk_label_new("MENÚ PRINCIPAL");
    gtk_widget_add_css_class(section_label, "section-label");
    gtk_widget_set_halign(section_label, GTK_ALIGN_START);

    navigation = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);

    gtk_box_append(
        GTK_BOX(navigation),
        create_nav_button("⌂   Inicio", "home", stack, TRUE)
    );

    gtk_box_append(
        GTK_BOX(navigation),
        create_nav_button("●   En directo", "live", stack, FALSE)
    );

    gtk_box_append(
        GTK_BOX(navigation),
        create_nav_button("▦   Calendario", "calendar", stack, FALSE)
    );

    gtk_box_append(
        GTK_BOX(navigation),
        create_nav_button("🌎   Países", "countries", stack, FALSE)
    );

    gtk_box_append(
        GTK_BOX(navigation),
        create_nav_button("⚽   Competiciones", "competitions", stack, FALSE)
    );

    gtk_box_append(
        GTK_BOX(navigation),
        create_nav_button("☆   Favoritos", "favorites", stack, FALSE)
    );

    gtk_box_append(GTK_BOX(sidebar), brand);
    gtk_box_append(GTK_BOX(sidebar), section_label);
    gtk_box_append(GTK_BOX(sidebar), navigation);

    return sidebar;
}
