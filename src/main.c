/* Copyright (C) 1998 Jim Hall <jhall@freedos.org>
 * Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * GNU Robots game engine. This is the main() program, using GNU
 * Guile as the backend to handle the language.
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

#include <gio/gio.h>
#include <glib.h>
#include <glib/gprintf.h>

#include "config.h"
#include "configs.h"
#include "grobot.h"     /* the robot structure, and robot manipulation routines */
#include "api.h"	/* robot API, as Scheme functions */
#include "map.h"	/* Game Map */
#include "ui-window.h"

/** Function to check whether a file exists or exists in in a given
 * path.
 *
 * The idea is to change given_file to a form that can be readily used
 * in an open operation by appending path information.
 *
 * This function does not check file type or file readability; only
 * existence.
 *
 * \param[in, out] given_file expects the file name to search for. If
 *                 the file is found, returns TRUE, if not, it looks
 *                 for it in path1 and then path2 and updates
 *                 given_file accordingly if it is found.
 * \param[in] path path to search for the file or NULL if no
 *                 search is desired for path.
 *
 * \returns TRUE if the file is found; FALSE otherwise.
 */
static gboolean
try_file_path(gchar *given_file, gchar *path)
{
  if (NULL == path)
    {
      GFile *file = g_file_new_for_path(given_file);
      gboolean retval = g_file_query_exists(file, NULL);
      g_object_unref(file);
      return retval;
    }
  else
    {
      gchar *check_path = g_build_filename(path, given_file, NULL);

      if (try_file_path(check_path, NULL))
	{
	  g_strlcpy(given_file, check_path, MAX_PATH);
	  g_free(check_path);
	  return TRUE;
	}
      else
	{
	  g_free(check_path);
	  return FALSE;
	}
    }
}

/** Function to check whether a file exists or exists in in given
 * paths.
 *
 * The idea is to change given_file to a form that can be readily used
 * in an open operation by appending path information.
 *
 * \sa try_file_path
 *
 * \param[in, out] given_file expects the file name to search for. If
 *                 the file is found, returns TRUE, if not, it looks
 *                 for it in path1 and then path2 and updates
 *                 given_file accordingly if it is found.
 * \param[in] path1 first path to search for the file or NULL if no
 *                 search is desired for path1.
 * \param[in] path2 second path to search for the file or NULL if no
 *                 search is desired for path2.
 *
 * \returns TRUE if the file is found; FALSE otherwise.
 */
static gboolean
try_file_paths(gchar *given_file, gchar *path1, gchar *path2)
{
  if (try_file_path(given_file, NULL))
    return(TRUE);
  else if (NULL != path1 && try_file_path(given_file, path1))
    return(TRUE);
  else if (NULL != path2 && try_file_path(given_file, path2))
    return(TRUE);
  else
    return(FALSE);
}

/** File-local variable to hold the energy to use to when creating the robot.
 *
 * DEFAULT_ENERGY is defined in configs.h.
 */
static gint robot_energy = DEFAULT_ENERGY;
/** File-local variable to hold the shields to use to when creating the robot.
 *
 * DEFAULT_SHIELDS is defined in configs.h.
 */
static gint robot_shields = DEFAULT_SHIELDS;
/** File-local variable to hold the map filename to load into the map.
 */
static gchar *map_filename = NULL;
/** Flag determining whether the user is requesting version information.
 */
static gboolean version = FALSE;
/** Flag determining whether to enter map editing mode.
 */
static gboolean map_edit = FALSE;

/** Program options.
 */
static GOptionEntry entries[] =
{
 { "energy", 'e', 0, G_OPTION_ARG_INT, &robot_energy, "Starting energy for the robot.", "N" },
 { "shields", 's', 0, G_OPTION_ARG_INT, &robot_shields, "Starting shields for the robot", "N" },
 { "map-file", 'f', 0, G_OPTION_ARG_FILENAME, &map_filename, "Map file to load on startup.", "M" },
 { "map-edit", 'm', 0, G_OPTION_ARG_NONE, &map_edit, "Enable map editing mode.", NULL },
 { "version", 'V', 0, G_OPTION_ARG_NONE, &version, "Print version information and exit.", NULL },
 { NULL }
};

/** Prints a summary of the robot's statistics after the game ends.
 *
 * This function is used as a signal handler for robot-death.
 *
 * \param[in] robot the robot whose summary is to be printed.
 */
static void
print_robot_summary(GRobot *robot)
{
  g_return_if_fail(G_IS_ROBOT(robot));

  glong score, energy, shields, shots, units;

  /* Show statistics */
  g_object_get(G_OBJECT(robot),
	       "shields", &shields,
	       "energy", &energy,
	       "units", &units,
	       "shots", &shots,
	       "score", &score,
	       NULL);

  g_printf("\n-----------------------STATISTICS-----------------------\n");
  g_printf("Shields: %ld\n", (shields < 0 ? 0 : shields));
  g_printf("Energy: %ld\n", (energy < 0 ? 0 : energy));
  g_printf("Units walked: %ld\n", (units < 0 ? 0 : units));
  g_printf("Shots: %ld\n", (shots < 0 ? 0 : shots));
  g_printf("Score: %ld\n", score);

  /* Show results, if any */
  if (shields < 1)
    {
      g_printf("** Robot took too much damage, and died.\n");
    }

  else if (energy < 1)
    {
      g_printf("** Robot ran out of energy.\n");
    }

  /* We get a ref increment on a signal */
  g_object_unref(G_OBJECT(robot));
}

