/* Copyright (C) 1998 Jim Hall <jhall@freedos.org>
 * Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * Robot API for the GNU Robots game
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

#ifndef _API_H
#define _API_H

/** Send an interrupt to Guile causing it to stop processing and drop
 *  to the debugger (if it's in an REPL call anyway).
 *
 * This is accomplished by generating the SIGUSR1 signal.
 */
void            api_interrupt (void);

/** Initialize the Guile environment in a newly created thread.
 *
 * Note: pass unprocessed program arguments (argc and argv) so that
 * Guile can appropriately set its (command-line) data.
 *  
 * When Guile exits, it will call exit() on the program (terminating
 * it).
 *
 * \param[in] argc The number of arguments Guile can processin in argv.
 * \param[in] argv The arguments as strings.
 * \param[in, out] in_robot the robot the API functions are meant to control.
 *
 * \returns a pointer to the GThread created.
 */
GThread*        api_init (gint argc, gchar **argv, gpointer in_robot,
			  gpointer in_map, gboolean map_edit);

#endif /* _API_H */
