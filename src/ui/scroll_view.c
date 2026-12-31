
#include "ui/scroll_view.h"

GtkWidget *scroll_view_create(GtkWidget *content)
{
    GtkWidget *scrolled;

    scrolled = gtk_scrolled_window_new();

    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(scrolled),
        GTK_POLICY_NEVER,
        GTK_POLICY_AUTOMATIC
    );

    gtk_scrolled_window_set_overlay_scrolling(
        GTK_SCROLLED_WINDOW(scrolled),
        FALSE
    );

    gtk_widget_set_hexpand(scrolled, TRUE);
    gtk_widget_set_vexpand(scrolled, TRUE);

    gtk_scrolled_window_set_child(
        GTK_SCROLLED_WINDOW(scrolled),
        content
    );

    return scrolled;
}
