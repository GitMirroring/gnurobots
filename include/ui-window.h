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

#include <glib.h>
#include "grobot.h"

G_BEGIN_DECLS

/** Initialize and kick-off the GUI process.  Does not return until
 *  GTK exits.
 *
 * \param[in, out] map The map to display in ui-arena.
 * \param[in, out] robot the robot to track in ui-stats.
 */
void          ui_window_main(Map *map, GRobot *robot);
/** Returns the GOptionGroup to be used in commandline processing.
 *
 * The GOptionGroup is found by calling gtk_get_option_group.
 *
 * Using this should render calling gtk_init unnecessary.
 */
GOptionGroup* ui_window_gtk_option_group();

G_END_DECLS

#endif /* __UI_WINDOW_H__ */
