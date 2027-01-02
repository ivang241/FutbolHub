#ifndef FUTBOLHUB_TEAM_DETAIL_VIEW_H
#define FUTBOLHUB_TEAM_DETAIL_VIEW_H

#include <gtk/gtk.h>

#include "database/database.h"

GtkWidget *team_detail_view_create(
    Database *database,
    int team_id,
    int season_id,
    GtkStack *stack
);

#endif
