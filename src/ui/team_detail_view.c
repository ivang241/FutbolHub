#include "ui/team_detail_view.h"

#include "sports/team.h"
#include "sports/team_repository.h"

#include <sqlite3.h>
#include <stdio.h>

typedef struct {
    int shirt_number;
    char name[120];
    char position[40];
    char nationality[4];
} SquadPlayer;

static void on_back_clicked(GtkButton *button, gpointer user_data)
{
    (void)button;

    GtkStack *stack = GTK_STACK(user_data);
    gtk_stack_set_visible_child_name(stack, "competition-detail");
}

static GtkWidget *create_player_row(const SquadPlayer *player)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_add_css_class(row, "standings-row");

    char number_text[16];

    if (player->shirt_number > 0) {
        snprintf(number_text, sizeof(number_text),
                 "#%d", player->shirt_number);
    } else {
        snprintf(number_text, sizeof(number_text), "—");
    }

    GtkWidget *number = gtk_label_new(number_text);
    gtk_widget_set_size_request(number, 42, -1);
    gtk_widget_add_css_class(number, "page-subtitle");

    GtkWidget *details = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
    gtk_widget_set_hexpand(details, TRUE);

    GtkWidget *name = gtk_label_new(player->name);
    gtk_label_set_xalign(GTK_LABEL(name), 0);
    gtk_label_set_ellipsize(GTK_LABEL(name), PANGO_ELLIPSIZE_END);

    GtkWidget *position = gtk_label_new(
        player->position[0] ? player->position : "Posición no disponible"
    );
    gtk_label_set_xalign(GTK_LABEL(position), 0);
    gtk_widget_add_css_class(position, "page-subtitle");

    gtk_box_append(GTK_BOX(details), name);
    gtk_box_append(GTK_BOX(details), position);

    GtkWidget *nationality = gtk_label_new(
        player->nationality[0] ? player->nationality : "—"
    );
    gtk_widget_add_css_class(nationality, "page-subtitle");

    gtk_box_append(GTK_BOX(row), number);
    gtk_box_append(GTK_BOX(row), details);
    gtk_box_append(GTK_BOX(row), nationality);

    return row;
}

static GtkWidget *create_squad(
    Database *database,
    int team_id,
    int season_id
)
{
    GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);

    const char *sql =
        "SELECT "
        "    p.id, "
        "    p.name, "
        "    COALESCE(tp.position, p.position, ''), "
        "    COALESCE(c.code, ''), "
        "    COALESCE(tp.shirt_number, 0) "
        "FROM team_players tp "
        "INNER JOIN players p ON p.id = tp.player_id "
        "LEFT JOIN countries c ON c.id = p.nationality_id "
        "WHERE tp.team_id = ?1 "
        "AND tp.season_id = ?2 "
        "ORDER BY "
        "    CASE WHEN tp.shirt_number IS NULL THEN 1 ELSE 0 END, "
        "    tp.shirt_number, "
        "    p.name;";

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        GtkWidget *error = gtk_label_new(
            "No se pudo consultar la plantilla del equipo."
        );
        gtk_label_set_xalign(GTK_LABEL(error), 0);
        gtk_box_append(GTK_BOX(list), error);
        return list;
    }

    sqlite3_bind_int(statement, 1, team_id);
    sqlite3_bind_int(statement, 2, season_id);

    int player_count = 0;

    while (sqlite3_step(statement) == SQLITE_ROW) {
        SquadPlayer player = {0};

        const unsigned char *name = sqlite3_column_text(statement, 1);
        const unsigned char *position = sqlite3_column_text(statement, 2);
        const unsigned char *nationality = sqlite3_column_text(statement, 3);

        player.shirt_number = sqlite3_column_int(statement, 4);

        snprintf(
            player.name,
            sizeof(player.name),
            "%s",
            name ? (const char *)name : "Jugador desconocido"
        );

        snprintf(
            player.position,
            sizeof(player.position),
            "%s",
            position ? (const char *)position : ""
        );

        snprintf(
            player.nationality,
            sizeof(player.nationality),
            "%s",
            nationality ? (const char *)nationality : ""
        );

        gtk_box_append(GTK_BOX(list), create_player_row(&player));
        player_count++;
    }

    sqlite3_finalize(statement);

    if (player_count == 0) {
        GtkWidget *empty = gtk_label_new(
            "No hay jugadores registrados para esta temporada.\n"
            "Sincroniza la plantilla desde API-Football."
        );

        gtk_label_set_xalign(GTK_LABEL(empty), 0);
        gtk_label_set_wrap(GTK_LABEL(empty), TRUE);
        gtk_widget_add_css_class(empty, "page-subtitle");

        gtk_box_append(GTK_BOX(list), empty);
    }

    return list;
}

GtkWidget *team_detail_view_create(
    Database *database,
    int team_id,
    int season_id,
    GtkStack *stack
)
{
    if (!database || !stack || team_id <= 0 || season_id <= 0) {
        return gtk_label_new("No se pudo abrir el equipo.");
    }

    Team team = {0};

    if (team_repository_get_by_id(database, team_id, &team) != SQLITE_OK) {
        return gtk_label_new("No se encontró el equipo.");
    }

    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 18);
    gtk_widget_set_margin_start(page, 24);
    gtk_widget_set_margin_end(page, 24);
    gtk_widget_set_margin_top(page, 20);
    gtk_widget_set_margin_bottom(page, 24);

    /* Navegación */
    GtkWidget *back_button = gtk_button_new_with_label("← Volver a la competición");
    gtk_widget_set_halign(back_button, GTK_ALIGN_START);

    g_signal_connect(
        back_button,
        "clicked",
        G_CALLBACK(on_back_clicked),
        stack
    );

    gtk_box_append(GTK_BOX(page), back_button);

    /* Información del equipo */
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);

    GtkWidget *team_name = gtk_label_new(team.name);
    gtk_label_set_xalign(GTK_LABEL(team_name), 0);
    gtk_label_set_wrap(GTK_LABEL(team_name), TRUE);
    gtk_widget_add_css_class(team_name, "title-1");

    gtk_box_append(GTK_BOX(header), team_name);

    if (team.short_name[0] != '\0') {
        GtkWidget *short_name = gtk_label_new(team.short_name);
        gtk_label_set_xalign(GTK_LABEL(short_name), 0);
        gtk_widget_add_css_class(short_name, "page-subtitle");
        gtk_box_append(GTK_BOX(header), short_name);
    }

    if (team.founded > 0) {
        char founded_text[64];

        snprintf(
            founded_text,
            sizeof(founded_text),
            "Fundado en %d",
            team.founded
        );

        GtkWidget *founded = gtk_label_new(founded_text);
        gtk_label_set_xalign(GTK_LABEL(founded), 0);
        gtk_widget_add_css_class(founded, "page-subtitle");
        gtk_box_append(GTK_BOX(header), founded);
    }

    gtk_box_append(GTK_BOX(page), header);

    /* Plantilla */
    GtkWidget *section_title = gtk_label_new("Plantilla");
    gtk_label_set_xalign(GTK_LABEL(section_title), 0);
    gtk_widget_add_css_class(section_title, "title-2");

    gtk_box_append(GTK_BOX(page), section_title);

    GtkWidget *squad = create_squad(database, team_id, season_id);
    gtk_box_append(GTK_BOX(page), squad);

    /* Contenedor desplazable */
    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(scroll),
        GTK_POLICY_NEVER,
        GTK_POLICY_AUTOMATIC
    );

    gtk_scrolled_window_set_child(
        GTK_SCROLLED_WINDOW(scroll),
        page
    );

    return scroll;
}