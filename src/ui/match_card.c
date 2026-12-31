
#include "ui/match_card.h"

GtkWidget *match_card_create(const Match *match)
{
    GtkWidget *card;
    GtkWidget *competition;
    GtkWidget *teams;
    GtkWidget *time;
    GtkWidget *status;
    GtkWidget *content;

    if (match == NULL) {
        return NULL;
    }

    card = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        12
    );

    gtk_widget_add_css_class(card, "match-card");

    content = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        8
    );

    competition = gtk_label_new(match->competition);

    gtk_widget_add_css_class(
        competition,
        "match-competition"
    );

    gtk_widget_set_halign(
        competition,
        GTK_ALIGN_START
    );

    teams = gtk_label_new(NULL);

    if (match->status == MATCH_SCHEDULED ||
        match->status == MATCH_POSTPONED) {

        char *text = g_strdup_printf(
            "%s     VS     %s",
            match->home_team,
            match->away_team
        );

        gtk_label_set_text(GTK_LABEL(teams), text);
        g_free(text);

    } else {

        char *text = g_strdup_printf(
            "%s   %d - %d   %s",
            match->home_team,
            match->home_score,
            match->away_score,
            match->away_team
        );

        gtk_label_set_text(GTK_LABEL(teams), text);
        g_free(text);
    }

    gtk_widget_add_css_class(teams, "match-teams");

    time = gtk_label_new(match->start_time);

    gtk_widget_add_css_class(
        time,
        "match-time"
    );

    gtk_widget_set_halign(time, GTK_ALIGN_START);

    status = gtk_label_new(
        match_status_to_string(match->status)
    );

    gtk_widget_add_css_class(
        status,
        match->status == MATCH_LIVE
            ? "live-status"
            : "upcoming-status"
    );

    gtk_widget_set_halign(status, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(content), competition);
    gtk_box_append(GTK_BOX(content), teams);
    gtk_box_append(GTK_BOX(content), time);
    gtk_box_append(GTK_BOX(content), status);

    gtk_box_append(GTK_BOX(card), content);

    return card;
}
