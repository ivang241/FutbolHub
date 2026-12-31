
#ifndef FUTBOLHUB_COMPETITIONS_VIEW_H
#define FUTBOLHUB_COMPETITIONS_VIEW_H

#include <gtk/gtk.h>

#include "database/database.h"

GtkWidget *competitions_view_create(
    Database *database,
    GtkStack *stack
);

#endif
