
#ifndef FUTBOLHUB_COMPETITION_DETAIL_VIEW_H
#define FUTBOLHUB_COMPETITION_DETAIL_VIEW_H

#include <gtk/gtk.h>

#include "database/database.h"

GtkWidget *competition_detail_view_create(
    Database *database,
    int competition_id,
    GtkStack *stack
);

#endif
