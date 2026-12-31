
#include "ui/topbar.h"
#include "ui/search_view.h"

typedef struct {
    GtkStack *stack;
    GtkWidget *search_view;
} SearchContext;

static void search_context_free(
    gpointer data,
    GClosure *closure
)
{
    (void)closure;
    g_free(data);
}

static void on_search_changed(
    GtkSearchEntry *entry,
    gpointer user_data
)
{
    SearchContext *context = user_data;

    const char *query = gtk_editable_get_text(
        GTK_EDITABLE(entry)
    );

    if (query[0] == '\0') {

        gtk_stack_set_visible_child_name(
            context->stack,
            "home"
        );

        return;
    }

    search_view_update(
        context->search_view,
        query
    );

    gtk_stack_set_visible_child_name(
        context->stack,
        "search"
    );
}

static GtkWidget *create_date_label(void)
{
    GDateTime *now = g_date_time_new_now_local();

    char *date_text = g_date_time_format(
        now,
        "%d/%m/%Y"
    );

    GtkWidget *label = gtk_label_new(date_text);

    gtk_widget_add_css_class(label, "topbar-date");

    g_free(date_text);
    g_date_time_unref(now);

    return label;
}

static GtkWidget *create_status(void)
{
    GtkWidget *container = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        8
    );

    GtkWidget *indicator = gtk_label_new("●");
    GtkWidget *label = gtk_label_new("LOCAL");

    gtk_widget_add_css_class(
        container,
        "connection-status"
    );

    gtk_widget_add_css_class(
        indicator,
        "status-indicator"
    );

    gtk_widget_add_css_class(
        label,
        "status-label"
    );

    gtk_box_append(GTK_BOX(container), indicator);
    gtk_box_append(GTK_BOX(container), label);

    return container;
}

GtkWidget *topbar_create(
    GtkStack *stack,
    GtkWidget *search_view
)
{
    GtkWidget *bar;
    GtkWidget *brand;
    GtkWidget *search;
    GtkWidget *right_section;

    SearchContext *context = g_new0(SearchContext, 1);

    context->stack = stack;
    context->search_view = search_view;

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

    gtk_widget_set_size_request(search, 380, 42);

    gtk_widget_add_css_class(search, "topbar-search");

    g_signal_connect_data(
        search,
        "search-changed",
        G_CALLBACK(on_search_changed),
        context,
        search_context_free,
        0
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