/** Prints version information to stdout and exits.
 *
 */
static void
version_info(void)
{
  /* Display version, then quit */
  g_printf("%s\n\n", PKGINFO);
  g_printf("%s\n\n", COPYRIGHT);
  g_printf
    ("GNU Robots is free software: you can redistribute it and/or modify\n"
     "it under the terms of the GNU General Public License as published by\n"
     "the Free Software Foundation, either version 3 of the License, or\n"
     "(at your option) any later version.\n");
  g_printf
    ("\nGNU Robots is distributed in the hope that it will be useful,\n"
     "but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
     "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n"
     "GNU General Public License for more details.\n");
  g_printf
    ("\nYou should have received a copy of the GNU General Public License\n"
     "along with GNU Robots.  If not, see <http://www.gnu.org/licenses/>.\n");

  exit(EXIT_SUCCESS);
}

/** Entry point
 *
 * \param[in] argc the number of arguments in argv plus 1.
 * \param[in] argv the arguments passed to the program (as strings).
 */
int
main(int argc, char **argv)
{
  GError *error = NULL;
  GOptionContext *context = NULL;

  context = g_option_context_new(PKGINFO);

  g_option_context_add_main_entries(context, entries, NULL);
  g_option_context_add_group(context, ui_window_gtk_option_group());
  if(!g_option_context_parse(context, &argc, &argv, &error))
    {
      g_printerr("Option parsing failed: %s\n", error->message);
      exit(EXIT_FAILURE);
    }

  if(version)
    version_info();

  /* Check that files have been given */
  if (map_filename == NULL)
    {
      map_filename = g_malloc(MAX_PATH);
      g_strlcpy(map_filename, DEFAULT_MAP, MAX_PATH);
      g_printerr("%s: map file not specified, trying default: %s\n",
		 g_get_prgname(), map_filename);
    }

  /* Check that files exist */
  if (!try_file_paths(map_filename, getenv(MAPS_PATH_ENV), MAPS_PATH))
    {
      g_printerr("%s: %s: game map file does not exist or is not readable\n",
		 g_get_prgname(), map_filename);
      g_free(map_filename);
      map_filename = NULL;
    }
  else
    {
      g_printf("%s: Using map file: %s\n", g_get_prgname(), map_filename);
    }

  /* Now the Scheme file */
  if (argc > 1)
    {
      if (!try_file_paths(argv[1], getenv(SCRIPTS_PATH_ENV), SCRIPTS_PATH))
	{
	  g_printerr("%s: %s: scheme file does not exist or is not readable\n",
		     g_get_prgname(), argv[1]);
	  exit(EXIT_FAILURE);
	}
      else
	{
	  g_printf("%s: Using scheme file: %s\n", g_get_prgname(), argv[1]);
	}
    }

  /* Create the Map Object */
  g_printf("%s: Initializing map\n", g_get_prgname());
  Map *map = map_new_blank(DEFAULT_MAP_ROWS, DEFAULT_MAP_COLUMNS);
  g_return_val_if_fail(G_IS_MAP(map), EXIT_FAILURE);

  if(NULL != map_filename)
    {
      GError *error = NULL;
      map_load_filename(map, map_filename, &error);
      if(NULL != error)
	{
	  g_printerr("%s failed to load map file: %s\nERR: %s\n",
		     g_get_prgname(), map_filename, error->message);
	  g_clear_error(&error);
	  exit(EXIT_FAILURE);
	}
    }

  /* Create a robot Object */
  g_printf("%s: Initializing robot\n", g_get_prgname());
  GRobot *robot = g_robot_new(robot_energy, robot_shields, 0, 0, map);
  g_return_val_if_fail(G_IS_ROBOT(robot), EXIT_FAILURE);

  /* Place the Robot on the Map */
  map_auto_place_robot(map, robot);

  g_signal_connect(G_OBJECT(robot), "death",
		   G_CALLBACK(print_robot_summary), NULL);

  /* Initialize Guile/Scheme */
  GThread *guile_thread = api_init(argc, argv, robot, map, map_edit);

  /* Initialize the GUI */
  g_printf("Loading GTK Interface ... Please wait\n\n");
  ui_window_main(map, robot, argc, argv, map_edit);

  print_robot_summary(robot);
  g_thread_unref(guile_thread);
  g_object_unref(map);
  g_object_unref(robot);

  return EXIT_SUCCESS; /* never gets here, but keeps compiler happy */
}
