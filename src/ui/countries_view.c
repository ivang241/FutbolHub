
#include "ui/countries_view.h"

#include "sports/country.h"
#include "sports/country_repository.h"
#include "ui/scroll_view.h"

#define COUNTRIES_PER_REGION 32
#define GRID_COLUMNS 3

static GtkWidget *create_country_card(const Country *country)
{
    GtkWidget *card;
    GtkWidget *flag;
    GtkWidget *details;
    GtkWidget *name;
    GtkWidget *code;

    card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_widget_add_css_class(card, "country-card");
    gtk_widget_set_hexpand(card, TRUE);

    flag = gtk_label_new(country->flag);
    gtk_widget_add_css_class(flag, "country-flag");
    gtk_widget_set_valign(flag, GTK_ALIGN_CENTER);

    details = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(details, TRUE);
    gtk_widget_set_valign(details, GTK_ALIGN_CENTER);

    name = gtk_label_new(country->name);
    gtk_widget_add_css_class(name, "country-name");
    gtk_widget_set_halign(name, GTK_ALIGN_START);
    gtk_label_set_ellipsize(
        GTK_LABEL(name),
        PANGO_ELLIPSIZE_END
    );

    code = gtk_label_new(country->code);
    gtk_widget_add_css_class(code, "country-code");
    gtk_widget_set_halign(code, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(details), name);
    gtk_box_append(GTK_BOX(details), code);

    gtk_box_append(GTK_BOX(card), flag);
    gtk_box_append(GTK_BOX(card), details);

    return card;
}

static GtkWidget *create_region_section(CountryRegion region)
{
    GtkWidget *section;
    GtkWidget *title;
    GtkWidget *grid;

    const Country *countries[COUNTRIES_PER_REGION];

    size_t count = country_repository_get_by_region(
        region,
        countries,
        COUNTRIES_PER_REGION
    );

    if (count == 0) {
        return NULL;
    }

    section = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);

    title = gtk_label_new(country_region_to_string(region));
    gtk_widget_add_css_class(title, "section-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_widget_set_hexpand(grid, TRUE);

    for (size_t i = 0; i < count; i++) {
        GtkWidget *card = create_country_card(countries[i]);

        int column = (int)(i % GRID_COLUMNS);
        int row = (int)(i / GRID_COLUMNS);

        gtk_grid_attach(
            GTK_GRID(grid),
            card,
            column,
            row,
            1,
            1
        );
    }

    gtk_box_append(GTK_BOX(section), title);
    gtk_box_append(GTK_BOX(section), grid);

    return section;
}

GtkWidget *countries_view_create(void)
{
    GtkWidget *view;
    GtkWidget *header;
    GtkWidget *title;
    GtkWidget *subtitle;

    view = gtk_box_new(GTK_ORIENTATION_VERTICAL, 24);
    gtk_widget_add_css_class(view, "home-view");

    title = gtk_label_new("Países");
    gtk_widget_add_css_class(title, "page-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    subtitle = gtk_label_new(
        "Explora los países y sus regiones futbolísticas."
    );
    gtk_widget_add_css_class(subtitle, "page-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);

    gtk_box_append(GTK_BOX(header), title);
    gtk_box_append(GTK_BOX(header), subtitle);
    gtk_box_append(GTK_BOX(view), header);

    for (int region = REGION_NORTH_AMERICA;
         region <= REGION_OCEANIA;
         region++) {

        GtkWidget *section = create_region_section(
            (CountryRegion)region
        );

        if (section != NULL) {
            gtk_box_append(GTK_BOX(view), section);
        }
    }

    return scroll_view_create(view);
}
