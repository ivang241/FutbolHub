
#include "ui/competitions_view.h"

#include "sports/competition.h"
#include "sports/competition_repository.h"
#include "sports/country.h"
#include "sports/country_repository.h"
#include "ui/scroll_view.h"

#define COUNTRIES_PER_REGION 32
#define COMPETITIONS_PER_COUNTRY 32

typedef struct {
    GPtrArray *expanders;
} AccordionContext;

static void accordion_context_free(gpointer data)
{
    AccordionContext *context = data;

    if (context->expanders != NULL) {
        g_ptr_array_unref(context->expanders);
    }

    g_free(context);
}

static void on_country_expanded(
    GObject *object,
    GParamSpec *pspec,
    gpointer user_data
)
{
    (void)pspec;

    GtkExpander *selected = GTK_EXPANDER(object);
    AccordionContext *context = user_data;

    if (!gtk_expander_get_expanded(selected)) {
        return;
    }

    for (guint i = 0; i < context->expanders->len; i++) {
        GtkExpander *other = g_ptr_array_index(
            context->expanders,
            i
        );

        if (other != selected) {
            gtk_expander_set_expanded(other, FALSE);
        }
    }
}

static GtkWidget *create_competition_card(
    const Competition *competition
)
{
    GtkWidget *button;
    GtkWidget *card;
    GtkWidget *main_box;
    GtkWidget *name;
    GtkWidget *type;
    GtkWidget *details;
    GtkWidget *division;
    GtkWidget *season;
    GtkWidget *status;

    button = gtk_button_new();
    gtk_widget_add_css_class(button, "competition-entry");
    gtk_widget_set_hexpand(button, TRUE);

    card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 9);
    main_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

    name = gtk_label_new(competition->name);
    gtk_widget_add_css_class(name, "competition-name");
    gtk_widget_set_halign(name, GTK_ALIGN_START);
    gtk_widget_set_hexpand(name, TRUE);

    gtk_label_set_ellipsize(
        GTK_LABEL(name),
        PANGO_ELLIPSIZE_END
    );

    type = gtk_label_new(
        competition_type_to_string(competition->type)
    );

    gtk_widget_add_css_class(type, "competition-type");

    gtk_box_append(GTK_BOX(main_box), name);
    gtk_box_append(GTK_BOX(main_box), type);

    details = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);

    if (competition->division > 0) {
        char *text = g_strdup_printf(
            "División %d",
            competition->division
        );

        division = gtk_label_new(text);
        g_free(text);
    } else {
        division = gtk_label_new("Copa");
    }

    gtk_widget_add_css_class(division, "competition-detail");

    season = gtk_label_new(
        competition->season[0] != '\0'
            ? competition->season
            : "Sin temporada"
    );

    gtk_widget_add_css_class(season, "competition-detail");

    gtk_box_append(GTK_BOX(details), division);
    gtk_box_append(GTK_BOX(details), season);

    status = gtk_label_new(
        competition_status_to_string(competition->status)
    );

    gtk_widget_add_css_class(
        status,
        competition->status == COMPETITION_ACTIVE
            ? "competition-active"
            : "competition-inactive"
    );

    gtk_widget_set_halign(status, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(card), main_box);
    gtk_box_append(GTK_BOX(card), details);
    gtk_box_append(GTK_BOX(card), status);

    gtk_button_set_child(GTK_BUTTON(button), card);

    g_object_set_data(
        G_OBJECT(button),
        "competition-id",
        GINT_TO_POINTER(competition->id)
    );

    return button;
}

static GtkWidget *create_country_expander(
    Database *database,
    const Country *country,
    AccordionContext *context
)
{
    GtkWidget *expander;
    GtkWidget *label_box;
    GtkWidget *code;
    GtkWidget *name;
    GtkWidget *content;
    GtkWidget *empty;

    Competition competitions[COMPETITIONS_PER_COUNTRY];

size_t count = competition_repository_get_by_country(
    database,
    country->code,
    competitions,
    COMPETITIONS_PER_COUNTRY
);

    expander = gtk_expander_new(NULL);

    gtk_widget_add_css_class(expander, "country-expander");
    gtk_widget_set_hexpand(expander, TRUE);

    label_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);

    code = gtk_label_new(country->code);
    gtk_widget_add_css_class(code, "country-code");

    name = gtk_label_new(country->name);
    gtk_widget_add_css_class(name, "country-name");
    gtk_widget_set_halign(name, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(label_box), code);
    gtk_box_append(GTK_BOX(label_box), name);

    gtk_expander_set_label_widget(
        GTK_EXPANDER(expander),
        label_box
    );

    content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(content, "country-competitions");

    if (count == 0) {
        empty = gtk_label_new(
            "No hay competiciones registradas para este país."
        );

        gtk_widget_add_css_class(empty, "page-subtitle");
        gtk_widget_set_halign(empty, GTK_ALIGN_START);

        gtk_box_append(GTK_BOX(content), empty);
    } else {
        for (size_t i = 0; i < count; i++) {
            GtkWidget *entry = create_competition_card(
                &competitions[i]
            );

            gtk_box_append(GTK_BOX(content), entry);
        }
    }

    gtk_expander_set_child(
        GTK_EXPANDER(expander),
        content
    );

    g_ptr_array_add(context->expanders, expander);

    g_signal_connect(
        expander,
        "notify::expanded",
        G_CALLBACK(on_country_expanded),
        context
    );

    return expander;
}

