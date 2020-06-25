/* Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * GNU Robots, ui-arena.h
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

#ifndef __UI_STATUS_H__
#define __UI_STATUS_H__

#include <gtk/gtk.h>

#include "map.h"
#include "grobot.h"

G_BEGIN_DECLS

#define UI_TYPE_STATUS ui_status_get_type()
#define UI_STATUS(obj) \
    G_TYPE_CHECK_INSTANCE_CAST(obj, UI_TYPE_STATUS, UIStatus)
#define IS_UI_STATUS(obj) \
    G_TYPE_CHECK_INSTANCE_TYPE(obj, UI_TYPE_STATUS)

typedef struct _UIStatus UIStatus;
typedef struct _UIStatusClass UIStatusClass;
typedef struct _UIStatusPrivate UIStatusPrivate;

struct _UIStatus
{
  GtkTable widget;
  UIStatusPrivate* priv;
};

struct _UIStatusClass
{
  GtkTableClass parent_class;
};

GType ui_status_get_type(void) G_GNUC_CONST;

/* Constructor */
GtkWidget *ui_status_new      ();

/* Methods */
GRobot*    ui_status_get_robots (UIStatus *self);
void       ui_status_set_robot  (UIStatus *self, GRobot *robot);

G_END_DECLS

#endif
