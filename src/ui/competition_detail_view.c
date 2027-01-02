#include "ui/competition_detail_view.h"

#include "sports/competition.h"
#include "sports/competition_repository.h"
#include "ui/scroll_view.h"
#include "ui/standings_view.h"

#include <sqlite3.h>
#include <stdio.h>

#define MAX_SEASONS 64

typedef struct {
    Database *database;
    GtkStack *stack;
    int competition_id;

    int season_ids[MAX_SEASONS];
    char season_names[MAX_SEASONS][32];
    size_t season_count;

    GtkWidget *content;
    GtkWidget *season_value;
    GtkWidget *subtitle;
} CompetitionSeasonContext;

static void on_back_clicked(
    GtkButton *button,
    gpointer user_data
)
{
    (void)button;

    gtk_stack_set_visible_child_name(
        GTK_STACK(user_data),
        "competitions"
    );
}

static GtkWidget *create_information_row(
    const char *label_text,
    const char *value_text,
    GtkWidget **value_output
)
{
    GtkWidget *row = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        12
    );

    GtkWidget *label = gtk_label_new(label_text);

    gtk_widget_add_css_class(
        label,
        "competition-detail-label"
    );

    gtk_widget_set_halign(label, GTK_ALIGN_START);
    gtk_widget_set_hexpand(label, TRUE);

    GtkWidget *value = gtk_label_new(value_text);

    gtk_widget_add_css_class(
        value,
        "competition-detail-value"
    );

    gtk_widget_set_halign(value, GTK_ALIGN_END);

    if (value_output != NULL) {
        *value_output = value;
    }

    gtk_box_append(GTK_BOX(row), label);
    gtk_box_append(GTK_BOX(row), value);

    return row;
}

static GtkWidget *create_section_placeholder(
    const char *title_text,
    const char *description_text
)
{
    GtkWidget *section = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        8
    );

    gtk_widget_add_css_class(
        section,
        "competition-detail-section"
    );

    GtkWidget *title = gtk_label_new(title_text);

    gtk_widget_add_css_class(title, "region-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    GtkWidget *description = gtk_label_new(description_text);

    gtk_widget_add_css_class(
        description,
        "page-subtitle"
    );

    gtk_widget_set_halign(description, GTK_ALIGN_START);
    gtk_label_set_wrap(GTK_LABEL(description), TRUE);

    gtk_box_append(GTK_BOX(section), title);
    gtk_box_append(GTK_BOX(section), description);

    return section;
}

static void clear_content(GtkWidget *content)
{
    GtkWidget *child;

    while ((child = gtk_widget_get_first_child(content)) != NULL) {
        gtk_box_remove(GTK_BOX(content), child);
    }
}

static void update_season(
    CompetitionSeasonContext *context,
    unsigned int selected
)
{
    if (selected >= context->season_count) {
        return;
    }

    int season_id = context->season_ids[selected];

    const char *season_name = context->season_names[selected];

    gtk_label_set_text(
        GTK_LABEL(context->season_value),
        season_name
    );

    char *subtitle_text = g_strdup_printf(
        "Temporada %s",
        season_name
    );

    gtk_label_set_text(
        GTK_LABEL(context->subtitle),
        subtitle_text
    );

    g_free(subtitle_text);

    clear_content(context->content);

    gtk_box_append(
        GTK_BOX(context->content),
        standings_view_create(
            context->database,
            context->competition_id,
            season_id,
            context->stack
        )
    );

    gtk_box_append(
        GTK_BOX(context->content),
        create_section_placeholder(
            "Partidos",
            "Aquí aparecerán el calendario, las jornadas y los resultados de la temporada."
        )
    );

    gtk_box_append(
        GTK_BOX(context->content),
        create_section_placeholder(
            "Estadísticas",
            "Aquí estarán disponibles los goleadores y las estadísticas de la temporada."
        )
    );
}

static void on_season_changed(
    GObject *object,
    GParamSpec *pspec,
    gpointer user_data
)
{
    (void)pspec;

    CompetitionSeasonContext *context = user_data;

    unsigned int selected = gtk_drop_down_get_selected(
        GTK_DROP_DOWN(object)
    );

    update_season(context, selected);
}

static int load_seasons(
    Database *database,
    int competition_id,
    CompetitionSeasonContext *context,
    GtkStringList *season_list
)
{
    const char *sql =
        "SELECT id, name "
        "FROM seasons "
        "WHERE competition_id = ?1 "
        "ORDER BY is_current DESC, name DESC "
        "LIMIT 64;";

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_int(statement, 1, competition_id);

    while (sqlite3_step(statement) == SQLITE_ROW &&
           context->season_count < MAX_SEASONS) {

        size_t index = context->season_count;

        context->season_ids[index] = sqlite3_column_int(
            statement,
            0
        );

        const unsigned char *name = sqlite3_column_text(
            statement,
            1
        );

        snprintf(
            context->season_names[index],
            sizeof(context->season_names[index]),
            "%s",
            name != NULL ? (const char *)name : "Desconocida"
        );

        gtk_string_list_append(
            season_list,
            context->season_names[index]
        );

        context->season_count++;
    }

    sqlite3_finalize(statement);

    return SQLITE_OK;
}

