
#include "ui/competition_detail_view.h"

#include "sports/competition.h"
#include "sports/competition_repository.h"
#include "ui/scroll_view.h"

typedef struct {
    GtkStack *stack;
} DetailContext;

static void on_back_clicked(
    GtkButton *button, 
    gpointer user_data)
{
    (void)button;

    GtkStack *stack = GTK_STACK(user_data);

    gtk_stack_set_visible_child_name(stack, "competitions");
}

static GtkWidget *create_information_row(
    const char *label_text,
    const char *value_text
)
{
    GtkWidget *row;
    GtkWidget *label;
    GtkWidget *value;

    row = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        12
    );

    label = gtk_label_new(label_text);
    gtk_widget_add_css_class(label, "competition-detail-label");
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    gtk_widget_set_hexpand(label, TRUE);

    value = gtk_label_new(value_text);
    gtk_widget_add_css_class(value, "competition-detail-value");
    gtk_widget_set_halign(value, GTK_ALIGN_END);

    gtk_box_append(GTK_BOX(row), label);
    gtk_box_append(GTK_BOX(row), value);

    return row;
}

static GtkWidget *create_section_placeholder(
    const char *title_text,
    const char *description_text
)
{
    GtkWidget *section;
    GtkWidget *title;
    GtkWidget *description;

    section = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        8
    );

    gtk_widget_add_css_class(
        section,
        "competition-detail-section"
    );

    title = gtk_label_new(title_text);
    gtk_widget_add_css_class(title, "region-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    description = gtk_label_new(description_text);
    gtk_widget_add_css_class(description, "page-subtitle");
    gtk_widget_set_halign(description, GTK_ALIGN_START);
    gtk_label_set_wrap(GTK_LABEL(description), TRUE);

    gtk_box_append(GTK_BOX(section), title);
    gtk_box_append(GTK_BOX(section), description);

    return section;
}

GtkWidget *competition_detail_view_create(
    Database *database,
    int competition_id,
    GtkStack *stack
)
{
    Competition competition = {0};

    if (competition_repository_get_by_id(
            database,
            competition_id,
            &competition
        ) != SQLITE_OK) {
        return NULL;
    }

    GtkWidget *view;
    GtkWidget *header;
    GtkWidget *back_button;
    GtkWidget *heading;
    GtkWidget *title;
    GtkWidget *subtitle;
    GtkWidget *information;
    GtkWidget *content;

    DetailContext *context = g_new0(
        DetailContext,
        1
    );

    context->stack = stack;

    view = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        24
    );

    gtk_widget_add_css_class(view, "home-view");

    /*
     * Navigation header
     */

    header = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        14
    );

    back_button = gtk_button_new_with_label(
        "← Volver a competiciones"
    );

    gtk_widget_add_css_class(
        back_button,
        "nav-button"
    );

    gtk_widget_set_halign(
        back_button,
        GTK_ALIGN_START
    );

    g_signal_connect(
        back_button,
        "clicked",
        G_CALLBACK(on_back_clicked),
        stack
    );

    heading = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        7
    );

    title = gtk_label_new(competition.name);
    gtk_widget_add_css_class(title, "page-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_label_set_wrap(GTK_LABEL(title), TRUE);

    const char *location =
        competition.country_code[0] != '\0'
            ? competition.country_code
            : competition.confederation;

    char *subtitle_text = g_strdup_printf(
        "%s · %s",
        location[0] != '\0' ? location : "Internacional",
        competition.season[0] != '\0'
            ? competition.season
            : "Sin temporada"
    );

    subtitle = gtk_label_new(subtitle_text);
    g_free(subtitle_text);

    gtk_widget_add_css_class(subtitle, "page-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(heading), title);
    gtk_box_append(GTK_BOX(heading), subtitle);

    gtk_box_append(GTK_BOX(header), back_button);
    gtk_box_append(GTK_BOX(header), heading);

    /*
     * Competition information
     */

    information = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        14
    );

    gtk_widget_add_css_class(
        information,
        "competition-detail-section"
    );

    GtkWidget *information_title = gtk_label_new(
        "Información general"
    );

    gtk_widget_add_css_class(
        information_title,
        "region-title"
    );

    gtk_widget_set_halign(
        information_title,
        GTK_ALIGN_START
    );

    gtk_box_append(
        GTK_BOX(information),
        information_title
    );

    gtk_box_append(
        GTK_BOX(information),
        create_information_row(
            "Competición",
            competition.name
        )
    );

    gtk_box_append(
        GTK_BOX(information),
        create_information_row(
            "Tipo",
            competition_type_to_string(competition.type)
        )
    );

    gtk_box_append(
        GTK_BOX(information),
        create_information_row(
            "Estado",
            competition_status_to_string(competition.status)
        )
    );

    gtk_box_append(
        GTK_BOX(information),
        create_information_row(
            "Temporada",
            competition.season[0] != '\0'
                ? competition.season
                : "Sin temporada"
        )
    );

    if (competition.confederation[0] != '\0') {
        gtk_box_append(
            GTK_BOX(information),
            create_information_row(
                "Confederación",
                competition.confederation
            )
        );
    }

    if (competition.division > 0) {
        char *division_text = g_strdup_printf(
            "División %d",
            competition.division
        );

        gtk_box_append(
            GTK_BOX(information),
            create_information_row(
                "Categoría",
                division_text
            )
        );

        g_free(division_text);
    }

    /*
     * Future sections
     */

    content = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        18
    );

    gtk_box_append(
        GTK_BOX(content),
        create_section_placeholder(
            "Clasificación",
            "La tabla de posiciones y el rendimiento de los equipos participantes aparecerán aquí."
        )
    );

    gtk_box_append(
        GTK_BOX(content),
        create_section_placeholder(
            "Partidos",
            "Aquí aparecerán el calendario, las jornadas y los resultados de la competición."
        )
    );


    gtk_box_append(
        GTK_BOX(content),
        create_section_placeholder(
            "Estadísticas",
            "Aquí estarán disponibles los goleadores y las estadísticas de la competición."
        )
    );

    gtk_box_append(GTK_BOX(view), header);
    gtk_box_append(GTK_BOX(view), information);
    gtk_box_append(GTK_BOX(view), content);


    return scroll_view_create(view);
}
