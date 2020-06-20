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
#include "main.h"			/* for this source file */

#define BUFF_LEN 1024

/* Globals (share with api.c) */
GRobot *robot = NULL;		/* The current robot */
UIArena *arena;

/* void gui_init(); */
/* void gui_main(); */
/* gint is_file_readable(const gchar * filename); */

/* static void map_init(gchar *map_file) */
/* { */
/* 	g_printf("Map file: %s\n", map_file); */

/* 	/\* ensure the robot is placed properly *\/ */
/* 	map_put_thing(G_ROBOT_POSITION_Y(robot), */
/* 		      G_ROBOT_POSITION_X(robot), ROBOT); */

/* 	/\* Now initialize the rest of the Robot properties *\/ */
/* 	/\* g_object_set(G_OBJECT(robot), *\/ */
/* 	/\* 	"user-interface", G_OBJECT(arena), "map", G_OBJECT(map), NULL); *\/ */

/* 	g_signal_connect(G_OBJECT(robot), "death", G_CALLBACK(death), NULL); */
/* } */

/************************************************************************
 * gint is_file_readable (const gchar *filename)                        *
 *                                                                      *
 * Checks if a file is a readable file. We will use this function as    *
 * part of a sanity check, before we get anywhere near having to open   *
 * files. This will save on error checking later on, when we may have   *
 * already initialized another environment (Curses, X Windows, ...)     *
 ************************************************************************/
static gboolean is_file_readable(const gchar *filename)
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

static gboolean try_file_path(gchar *given_file, gchar *path)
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

static gboolean try_file_paths(gchar *given_file, gchar *path1, gchar *path2)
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

/************************************************************************
 * void usage(const gchar *argv0)                                       *
 *                                                                      *
 * A function that prints the usage of GNU Robots to the user. Assume   *
 * text mode for this function. We have not initialized X Windows yet.  *
 ************************************************************************/
static void usage(const gchar *argv0)
{
	g_printf("%s\n", PKGINFO);
	g_printf("%s\n", COPYRIGHT);
	g_printf
	("Game/diversion where you construct a program for a little robot\n");
	g_printf
	("then set him loose and watch him explore a world on his own.\n\n");

	g_printf("Usage: %s [OPTION]... [FILE]\n\n", argv0);
	g_printf("  -f, --map-file=FILE    Load map file\n");
	g_printf("  -s, --shields=N        Set initial shields to N\n");
	g_printf("  -e, --energy=N         Set initial energy to N\n");
	g_printf
		("  -V, --version          Output version information and exit\n");
	g_printf("  -h, --help             Display this help and exit\n");
	g_printf("\nNote: FILE refers to a scheme file and %s enters into \n",
		argv0);
	g_printf("      interactive mode if it is not specified.\n");

	g_printf("\nReport bugs to <%s>.\n", PACKAGE_BUGREPORT);
}

/************************************************************************
 * int main(int argc, char *argv[])                                  *
 *                                                                      *
 * Entry point                                                          *
 ************************************************************************/