GtkWidget *competition_detail_view_create(
    Database *database,
    int competition_id,
    GtkStack *stack
)
{
    if (database == NULL || stack == NULL) {
        return NULL;
    }

    Competition competition = {0};

    if (competition_repository_get_by_id(
            database,
            competition_id,
            &competition
        ) != SQLITE_OK) {
        return NULL;
    }

    GtkWidget *view = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        24
    );

    gtk_widget_add_css_class(view, "home-view");

    /* Encabezado */
    GtkWidget *header = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        14
    );

    GtkWidget *back_button = gtk_button_new_with_label(
        "← Volver a competiciones"
    );

    gtk_widget_add_css_class(back_button, "nav-button");
    gtk_widget_set_halign(back_button, GTK_ALIGN_START);

    g_signal_connect(
        back_button,
        "clicked",
        G_CALLBACK(on_back_clicked),
        stack
    );

    GtkWidget *heading = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        7
    );

    GtkWidget *title = gtk_label_new(competition.name);

    gtk_widget_add_css_class(title, "page-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_label_set_wrap(GTK_LABEL(title), TRUE);

    GtkWidget *subtitle = gtk_label_new("");

    gtk_widget_add_css_class(subtitle, "page-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(heading), title);
    gtk_box_append(GTK_BOX(heading), subtitle);

    gtk_box_append(GTK_BOX(header), back_button);
    gtk_box_append(GTK_BOX(header), heading);

    /* Información general */
    GtkWidget *information = gtk_box_new(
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

    gtk_box_append(GTK_BOX(information), information_title);

    gtk_box_append(
        GTK_BOX(information),
        create_information_row(
            "Competición",
            competition.name,
            NULL
        )
    );

    gtk_box_append(
        GTK_BOX(information),
        create_information_row(
            "Tipo",
            competition_type_to_string(competition.type),
            NULL
        )
    );

    gtk_box_append(
        GTK_BOX(information),
        create_information_row(
            "Estado",
            competition_status_to_string(competition.status),
            NULL
        )
    );

    GtkWidget *season_value = NULL;

    gtk_box_append(
        GTK_BOX(information),
        create_information_row(
            "Temporada seleccionada",
            "Cargando...",
            &season_value
        )
    );

    if (competition.confederation[0] != '\0') {
        gtk_box_append(
            GTK_BOX(information),
            create_information_row(
                "Confederación",
                competition.confederation,
                NULL
            )
        );
    }

    if (competition.division > 0) {
        char division_text[32];

        snprintf(
            division_text,
            sizeof(division_text),
            "División %d",
            competition.division
        );

        gtk_box_append(
            GTK_BOX(information),
            create_information_row(
                "Categoría",
                division_text,
                NULL
            )
        );
    }

    /* Selector global */
    GtkWidget *selector_section = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        12
    );

    GtkWidget *selector_label = gtk_label_new(
        "Seleccionar temporada:"
    );

    gtk_widget_set_valign(
        selector_label,
        GTK_ALIGN_CENTER
    );

    GtkStringList *season_list = gtk_string_list_new(NULL);

    CompetitionSeasonContext *context = g_new0(
        CompetitionSeasonContext,
        1
    );

    context->database = database;
    context->stack = stack;
    context->competition_id = competition_id;
    context->season_value = season_value;
    context->subtitle = subtitle;

    load_seasons(
        database,
        competition_id,
        context,
        season_list
    );

    GtkWidget *dropdown = gtk_drop_down_new(
        G_LIST_MODEL(season_list),
        NULL
    );

    gtk_widget_set_size_request(dropdown, 180, -1);
    gtk_widget_set_halign(dropdown, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(selector_section), selector_label);
    gtk_box_append(GTK_BOX(selector_section), dropdown);

    /* Contenido dependiente de temporada */
    GtkWidget *content = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        18
    );

    context->content = content;

    g_object_set_data_full(
        G_OBJECT(dropdown),
        "competition-season-context",
        context,
        g_free
    );

    g_signal_connect(
        dropdown,
        "notify::selected",
        G_CALLBACK(on_season_changed),
        context
    );

    gtk_box_append(GTK_BOX(view), header);
    gtk_box_append(GTK_BOX(view), selector_section);
    gtk_box_append(GTK_BOX(view), information);
    gtk_box_append(GTK_BOX(view), content);

    if (context->season_count > 0) {
        gtk_drop_down_set_selected(
            GTK_DROP_DOWN(dropdown),
            0
        );

        update_season(context, 0);
    } else {
        gtk_label_set_text(
            GTK_LABEL(season_value),
            "Sin temporadas"
        );

        gtk_label_set_text(
            GTK_LABEL(subtitle),
            "No hay temporadas registradas"
        );

        gtk_box_append(
            GTK_BOX(content),
            create_section_placeholder(
                "Clasificación",
                "Esta competición todavía no tiene temporadas registradas."
            )
        );
    }

    return scroll_view_create(view);
}