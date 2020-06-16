/* Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * GNU Robots, ui-window.c.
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

#include "ui-window.h"
#include "ui-cmdwin.h"
#include "ui-arena.h"

#include "main.h"
#include "grobot.h"
#include "map.h"

#include <gtk/gtkmain.h>

static GtkWidget *mainwin;
static GtkWidget *cmdwin;
static GtkWidget *arena;

static void on_ui_window_destroy(GtkWidget *widget, gpointer data)
{
	gtk_widget_hide(widget);
	gtk_main_quit();
	exit_nicely();
}

static void ui_window_init()
{
  mainwin = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  g_signal_connect(G_OBJECT(mainwin), "destroy",
		   G_CALLBACK(on_ui_window_destroy), NULL);

  gtk_window_set_title(GTK_WINDOW(mainwin), "GNU Robots");
  gtk_window_set_resizable(GTK_WINDOW(mainwin), FALSE);

  /* stdio is redirected in here...: */
  cmdwin = ui_cmdwin_new();
  /* ^so that's needed before guile can start... */

  arena = GTK_WIDGET(ui_arena_new());

  //  ui_choose_file(self, "Select Map File");
}

static void ui_window_postinit(Map* volatile* map)
{
	GtkWidget *vbox;

	vbox = gtk_vbox_new(FALSE, 2);

	while(!*map); /* wait for map object creation by guile thread */

	/* ... because we need guile to load the map before we do this: */
	ui_arena_set_map(UI_ARENA(arena), *map);

	/* TODO: Add menu first etc */
	gtk_box_pack_start(GTK_BOX(vbox), arena, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), cmdwin, TRUE, TRUE, 0);

	gtk_container_add(GTK_CONTAINER(mainwin), vbox);

	gtk_widget_show(cmdwin);
	gtk_widget_show(arena);
	gtk_widget_show(vbox);
	gtk_widget_show(mainwin);

	ui_arena_postinit(UI_ARENA(arena));
}

gboolean ui_gui_init()
{
  gdk_threads_init();
  gdk_threads_enter();
  gtk_init(0, NULL);

  ui_window_init();
  
  gdk_threads_leave();

  return((NULL == mainwin)? FALSE: TRUE);
}

void ui_gui_main(Map *map, GRobot *robot)
{
        gdk_threads_enter();
	ui_window_postinit(&map); /* waits for guile to load map... */

	/* draw the map */
	ui_arena_draw(UI_ARENA(arena));
	ui_arena_update_status(UI_ARENA(arena),
			       "Welcome to GNU Robots", NULL,
	                       robot->energy, robot->score, robot->shields);

	gtk_main();
        gdk_threads_leave();
}

UIArena* ui_window_get_arena()
{
  return UI_ARENA(arena);
}
