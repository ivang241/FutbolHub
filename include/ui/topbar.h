#ifndef FUTBOLHUB_TOPBAR_H
#define FUTBOLHUB_TOPBAR_H

#include <gtk/gtk.h>

GtkWidget *topbar_create(
    GtkStack *stack,
    GtkWidget *search_view
);

#endif