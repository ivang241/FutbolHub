#ifndef FUTBOLHUB_MATCH_CARD_H
#define FUTBOLHUB_MATCH_CARD_H

#include <gtk/gtk.h>

GtkWidget *match_card_create(
    const char *competition,
    const char *home_team,
    const char *away_team,
    const char *match_time,
    gboolean live
);

#endif
