#include "ui/match_card.h"

GtkWidget *match_card_create(
    const char *competition,
    const char *home_team,
    const char *away_team,
    const char *match_time,
    gboolean live)
{
    GtkWidget *card;
    GtkWidget *league;
    GtkWidget *teams;
    GtkWidget *time;
    GtkWidget *status;
    GtkWidget *content;

    card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);

    gtk_widget_add_css_class(card, "match-card");

    content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

    league = gtk_label_new(competition);
    gtk_widget_add_css_class(league, "match-competition");
    gtk_widget_set_halign(league, GTK_ALIGN_START);

    teams = gtk_label_new(NULL);

    char *teams_text = g_strdup_printf(
        "%s     VS     %s",
        home_team,
        away_team
    );

    gtk_label_set_text(GTK_LABEL(teams), teams_text);
    g_free(teams_text);

    gtk_widget_add_css_class(teams, "match-teams");

    time = gtk_label_new(match_time);
    gtk_widget_add_css_class(time, "match-time");
    gtk_widget_set_halign(time, GTK_ALIGN_START);

    status = gtk_label_new(live ? "EN DIRECT" : "PRÓXIMAMENTE");

    gtk_widget_add_css_class(
        status,
        live ? "live-status" : "upcoming-status"
    );

    gtk_widget_set_halign(status, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(content), league);
    gtk_box_append(GTK_BOX(content), teams);
    gtk_box_append(GTK_BOX(content), time);
    gtk_box_append(GTK_BOX(content), status);

    gtk_box_append(GTK_BOX(card), content);

    return card;
}
