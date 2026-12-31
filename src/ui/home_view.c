#include "ui/home_view.h"
#include "ui/match_card.h"

GtkWidget *home_view_create(void)
{
    GtkWidget *view;
    GtkWidget *header;
    GtkWidget *title;
    GtkWidget *subtitle;
    GtkWidget *section;
    GtkWidget *matches;

    view = gtk_box_new(GTK_ORIENTATION_VERTICAL, 24);

    gtk_widget_add_css_class(view, "home-view");

    title = gtk_label_new("Bienvenido a FutbolHub");
    gtk_widget_add_css_class(title, "page-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    subtitle = gtk_label_new(
        "Sigue los encuentros y competiciones del mundo."
    );

    gtk_widget_add_css_class(subtitle, "page-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);

    gtk_box_append(GTK_BOX(header), title);
    gtk_box_append(GTK_BOX(header), subtitle);

    section = gtk_label_new("Partidos destacados");
    gtk_widget_add_css_class(section, "section-title");
    gtk_widget_set_halign(section, GTK_ALIGN_START);

    matches = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);

    gtk_box_append(GTK_BOX(matches),
        match_card_create(
            "LIGA MX",
            "América",
            "Chivas",
            "20:00",
            FALSE
        )
    );

    gtk_box_append(GTK_BOX(matches),
        match_card_create(
            "PREMIER LEAGUE",
            "Manchester City",
            "Liverpool",
            "15:30",
            TRUE
        )
    );

    gtk_box_append(GTK_BOX(matches),
        match_card_create(
            "CHAMPIONS LEAGUE",
            "Real Madrid",
            "Bayern München",
            "14:00",
            FALSE
        )
    );

    gtk_box_append(GTK_BOX(view), header);
    gtk_box_append(GTK_BOX(view), section);
    gtk_box_append(GTK_BOX(view), matches);

    return view;
}