static GtkWidget *create_region_section(
    Database *database,
    CountryRegion region,
    AccordionContext *context
)
{
    GtkWidget *section;
    GtkWidget *title;
    GtkWidget *countries_box;

    Country countries[COUNTRIES_PER_REGION];

    size_t count = country_repository_get_by_region(
        database,
        region,
        countries,
        COUNTRIES_PER_REGION
    );

    if (count == 0) {
        return NULL;
    }

    section = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);

    title = gtk_label_new(country_region_to_string(region));
    gtk_widget_add_css_class(title, "region-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    countries_box = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        9
    );

    for (size_t i = 0; i < count; i++) {
        GtkWidget *expander = create_country_expander(
            database,
            &countries[i],
            context
        );

        gtk_box_append(GTK_BOX(countries_box), expander);
    }

    gtk_box_append(GTK_BOX(section), title);
    gtk_box_append(GTK_BOX(section), countries_box);

    return section;
}

static GtkWidget *create_confederation_section(
    Database *database,
    const char *code,
    const char *name,
    const char *description
)
{
    GtkWidget *section;
    GtkWidget *header;
    GtkWidget *title;
    GtkWidget *subtitle;
    GtkWidget *competitions_box;

    Competition competitions[32];

    size_t count = competition_repository_get_by_confederation(
        database,
        code,
        competitions,
        G_N_ELEMENTS(competitions)
    );

    if (count == 0) {
        return NULL;
    }

    section = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        12
    );

    header = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        5
    );

    title = gtk_label_new(name);
    gtk_widget_add_css_class(title, "region-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    subtitle = gtk_label_new(description);
    gtk_widget_add_css_class(subtitle, "page-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    competitions_box = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        9
    );

    for (size_t i = 0; i < count; i++) {
        GtkWidget *entry = create_competition_card(
            &competitions[i]
        );

        gtk_box_append(
            GTK_BOX(competitions_box),
            entry
        );
    }

    gtk_box_append(GTK_BOX(header), title);
    gtk_box_append(GTK_BOX(header), subtitle);

    gtk_box_append(GTK_BOX(section), header);
    gtk_box_append(GTK_BOX(section), competitions_box);

    return section;
}

GtkWidget *competitions_view_create(Database *database)
{
    GtkWidget *view;
    GtkWidget *header;
    GtkWidget *title;
    GtkWidget *subtitle;


    AccordionContext *context = g_new0(
        AccordionContext,
        1
    );

    context->expanders = g_ptr_array_new();

    view = gtk_box_new(GTK_ORIENTATION_VERTICAL, 26);
    gtk_widget_add_css_class(view, "home-view");

    title = gtk_label_new("Competiciones");
    gtk_widget_add_css_class(title, "page-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    subtitle = gtk_label_new(
        "Explora las competiciones de fútbol por país y región."
    );

    gtk_widget_add_css_class(subtitle, "page-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);

    gtk_box_append(GTK_BOX(header), title);
    gtk_box_append(GTK_BOX(header), subtitle);

        gtk_box_append(GTK_BOX(view), header);


    /*
     * COMPETICIONES INTERNACIONALES
     */

    GtkWidget *international_title = gtk_label_new(
        "Competiciones internacionales"
    );

    gtk_widget_add_css_class(
        international_title,
        "page-title"
    );

    gtk_widget_set_halign(
        international_title,
        GTK_ALIGN_START
    );

    gtk_box_append(
        GTK_BOX(view),
        international_title
    );

    GtkWidget *uefa = create_confederation_section(
        database,
        "UEFA",
        "UEFA · Europa",
        "Competiciones europeas de clubes."
    );

    GtkWidget *conmebol = create_confederation_section(
        database,
        "CONMEBOL",
        "CONMEBOL · Sudamérica",
        "Competiciones sudamericanas de clubes."
    );

    GtkWidget *concacaf = create_confederation_section(
        database,
        "CONCACAF",
        "CONCACAF · Norteamérica, Centroamérica y Caribe",
        "Competiciones de clubes de la región."
    );

    GtkWidget *fifa = create_confederation_section(
        database,
        "FIFA",
        "FIFA · Mundial",
        "Competiciones internacionales organizadas por FIFA."
    );

    if (uefa != NULL) {
        gtk_box_append(GTK_BOX(view), uefa);
    }

    if (conmebol != NULL) {
        gtk_box_append(GTK_BOX(view), conmebol);
    }

    if (concacaf != NULL) {
        gtk_box_append(GTK_BOX(view), concacaf);
    }

    if (fifa != NULL) {
        gtk_box_append(GTK_BOX(view), fifa);
    }

    /*
     * COMPETICIONES NACIONALES
     */

    GtkWidget *national_title = gtk_label_new(
        "Competiciones nacionales"
    );

    gtk_widget_add_css_class(
        national_title,
        "page-title"
    );

    gtk_widget_set_halign(
        national_title,
        GTK_ALIGN_START
    );

    gtk_box_append(
        GTK_BOX(view),
        national_title
    );

    for (int region = REGION_NORTH_AMERICA;
         region <= REGION_OCEANIA;
         region++) {

        GtkWidget *section = create_region_section(
            database,
            (CountryRegion)region,
            context
        );

        if (section != NULL) {
            gtk_box_append(GTK_BOX(view), section);
        }
    }

    g_object_set_data_full(
        G_OBJECT(view),
        "accordion-context",
        context,
        accordion_context_free
    );

    return scroll_view_create(view);
}
