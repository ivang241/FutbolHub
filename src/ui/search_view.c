
#include "ui/search_view.h"

#include "ui/match_card.h"
#include "sports/match_repository.h"

static void clear_results(GtkWidget *container)
{
    GtkWidget *child;

    while ((child = gtk_widget_get_first_child(container)) != NULL) {
        gtk_box_remove(GTK_BOX(container), child);
    }
}

GtkWidget *search_view_create(void)
{
    GtkWidget *view;

    view = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        16
    );

    gtk_widget_add_css_class(view, "home-view");

    return view;
}

void search_view_update(
    GtkWidget *view,
    const char *query
)
{
    if (view == NULL || query == NULL) {
        return;
    }

    clear_results(view);

    GtkWidget *title = gtk_label_new("Resultados de búsqueda");

    gtk_widget_add_css_class(title, "page-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(view), title);

    const Match *results[64];

    size_t count = match_repository_search(
        query,
        results,
        64
    );

    if (query[0] == '\0') {

        GtkWidget *message = gtk_label_new(
            "Escribe un equipo o competición para buscar."
        );

        gtk_widget_add_css_class(message, "page-subtitle");
        gtk_widget_set_halign(message, GTK_ALIGN_START);

        gtk_box_append(GTK_BOX(view), message);

        return;
    }

    if (count == 0) {

        GtkWidget *message = gtk_label_new(
            "No se encontraron partidos."
        );

        gtk_widget_add_css_class(message, "page-subtitle");
        gtk_widget_set_halign(message, GTK_ALIGN_START);

        gtk_box_append(GTK_BOX(view), message);

        return;
    }

    char *description = g_strdup_printf(
        "%zu resultado(s) encontrado(s)",
        count
    );

    GtkWidget *subtitle = gtk_label_new(description);

    g_free(description);

    gtk_widget_add_css_class(subtitle, "page-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(view), subtitle);

    GtkWidget *results_box = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        12
    );

    for (size_t i = 0; i < count; i++) {

        GtkWidget *card = match_card_create(results[i]);

        if (card != NULL) {
            gtk_box_append(GTK_BOX(results_box), card);
        }
    }

    gtk_box_append(GTK_BOX(view), results_box);
}
