/* Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * GNU Robots, ui-window.h.
 *
 * GNU Robots is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GNU Robots is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GNU Robots.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef __UI_WINDOW_H__
#define __UI_WINDOW_H__

#include <gtk/gtk.h>
#include <glib.h>
#include "grobot.h"

G_BEGIN_DECLS

#define UI_WINDOW_TYPE              (ui_window_get_type())
#define UI_WINDOW(obj)              (G_TYPE_CHECK_INSTANCE_CAST((obj), UI_WINDOW_TYPE, UIWindow))
#define UI_WINDOW_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST((klass), UI_WINDOW_TYPE, UIWindowClass))
#define UI_WINDOW_IS_UI_WINDOW(obj)           (G_TYPE_CHECK_INSTANCE_TYPE((obj), UI_WINDOW_TYPE))
#define UI_WINDOW_IS_UI_WINDOW_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), UI_WINDOW_TYPE))
#define UI_WINDOW_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS((obj), UI_WINDOW_TYPE, UIWindowClass))

typedef struct _UIWindow        UIWindow;
typedef struct _UIWindowClass   UIWindowClass;
typedef struct _UIWindowPrivate UIWindowPrivate;

struct _UIWindow
{
  GtkApplicationWindow window;

  /*< private > */
  UIWindowPrivate *priv;
};

struct _UIWindowClass
{
  GtkApplicationWindowClass parent_class;
};

/** Initialize and kick-off the GUI process.  Does not return until
 *  GTK exits.
 *
 * \param[in, out] map The map to display in ui-arena.
 * \param[in, out] robot the robot to track in ui-stats.
 *
 * \returns the status from running the GtkApplication
 */
gint          ui_window_main(Map *map, GRobot *robot, gint argc, gchar **argv,
			     gboolean map_edit);
/** Returns the GOptionGroup to be used in commandline processing.
 *
 * The GOptionGroup is found by calling gtk_get_option_group.
 *
 * Using this should render calling gtk_init unnecessary.
 */
GOptionGroup* ui_window_gtk_option_group();

G_END_DECLS

#endif /* __UI_WINDOW_H__ */
