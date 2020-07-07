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

#include <stdio.h>

#include <glib.h>
#include <glib/gprintf.h>

#include <getopt.h>			/* for GNU getopt_long */

#include "grobot.h"			/* the robot structure, and robot manipulation
								   routines */

#include "api.h"			/* robot API, as Scheme functions */
#include "ui-window.h"
#include "config.h"
#include "configs.h"
#include "map.h"			/* Game Map */

/************************************************************************
 * gint is_file_readable (const gchar *filename)                        *
 *                                                                      *
 * Checks if a file is a readable file. We will use this function as    *
 * part of a sanity check, before we get anywhere near having to open   *
 * files. This will save on error checking later on, when we may have   *
 * already initialized another environment (Curses, X Windows, ...)     *
 ************************************************************************/
static gboolean
is_file_readable(const gchar *filename)
{
	FILE *stream;

	stream = fopen(filename, "r");
	if (stream == NULL)
	{
		/* Failed */
		return (FALSE);
	}

	/* Success */
	fclose(stream);
	return (TRUE);
}

static gboolean
try_file_path(gchar *given_file, gchar *path)
{

  if (NULL == path)
    {
      return(is_file_readable(given_file));
    }
  else
    {
      gchar check_path[MAX_PATH];
      g_strlcpy(check_path, path, MAX_PATH);
      g_strlcat(check_path, "/", MAX_PATH);
      g_strlcat(check_path, given_file, MAX_PATH);
      if (try_file_path(check_path, NULL))
	{
	  g_strlcpy(given_file, check_path, MAX_PATH);
	  return(TRUE);
	}
      else
	{
	return(FALSE);
	}
    }
}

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

/**
 * Argument Parsing
 * 
 */

static gint robot_energy = DEFAULT_ENERGY;
static gint robot_shields = DEFAULT_SHIELDS;
static gchar *map_filename = NULL;
static gboolean version = FALSE;

static GOptionEntry entries[] =
{
 { "energy", 'e', 0, G_OPTION_ARG_INT, &robot_energy, "Starting energy for the robot.", "N" },
 { "shields", 's', 0, G_OPTION_ARG_INT, &robot_shields, "Starting shields for the robot", "N" },
 { "map-file", 'f', 0, G_OPTION_ARG_FILENAME, &map_filename, "Map file to load on startup.", "M" },
 { "version", 'V', 0, G_OPTION_ARG_NONE, &version, "Print version information and exit.", NULL },
 { NULL }
};

/************************************************************************
 * void exit_nicely()                                                   *
 *                                                                      *
 * A function that allows the program to exit nicely, after freeing all *
 * memory pointers, etc.                                                *
 ************************************************************************/
void
exit_nicely(GRobot *robot)
{
	glong score, energy, shields, shots, units;

	/* Show statistics */
	g_object_get(G_OBJECT(robot),
		"shields", &shields,
		"energy", &energy,
		"units", &units, "shots", &shots, "score", &score, NULL);

	g_printf(
		"\n-----------------------STATISTICS-----------------------\n");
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

	//       	g_thread_exit(0);
}

void
death(GRobot *robot)
{
	exit_nicely(robot);
	/* We get a ref increment on a signal */
	g_object_unref(G_OBJECT(robot));
}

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

/************************************************************************
 * int main(int argc, char *argv[])                                  *
 *                                                                      *
 * Entry point                                                          *
 ************************************************************************/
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
      exit(1);
    }

  if(version)
    version_info();

  /* Check that files have been given */
  if (map_filename == NULL)
    {
      map_filename = g_malloc(MAX_PATH);
      g_strlcpy(map_filename, DEFAULT_MAP, MAX_PATH);
      g_printerr("%s: map file not specified, trying default: %s\n",
		 argv[0], map_filename);
    }

  /* Check that files exist */
  if (!try_file_paths(map_filename, getenv(MAPS_PATH_ENV), MAPS_PATH))
    {
      g_printerr("%s: %s: game map file does not exist or is not readable\n",
		 argv[0], map_filename);
      g_free(map_filename);
      map_filename = NULL;
    }
  else
    {
      g_printf("%s: Using map file: %s\n", argv[0], map_filename);
    }

  /* Now the Scheme file */
  g_print("argc: %d; argv[argc - 1]: %s\n", argc, argv[argc - 1]);
  gchar *scheme_filename = NULL;
  if (scheme_filename != NULL)
    {
      if (!try_file_paths(scheme_filename, getenv(SCRIPTS_PATH_ENV), SCRIPTS_PATH))
	{
	  g_printerr("%s: %s: scheme file does not exist or is not readable\n",
		     argv[0], scheme_filename);
	  exit(EXIT_FAILURE);
	}
      else
	{
	  g_printf("%s: Using scheme file: %s\n", argv[0], scheme_filename);
	}
    }
  else
    {
      /* argv[2] can't be NULL as argv[3] may also be NULL */
      scheme_filename = "";
    }

  g_printf("%s: Initializing map\n", argv[0]);
  Map *map = map_new_blank(DEFAULT_MAP_ROWS, DEFAULT_MAP_COLUMNS);
  if(NULL == map)
    {
      g_printerr("Failure to initialize map\n");
      exit(EXIT_FAILURE);
    }
  if(NULL != map_filename)
    if(!map_load_filename(map, map_filename))
      {
	g_printerr("%s failed to load map file: %s", argv[0], map_filename);
	exit(EXIT_FAILURE);
      }

  g_printf("%s: Initializing robot\n", argv[0]);
  /* Create a robot Object */
  GRobot *robot = g_robot_new(robot_energy, robot_shields, 0, 0, map);

  g_assert(robot != NULL);

  /* ensure the robot is placed properly */
  map_auto_place_robot(map, robot);

  g_printf("Loading GTK Interface ... Please wait\n\n");
  ui_gui_init(map, robot);

  g_signal_connect(G_OBJECT(robot), "death", G_CALLBACK(death), NULL);

  GThread *guile_thread = api_init(argc, argv, robot);

  ui_gui_main(robot);

  exit_nicely(robot);
  g_thread_unref(guile_thread);
  g_object_unref(map);
  g_object_unref(robot);

  return EXIT_SUCCESS; /* never gets here, but keeps compiler happy */
}
