
#include "ui/topbar.h"

static GtkWidget *create_date_label(void)
{
    GDateTime *now;
    char *date_text;
    GtkWidget *label;

    now = g_date_time_new_now_local();

    date_text = g_date_time_format(
        now,
        "%d/%m/%Y"
    );

    label = gtk_label_new(date_text);

    gtk_widget_add_css_class(
        label,
        "topbar-date"
    );

    g_free(date_text);
    g_date_time_unref(now);

    return label;
}

static GtkWidget *create_status(void)
{
    GtkWidget *container;
    GtkWidget *indicator;
    GtkWidget *label;

    container = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        8
    );

    gtk_widget_add_css_class(
        container,
        "connection-status"
    );

    indicator = gtk_label_new("●");

    gtk_widget_add_css_class(
        indicator,
        "status-indicator"
    );

    label = gtk_label_new("LOCAL");

    gtk_widget_add_css_class(
        label,
        "status-label"
    );

    gtk_box_append(GTK_BOX(container), indicator);
    gtk_box_append(GTK_BOX(container), label);

    return container;
}

GtkWidget *topbar_create(void)
{
    GtkWidget *bar;
    GtkWidget *brand;
    GtkWidget *search;
    GtkWidget *right_section;

    bar = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        20
    );

    gtk_widget_add_css_class(bar, "topbar");

    brand = gtk_label_new("FutbolHub");

    gtk_widget_add_css_class(
        brand,
        "topbar-brand"
    );

    search = gtk_search_entry_new();

    gtk_search_entry_set_placeholder_text(
        GTK_SEARCH_ENTRY(search),
        "Buscar partidos o equipos..."
    );

    gtk_widget_set_size_request(
        search,
        380,
        42
    );

    gtk_widget_add_css_class(
        search,
        "topbar-search"
    );

    right_section = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        24
    );

    gtk_widget_set_valign(
        right_section,
        GTK_ALIGN_CENTER
    );

    gtk_box_append(
        GTK_BOX(right_section),
        create_date_label()
    );

    gtk_box_append(
        GTK_BOX(right_section),
        create_status()
    );

    gtk_box_append(GTK_BOX(bar), brand);

    gtk_box_append(GTK_BOX(bar), search);

    gtk_box_append(GTK_BOX(bar), right_section);

    return bar;
}
