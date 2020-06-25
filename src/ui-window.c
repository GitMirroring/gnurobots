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
#include "ui-status.h"

#include "grobot.h"
#include "map.h"

#include "config.h"
#include "configs.h"

#include <gtk/gtkmain.h>

static GtkWidget *mainwin;
static GtkWidget *menubar;
static GtkWidget *statustab;
static GtkWidget *cmdwin;
static GtkWidget *arena;

static void on_ui_window_destroy(GtkWidget *widget, gpointer data)
{
	gtk_widget_hide(widget);
	gtk_main_quit();
}


static gchar* ui_window_choose_file(GtkWidget *parent, gchar *title, gint num_shortcuts, gchar **shortcuts)
{
  GtkWidget* file_chooser =
    gtk_file_chooser_dialog_new(title,
				GTK_WINDOW(parent),
				GTK_FILE_CHOOSER_ACTION_OPEN,
				GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
				GTK_STOCK_OPEN, GTK_RESPONSE_ACCEPT,
				NULL);

  for(gint i = 0; i < num_shortcuts; i++)
    {
      if(NULL != shortcuts[i])
	gtk_file_chooser_add_shortcut_folder(GTK_FILE_CHOOSER (file_chooser), shortcuts[i], NULL);
    }

  char *filename = NULL;
  if (gtk_dialog_run (GTK_DIALOG (file_chooser)) == GTK_RESPONSE_ACCEPT)
    {
      filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER (file_chooser));
    }
  gtk_widget_destroy(file_chooser);
 
  return(filename);
}

static void on_ui_window_map_load_file(GtkWidget *widget, gpointer data)
{
  const gint num_shortcuts = 2;
  gchar **shortcuts = g_malloc(num_shortcuts * sizeof(gchar**));
  shortcuts[0] = getenv(MAPS_PATH_ENV);
  shortcuts[1] = MAPS_PATH;

  gchar *map_filename = ui_window_choose_file(widget, "Load Map File", num_shortcuts, shortcuts);

  g_free(shortcuts);

  if(NULL != map_filename)
    {
      g_print("Loading map: %s\n", map_filename);
      Map *map = ui_arena_get_map(arena);
      map_load_filename(map, map_filename);
      GRobot *robot = ui_arena_get_robot(arena);
      if(NULL != robot) {
	map_set_loc(map, g_robot_get_position_x(robot), g_robot_get_position_y(robot), ROBOT);
      }
    }
}

static void
ui_window_about (GtkAction *action,
		 GtkWidget *window)
{
  const gchar *authors[] = {
			    "Bradley Smith <brad@brad-smith.co.uk>",
			    "Daniel M. B. Fortes Manoel <dmbfm2@uol.com.br>",
			    "James Hall <jhall@freedos.org>",
			    "Tim Northover <tim@pnorthover.freeserve.co.uk>",
			    "Zeeshan Ali Khattak <zeenix@gmail.com>",
			    "Eric P. Hutchins <hutchiep190@potsdam.edu>",
			    NULL
  };

  const gchar *documentors[] = {
    NULL
  };

  const gchar *license =
    "GNU Robots is free software: you can redistribute it and/or modify\n"
    "it under the terms of the GNU General Public License as published by\n"
    "the Free Software Foundation, either version 3 of the License, or\n"
    "(at your option) any later version.\n"
    "\nGNU Robots is distributed in the hope that it will be useful,\n"
    "but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
    "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n"
    "GNU General Public License for more details.\n"
    "\nYou should have received a copy of the GNU General Public License\n"
    "along with GNU Robots.  If not, see <http://www.gnu.org/licenses/>.\n";

  GdkPixbuf *pixbuf, *transparent;
  gchar *filename;
  pixbuf = NULL;
  transparent = NULL;
  /* filename = demo_find_file ("gtk-logo-rgb.gif", NULL); */
  /* if (filename) */
  /*   { */
  /*     pixbuf = gdk_pixbuf_new_from_file (filename, NULL); */
  /*     g_free (filename); */
  /*     transparent = gdk_pixbuf_add_alpha (pixbuf, TRUE, 0xff, 0xff, 0xff); */
  /*     g_object_unref (pixbuf); */
  /*   } */

  gtk_show_about_dialog (GTK_WINDOW (window),
			 "program-name", PACKAGE_NAME,
			 "version", PACKAGE_VERSION,
			 "copyright", COPYRIGHT,
			 "license", license,
			 "website", PACKAGE_URL,
			 "comments", "Program a robot to explore on its own.",
			 "authors", authors,
			 "documenters", documentors,
			 "logo", transparent,
                         "title", "About GTK+ Code Demos",
			 NULL);

  g_object_unref (transparent);
}

