
#ifndef FUTBOLHUB_WINDOW_H
#define FUTBOLHUB_WINDOW_H

#include <gtk/gtk.h>

#include "database/database.h"

GtkWidget *window_create(
    GtkApplication *app,
    Database *database
);

#endif
