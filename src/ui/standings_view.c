#include "ui/standings_view.h"

#include <stdio.h>
#include <string.h>

#include "sports/standing.h"
#include "sports/standing_repository.h"
#include "sports/team.h"
#include "sports/team_repository.h"
#include "ui/team_detail_view.h"

#define STANDINGS_MAX_TEAMS 40

typedef struct {
    Database *database;
    GtkStack *stack;
    int team_id;
    int season_id;
} TeamButtonContext;

static void on_team_clicked(GtkButton *button, gpointer user_data)
{
    (void)button;

    TeamButtonContext *context = user_data;

    GtkWidget *existing = gtk_stack_get_child_by_name(
        context->stack,
        "team-detail"
    );

    if (existing != NULL) {
        gtk_stack_remove(context->stack, existing);
    }

    GtkWidget *detail = team_detail_view_create(
        context->database,
        context->team_id,
        context->season_id,
        context->stack
    );

    gtk_stack_add_named(
        context->stack,
        detail,
        "team-detail"
    );

    gtk_stack_set_visible_child_name(
        context->stack,
        "team-detail"
    );

    g_object_set_data_full(
        G_OBJECT(detail),
        "team-button-context",
        context,
        g_free
    );
}

static GtkWidget *create_label(
    const char *text,
    const char *css_class,
    GtkAlign alignment
)
{
    GtkWidget *label = gtk_label_new(text);

    gtk_widget_add_css_class(label, css_class);
    gtk_widget_set_halign(label, alignment);

    return label;
}

static int get_current_season(
    Database *database,
    int competition_id,
    int *season_id,
    char *season_name,
    size_t name_capacity
)
{
    sqlite3 *connection = database_get_connection(database);

    if (connection == NULL) {
        return SQLITE_MISUSE;
    }

    const char *sql =
        "SELECT id, name "
        "FROM seasons "
        "WHERE competition_id = ?1 "
        "ORDER BY is_current DESC, name DESC "
        "LIMIT 1;";

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        connection,
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_int(statement, 1, competition_id);

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        *season_id = sqlite3_column_int(statement, 0);

        const unsigned char *name =
            sqlite3_column_text(statement, 1);

        snprintf(
            season_name,
            name_capacity,
            "%s",
            name != NULL ? (const char *)name : ""
        );

        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

static void attach_cell(
    GtkGrid *grid,
    const char *text,
    const char *css_class,
    int column,
    int row,
    GtkAlign alignment
)
{
    GtkWidget *label = create_label(
        text,
        css_class,
        alignment
    );

    gtk_grid_attach(
        grid,
        label,
        column,
        row,
        1,
        1
    );
}

static GtkWidget *create_empty_state(
    const char *message
)
{
    GtkWidget *box;
    GtkWidget *title;
    GtkWidget *description;

    box = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        8
    );

    gtk_widget_add_css_class(
        box,
        "standings-empty"
    );

    title = gtk_label_new("Clasificación no disponible");

    gtk_widget_add_css_class(
        title,
        "region-title"
    );

    description = gtk_label_new(message);

    gtk_widget_add_css_class(
        description,
        "page-subtitle"
    );

    gtk_label_set_wrap(
        GTK_LABEL(description),
        TRUE
    );

    gtk_box_append(GTK_BOX(box), title);
    gtk_box_append(GTK_BOX(box), description);

    return box;
}