static GtkWidget *ui_window_menu()
{
  GtkItemFactoryEntry menu_items[] =
    {
     {"/_File", NULL, NULL, 0, "<Branch>"},
     {"/_File/_Open Map File", "<control>O", on_ui_window_map_load_file, 0, "<StockItem>", GTK_STOCK_OPEN},
     /* {"/_File/Open _Scheme File", "<control>S", print_hello, 0, "<StockItem>", GTK_STOCK_OPEN}, */
     {"/_File/_Quit", "<control>Q", on_ui_window_destroy, 0, "<StockItem>", GTK_STOCK_QUIT},
     {"/_Help", NULL, NULL, 0, "<Branch>"},
     {"/_Help/_About", NULL, ui_window_about, 0, "<StockItem>", GTK_STOCK_ABOUT},
    };
  gint nmenu_items = sizeof(menu_items) / sizeof(menu_items[0]);

  GtkItemFactory *item_factory;
  GtkAccelGroup *accel_group = gtk_accel_group_new();

  item_factory = gtk_item_factory_new(GTK_TYPE_MENU_BAR, "<GnurobotsMain>", accel_group);

  gtk_item_factory_create_items(item_factory, nmenu_items, menu_items, NULL);

  gtk_window_add_accel_group(GTK_WINDOW(mainwin), accel_group);

  return(gtk_item_factory_get_widget(item_factory, "<GnurobotsMain>"));
}

static void ui_window_init(Map *map)
{
  mainwin = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  g_signal_connect(G_OBJECT(mainwin), "destroy",
		   G_CALLBACK(on_ui_window_destroy), NULL);

  gtk_window_set_title(GTK_WINDOW(mainwin), "GNU Robots");
  gtk_window_set_resizable(GTK_WINDOW(mainwin), FALSE);

  menubar = ui_window_menu();
  /* stdio is redirected in here...: */
  cmdwin = ui_cmdwin_new();
  /* ^so that's needed before guile can start... */

  arena = GTK_WIDGET(ui_arena_new());
  statustab = ui_status_new();
  ui_arena_set_map(UI_ARENA(arena), map);

  //  ui_choose_file(self, "Select Map File");
}

static void ui_window_postinit()
{
	GtkWidget *vbox;

	vbox = gtk_vbox_new(FALSE, 2);

	/* TODO: Add menu first etc */
	gtk_box_pack_start(GTK_BOX(vbox), menubar, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), arena, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), statustab, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), cmdwin, TRUE, TRUE, 0);

	gtk_container_add(GTK_CONTAINER(mainwin), vbox);

	gtk_widget_show(menubar);
	gtk_widget_show(cmdwin);
	gtk_widget_show(statustab);
	gtk_widget_show(arena);
	gtk_widget_show(vbox);
	gtk_widget_show(mainwin);

	ui_arena_postinit(UI_ARENA(arena));
}

gboolean ui_gui_init(Map *map)
{
  gdk_threads_init();
  gdk_threads_enter();
  gtk_init(0, NULL);

  ui_window_init(map);
  
  gdk_threads_leave();

  return((NULL == mainwin)? FALSE: TRUE);
}

void ui_gui_main(GRobot *robot)
{
        gdk_threads_enter();
	ui_window_postinit();
	/* draw the map */
	ui_arena_draw(UI_ARENA(arena));
	ui_arena_set_robot(UI_ARENA(arena), robot);
	ui_arena_update_status(UI_ARENA(arena),
			       "Welcome to GNU Robots", NULL,
	                       g_robot_get_energy(robot),
			       g_robot_get_score(robot),
			       g_robot_get_shields(robot));
	ui_status_set_robot(UI_STATUS(statustab), robot);
	gtk_main();
        gdk_threads_leave();
}
