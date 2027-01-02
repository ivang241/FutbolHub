#ifndef FUTBOLHUB_STANDINGS_VIEW_H
#define FUTBOLHUB_STANDINGS_VIEW_H

#include <gtk/gtk.h>
#include "database/database.h"

GtkWidget *standings_view_create(
    Database *database,
    int competition_id,
    int season_id,
    GtkStack *stack
);

#endif