
#ifndef FUTBOLHUB_SEARCH_VIEW_H
#define FUTBOLHUB_SEARCH_VIEW_H

#include <gtk/gtk.h>

GtkWidget *search_view_create(void);

void search_view_update(
    GtkWidget *view,
    const char *query
);

#endif
