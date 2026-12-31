
#ifndef FUTBOLHUB_SCROLL_VIEW_H
#define FUTBOLHUB_SCROLL_VIEW_H

#include <gtk/gtk.h>

/*
 * Envuelve el contenido de una vista en un contenedor
 * con desplazamiento vertical automático.
 */
GtkWidget *scroll_view_create(GtkWidget *content);

#endif
