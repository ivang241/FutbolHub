#include "ui/sidebar.h"

static GtkWidget *create_nav_button(const char *label,
                                    gboolean active)
{
    GtkWidget *button = gtk_button_new_with_label(label);

    gtk_widget_add_css_class(button, "nav-button");

    if (active) {
        gtk_widget_add_css_class(button, "active");
    }

    gtk_widget_set_halign(button, GTK_ALIGN_FILL);

    return button;
}

GtkWidget *sidebar_create(void)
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

    gtk_box_append(GTK_BOX(navigation),
        create_nav_button("⌂   Inicio", TRUE));

    gtk_box_append(GTK_BOX(navigation),
        create_nav_button("●   En directo", FALSE));

    gtk_box_append(GTK_BOX(navigation),
        create_nav_button("▦   Calendario", FALSE));

    gtk_box_append(GTK_BOX(navigation),
        create_nav_button("⚽   Competiciones", FALSE));

    gtk_box_append(GTK_BOX(navigation),
        create_nav_button("☆   Favoritos", FALSE));

    gtk_box_append(GTK_BOX(sidebar), brand);
    gtk_box_append(GTK_BOX(sidebar), section_label);
    gtk_box_append(GTK_BOX(sidebar), navigation);

    return sidebar;
}