static GtkWidget *create_table(
    Database *database,
    const Standing *standings,
    size_t count,
    int season_id,
    GtkStack *stack
)
{
    GtkWidget *container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *grid = gtk_grid_new();

    gtk_widget_add_css_class(container, "standings-container");
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_widget_set_hexpand(grid, TRUE);

    const char *headers[] = {
        "POS", "EQUIPO", "PJ", "PG", "PE",
        "PP", "GF", "GC", "DG", "PTS"
    };

    for (int i = 0; i < 10; i++) {
        attach_cell(
            GTK_GRID(grid),
            headers[i],
            "standings-header",
            i,
            0,
            i == 1 ? GTK_ALIGN_START : GTK_ALIGN_CENTER
        );
    }

    for (size_t i = 0; i < count; i++) {
        const Standing *standing = &standings[i];

        Team team = {0};

        int team_result = team_repository_get_by_id(
            database,
            standing->team_id,
            &team
        );

        const char *team_name = team_result == SQLITE_OK
            ? team.name
            : "Equipo desconocido";

        char position[16];
        char played[16];
        char won[16];
        char drawn[16];
        char lost[16];
        char goals_for[16];
        char goals_against[16];
        char goal_difference[16];
        char points[16];

        snprintf(position, sizeof(position), "%d", standing->position);
        snprintf(played, sizeof(played), "%d", standing->played);
        snprintf(won, sizeof(won), "%d", standing->won);
        snprintf(drawn, sizeof(drawn), "%d", standing->drawn);
        snprintf(lost, sizeof(lost), "%d", standing->lost);
        snprintf(goals_for, sizeof(goals_for), "%d", standing->goals_for);
        snprintf(goals_against, sizeof(goals_against), "%d", standing->goals_against);
        snprintf(goal_difference, sizeof(goal_difference), "%+d", standing->goal_difference);
        snprintf(points, sizeof(points), "%d", standing->points);

        int row = (int)i + 1;

        attach_cell(
            GTK_GRID(grid),
            position,
            standing->position <= 4
                ? "standings-position-highlight"
                : "standings-cell",
            0,
            row,
            GTK_ALIGN_CENTER
        );

        GtkWidget *team_button = gtk_button_new_with_label(team_name);
        gtk_widget_add_css_class(team_button, "standings-team");
        gtk_widget_set_halign(team_button, GTK_ALIGN_START);

        TeamButtonContext *context = g_new0(TeamButtonContext, 1);
        context->database = database;
        context->stack = stack;
        context->team_id = standing->team_id;
        context->season_id = season_id;

        g_object_set_data_full(
            G_OBJECT(team_button),
            "team-context",
            context,
            g_free
        );

        g_signal_connect(
            team_button,
            "clicked",
            G_CALLBACK(on_team_clicked),
            context
        );

        gtk_grid_attach(GTK_GRID(grid), team_button, 1, row, 1, 1);

        const char *values[] = {
            played, won, drawn, lost,
            goals_for, goals_against,
            goal_difference, points
        };

        for (int j = 0; j < 8; j++) {
            attach_cell(
                GTK_GRID(grid),
                values[j],
                j == 7 ? "standings-points" : "standings-cell",
                j + 2,
                row,
                GTK_ALIGN_CENTER
            );
        }
    }

    gtk_box_append(GTK_BOX(container), grid);

    return container;
}

GtkWidget *standings_view_create(
    Database *database,
    int competition_id,
    GtkStack *stack
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        competition_id <= 0 ||
        stack == NULL) {
        return create_empty_state(
            "No se pudo acceder a la base de datos."
        );
    }

    GtkWidget *view;
    GtkWidget *header;
    GtkWidget *title;
    GtkWidget *season_label;

    view = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        14
    );

    gtk_widget_add_css_class(
        view,
        "competition-detail-section"
    );

    header = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        5
    );

    title = gtk_label_new("Clasificación");

    gtk_widget_add_css_class(
        title,
        "region-title"
    );

    gtk_widget_set_halign(
        title,
        GTK_ALIGN_START
    );

    int season_id = 0;
    char season_name[32] = {0};

    int result = get_current_season(
        database,
        competition_id,
        &season_id,
        season_name,
        sizeof(season_name)
    );

    if (result != SQLITE_OK) {
        gtk_box_append(GTK_BOX(view), title);

        gtk_box_append(
            GTK_BOX(view),
            create_empty_state(
                "Esta competición todavía no tiene temporadas registradas."
            )
        );

        return view;
    }

    char season_text[64];

    snprintf(
        season_text,
        sizeof(season_text),
        "Temporada %s",
        season_name
    );

    season_label = gtk_label_new(season_text);

    gtk_widget_add_css_class(
        season_label,
        "page-subtitle"
    );

    gtk_widget_set_halign(
        season_label,
        GTK_ALIGN_START
    );

    gtk_box_append(GTK_BOX(header), title);
    gtk_box_append(GTK_BOX(header), season_label);
    gtk_box_append(GTK_BOX(view), header);

    Standing standings[STANDINGS_MAX_TEAMS];

    size_t count = standing_repository_get_by_season(
        database,
        season_id,
        standings,
        STANDINGS_MAX_TEAMS
    );

    if (count == 0) {
        gtk_box_append(
            GTK_BOX(view),
            create_empty_state(
                "Todavía no hay posiciones disponibles. "
                "Sincroniza la clasificación para consultar los resultados."
            )
        );

        return view;
    }

    gtk_box_append(
        GTK_BOX(view),
        create_table(
            database,
            standings,
            count,
            season_id,
            stack
        )
    );

    return view;
}