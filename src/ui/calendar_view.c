
#include "ui/calendar_view.h"

#include "ui/match_card.h"
#include "sports/match_repository.h"

typedef struct {
    GDateTime *selected_date;

    GtkWidget *date_label;
    GtkWidget *matches_box;

} CalendarContext;

static void calendar_context_free(gpointer data)
{
    CalendarContext *context = data;

    if (context->selected_date != NULL) {
        g_date_time_unref(context->selected_date);
    }

    g_free(context);
}

static void calendar_refresh(CalendarContext *context)
{
    GtkWidget *child;

    while ((child = gtk_widget_get_first_child(
        context->matches_box
    )) != NULL) {

        gtk_box_remove(
            GTK_BOX(context->matches_box),
            child
        );
    }

    char *date = g_date_time_format(
        context->selected_date,
        "%Y-%m-%d"
    );

    char *display_date = g_date_time_format(
        context->selected_date,
        "%d/%m/%Y"
    );

    gtk_label_set_text(
        GTK_LABEL(context->date_label),
        display_date
    );

    const Match *results[64];

    size_t count = match_repository_get_by_date(
        date,
        results,
        64
    );

    g_free(date);
    g_free(display_date);

    if (count == 0) {

        GtkWidget *empty = gtk_label_new(
            "No hay encuentros programados para esta fecha."
        );

        gtk_widget_add_css_class(
            empty,
            "page-subtitle"
        );

        gtk_widget_set_halign(
            empty,
            GTK_ALIGN_START
        );

        gtk_box_append(
            GTK_BOX(context->matches_box),
            empty
        );

        return;
    }

    for (size_t i = 0; i < count; i++) {

        GtkWidget *card = match_card_create(results[i]);

        if (card != NULL) {
            gtk_box_append(
                GTK_BOX(context->matches_box),
                card
            );
        }
    }
}

static void on_previous_day(
    GtkButton *button,
    gpointer user_data
)
{
    (void)button;

    CalendarContext *context = user_data;

    GDateTime *new_date = g_date_time_add_days(
        context->selected_date,
        -1
    );

    g_date_time_unref(context->selected_date);

    context->selected_date = new_date;

    calendar_refresh(context);
}

static void on_next_day(
    GtkButton *button,
    gpointer user_data
)
{
    (void)button;

    CalendarContext *context = user_data;

    GDateTime *new_date = g_date_time_add_days(
        context->selected_date,
        1
    );

    g_date_time_unref(context->selected_date);

    context->selected_date = new_date;

    calendar_refresh(context);
}

GtkWidget *calendar_view_create(void)
{
    GtkWidget *view;
    GtkWidget *header;
    GtkWidget *title;
    GtkWidget *subtitle;

    GtkWidget *date_navigation;
    GtkWidget *previous_button;
    GtkWidget *next_button;
    GtkWidget *date_label;

    GtkWidget *matches_box;

    CalendarContext *context = g_new0(
        CalendarContext,
        1
    );

    context->selected_date = g_date_time_new_now_local();

    view = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        20
    );

    gtk_widget_add_css_class(view, "home-view");

    title = gtk_label_new("Calendario");

    gtk_widget_add_css_class(
        title,
        "page-title"
    );

    gtk_widget_set_halign(title, GTK_ALIGN_START);

    subtitle = gtk_label_new(
        "Consulta los encuentros organizados por fecha."
    );

    gtk_widget_add_css_class(
        subtitle,
        "page-subtitle"
    );

    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    header = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        6
    );

    gtk_box_append(GTK_BOX(header), title);
    gtk_box_append(GTK_BOX(header), subtitle);

    date_navigation = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        12
    );

    previous_button = gtk_button_new_with_label(
        "← Anterior"
    );

    next_button = gtk_button_new_with_label(
        "Siguiente →"
    );

    date_label = gtk_label_new("");

    gtk_widget_add_css_class(
        date_label,
        "calendar-date"
    );

    gtk_widget_add_css_class(
        previous_button,
        "calendar-button"
    );

    gtk_widget_add_css_class(
        next_button,
        "calendar-button"
    );

    gtk_widget_set_valign(date_label, GTK_ALIGN_CENTER);

    gtk_box_append(
        GTK_BOX(date_navigation),
        previous_button
    );

    gtk_box_append(
        GTK_BOX(date_navigation),
        date_label
    );

    gtk_box_append(
        GTK_BOX(date_navigation),
        next_button
    );

    matches_box = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        12
    );

    context->date_label = date_label;
    context->matches_box = matches_box;

    g_signal_connect(
        previous_button,
        "clicked",
        G_CALLBACK(on_previous_day),
        context
    );

    g_signal_connect(
        next_button,
        "clicked",
        G_CALLBACK(on_next_day),
        context
    );

    gtk_box_append(GTK_BOX(view), header);
    gtk_box_append(GTK_BOX(view), date_navigation);
    gtk_box_append(GTK_BOX(view), matches_box);

    g_object_set_data_full(
        G_OBJECT(view),
        "calendar-context",
        context,
        calendar_context_free
    );

    calendar_refresh(context);

    return view;
}