int main(int argc, char **argv)
{
	gint opt;				/* the option read from getopt */
	gint flag;				/* flag passed back from getopt - NOT USED */

	static
	gchar *main_argv[5] = { "GNU Robots",
		NULL,
		NULL,
		NULL,
		NULL
	};

	struct option long_opts[] = {
		{"version", 0, NULL, 'V'},
		{"help", 0, NULL, 'h'},
		{"map-file", 1, NULL, 'f'},
		{"shields", 1, NULL, 's'},
		{"energy", 1, NULL, 'e'},
		{NULL, 0, NULL, 0}
	};

	/* Check command line */

	while ((opt = getopt_long(argc, argv, "Vhf:s:e:p:", long_opts,
				&flag)) != EOF)
	{
		switch (opt)
		{
		case 'V':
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
			break;

		case 'h':
			/* Display help, then quit. */
			usage(argv[0]);
			exit(EXIT_SUCCESS);
			break;

		case 'f':
			/* Set map file */
			main_argv[1] = g_strdup(optarg); /* copy string */
			break;

		case 's':
			/* Set shields */
			robot->shields = (glong) atol(optarg);
			break;

		case 'e':
			/* Set energy */
			robot->energy = (glong) atol(optarg);
			break;

		default:
			/* invalid option */
			usage(argv[0]);
			exit(EXIT_FAILURE);
			break;
		}						/* switch */
	}							/* while */

	/* Extra arg is the Scheme file */

	if (optind < argc)
	{
		/* Set Scheme file */
		main_argv[2] = argv[optind];	/* pointer assignment */
	}

	/* Check that files have been given */
	if (main_argv[1] == NULL)
	{
		main_argv[1] = g_malloc(MAX_PATH);
		g_strlcpy(main_argv[1], DEFAULT_MAP, MAX_PATH);
		g_printerr("%s: map file not specified, trying default: %s\n",
			   argv[0], main_argv[1]);
	}

	/* Check that files exist */
	if (!try_file_paths(main_argv[1], getenv(MAPS_PATH_ENV), MAPS_PATH))
	{
	  g_printerr("%s: %s: game map file does not exist or is not readable\n",
		     argv[0], main_argv[1]);
	  g_free(main_argv[1]);
	  main_argv[1] = NULL;
	}
	else
	  {
	    g_printf("%s: Using map file: %s\n", argv[0], main_argv[1]);
	  }

	/* Now the Scheme file */
	if (main_argv[2] != NULL)
	{
	  if (!try_file_paths(main_argv[2], getenv(SCRIPTS_PATH_ENV), SCRIPTS_PATH))
	    {
	      g_printerr("%s: %s: scheme file does not exist or is not readable\n",
			 argv[0], main_argv[2]);
	      exit(EXIT_FAILURE);
	    }
	  else
	    {
	      g_printf("%s: Using scheme file: %s\n", argv[0], main_argv[2]);
	    }
	}
	else
	{
		/* argv[2] can't be NULL as argv[3] may also be NULL */
		main_argv[2] = "";
	}

	g_printf("%s: Initializing map\n", argv[0]);
	Map *map = map_new_blank(DEFAULT_MAP_ROWS, DEFAULT_MAP_COLUMNS);
	if(NULL == map)
	  {
	    g_printerr("Failure to initialize map\n");
	    exit(EXIT_FAILURE);
	  }
	if(NULL != main_argv[1])
	  if(!map_load_filename(map, main_argv[1]))
	    {
	      g_printerr("%s failed to load map file: %s", argv[0], main_argv[1]);
	      exit(EXIT_FAILURE);
	    }

	g_printf("%s: Initializing robot\n", argv[0]);
	/* Create a robot Object */
	robot = g_robot_new(1, 1, EAST, 0, DEFAULT_ENERGY, DEFAULT_SHIELDS, 0, 0,
		NULL, NULL);

	g_assert(robot != NULL);

	/* ensure the robot is placed properly */
	map_set_loc(map,
		    G_ROBOT_POSITION_X(robot),
		    G_ROBOT_POSITION_Y(robot),
		    ROBOT);

	g_printf("Loading GTK Interface ... Please wait\n\n");
	ui_gui_init(map);
	arena = ui_window_get_arena();

	/* Now initialize the rest of the Robot properties */
	g_object_set(G_OBJECT(robot),
		"user-interface", G_OBJECT(arena), "map", G_OBJECT(map), NULL);

	g_signal_connect(G_OBJECT(robot), "death", G_CALLBACK(death), NULL);

	GThread *guile_thread = g_thread_new("Guile Thread", api_callback_scm, main_argv);

	ui_gui_main(robot);

	exit_nicely();
	g_thread_unref(guile_thread);
	g_object_unref(map);
	g_object_unref(robot);

	return EXIT_SUCCESS; /* never gets here, but keeps compiler happy */
}

void death(GRobot *robot)
{
	/* We get a ref increment on a signal */
	g_object_unref(G_OBJECT(robot));

	exit_nicely();
}

/************************************************************************
 * void exit_nicely()                                                   *
 *                                                                      *
 * A function that allows the program to exit nicely, after freeing all *
 * memory pointers, etc.                                                *
 ************************************************************************/
void exit_nicely()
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
