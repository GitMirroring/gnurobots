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

#include "grobot.h"

G_BEGIN_DECLS

/** Standard GObject class.  Necessary to make UI_TYPE_STATUS work,
 *  for instance.
 */
GType ui_status_get_type(void) G_GNUC_CONST;

#define UI_TYPE_STATUS ui_status_get_type()
/** Use this to cast to UIStatus.
 */
#define UI_STATUS(obj)						\
    G_TYPE_CHECK_INSTANCE_CAST(obj, UI_TYPE_STATUS, UIStatus)
/** Use this to test whether this is a valid UIStatus object.
 */
#define IS_UI_STATUS(obj) \
    G_TYPE_CHECK_INSTANCE_TYPE(obj, UI_TYPE_STATUS)

/** Main typedef for the UIStatus object.
 */
typedef struct _UIStatus UIStatus;
/** Main typedef for the UIStatus class object.
 */
typedef struct _UIStatusClass UIStatusClass;
/** Main typedef for the UIStatus private data.
 */
typedef struct _UIStatusPrivate UIStatusPrivate;

/** Main struct for the UIStatus object.
 */
struct _UIStatus
{
  GtkTable widget;       /*!< the UIStatus's parent instance. */
  UIStatusPrivate* priv; /*!< Private data for UIStatus. */
};

/** Class struct for UIStatus.
 */
struct _UIStatusClass
{
  GtkTableClass parent_class; /*!< Pointer to the parent class instance. */
};

/** Constructor to create a new UIStatus object.
 *
 * \returns the UIStatus cast as a GtkWidget.
 */
GtkWidget *ui_status_new      ();

/** Function to set the robot for UIStatus.
 *
 * \param[in, out] self the object to set the robot on.
 * \param[in]      robot the robot to set on UIStatus.
 */
void       ui_status_set_robot  (UIStatus *self, GRobot *robot);
/** Function to get the robot for UIStatus.
 *
 * \param[in] self the object to inquire on.
 *
 * \returns the GRobot that is associated with this UIStatus object.
 */
GRobot*    ui_status_get_robot  (UIStatus *self);

G_END_DECLS

#endif
