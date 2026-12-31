
#include "ui/live_view.h"

#include "ui/match_card.h"
#include "ui/scroll_view.h"
#include "sports/match_repository.h"

GtkWidget *live_view_create(void)
{
    GtkWidget *view;
    GtkWidget *title;
    GtkWidget *subtitle;
    GtkWidget *matches;

    const Match *results[32];

    size_t count = match_repository_get_by_status(
        MATCH_LIVE,
        results,
        32
    );

    view = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_add_css_class(view, "home-view");

    title = gtk_label_new("En directo");
    gtk_widget_add_css_class(title, "page-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    subtitle = gtk_label_new(
        "Encuentros que se encuentran en transmisión."
    );
    gtk_widget_add_css_class(subtitle, "page-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    matches = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);

    gtk_box_append(GTK_BOX(view), title);
    gtk_box_append(GTK_BOX(view), subtitle);

    if (count == 0) {
        GtkWidget *empty = gtk_label_new(
            "No hay encuentros en directo."
        );

        gtk_widget_add_css_class(empty, "page-subtitle");
        gtk_widget_set_halign(empty, GTK_ALIGN_START);

        gtk_box_append(GTK_BOX(view), empty);
    } else {
        for (size_t i = 0; i < count; i++) {
            GtkWidget *card = match_card_create(results[i]);

            if (card != NULL) {
                gtk_box_append(GTK_BOX(matches), card);
            }
        }

        gtk_box_append(GTK_BOX(view), matches);
    }

    return scroll_view_create(view);
}
