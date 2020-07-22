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
#include "api.h"

#include "config.h"
#include "configs.h"

#include "xpm/robot.xpm"

#include <gtk/gtk.h>

struct _UIWindowPrivate {
  GtkWidget *menubar;
  GtkWidget *statustab;
  GtkWidget *cmdwin;
  GtkWidget *arena;

  Map *map;
  GRobot *robot;
  gboolean map_edit;
};

enum ui_window_properties
  {
   UI_WINDOW_PROP_0,
   UI_WINDOW_PROP_MAP,
   UI_WINDOW_PROP_ROBOT,
   UI_WINDOW_PROP_MAP_EDIT,
   UI_WINDOW_PROP_LAST
  };

G_DEFINE_TYPE_WITH_PRIVATE (UIWindow, ui_window, GTK_TYPE_APPLICATION_WINDOW)

static void
ui_window_dispose (GObject *self)
{
  g_action_map_remove_action(G_ACTION_MAP(self), "map-open");
  g_action_map_remove_action(G_ACTION_MAP(self), "scheme-interrupt");

  g_object_unref(UI_WINDOW(self)->priv->map);
  g_object_unref(UI_WINDOW(self)->priv->robot);

  /* These should all get disposed when the window disposes, but we'll
     clear the priv object anyway */

  UI_WINDOW(self)->priv->menubar = NULL;
  UI_WINDOW(self)->priv->statustab = NULL;
  UI_WINDOW(self)->priv->cmdwin = NULL;
  UI_WINDOW(self)->priv->arena = NULL;

  G_OBJECT_CLASS (ui_window_parent_class)->dispose (self);
}

static void
ui_window_finalize (GObject *self)
{
  G_OBJECT_CLASS (ui_window_parent_class)->finalize (self);
}

static void
ui_window_set_property(GObject *self, guint prop_id, const GValue *value,
		       GParamSpec *pspec)
{
  /* it's not null if we got it, but it might not be ours */
  g_return_if_fail(UI_WINDOW_IS_UI_WINDOW(self));

  UIWindow *win = UI_WINDOW(self);
  GObject *obj;

  switch (prop_id)
    {
    case UI_WINDOW_PROP_MAP:
      obj = g_value_get_object(value);
      if(NULL != win->priv->map)
	g_object_unref(win->priv->map);
      win->priv->map = NULL;
      if(NULL != obj)
	{
	  g_assert(G_IS_MAP(obj));
	  win->priv->map = g_object_ref(MAP(obj));
	}
      g_object_set(win->priv->arena, "map", win->priv->map, NULL);
      break;
    case UI_WINDOW_PROP_ROBOT:
      obj = g_value_get_object(value);
      if(NULL != win->priv->robot)
	g_object_unref(win->priv->robot);
      win->priv->robot = NULL;
      if(NULL != obj)
	{
	  g_assert(G_IS_ROBOT(obj));
	  win->priv->robot = g_object_ref(G_ROBOT(obj));
	}
      ui_status_set_robot(UI_STATUS(win->priv->statustab), win->priv->robot);
      break;
    case UI_WINDOW_PROP_MAP_EDIT:
      win->priv->map_edit = g_value_get_boolean(value);
      g_object_set(win->priv->arena, "map-edit", win->priv->map_edit, NULL);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(self, prop_id, pspec);
      break;
    }
}

static void
ui_window_get_property(GObject *self, guint prop_id, GValue *value,
		       GParamSpec *pspec)
{
  /* it's not null if we got it, but it might not be ours */
  g_return_if_fail(UI_WINDOW_IS_UI_WINDOW(self));

  UIWindow *win = UI_WINDOW(self);

  switch (prop_id)
    {
    case UI_WINDOW_PROP_MAP:
      g_value_set_object(value, g_object_ref(G_OBJECT(win->priv->map)));
      break;
    case UI_WINDOW_PROP_ROBOT:
      g_value_set_object(value, g_object_ref(G_OBJECT(win->priv->robot)));
      break;
    case UI_WINDOW_PROP_MAP_EDIT:
      g_value_set_boolean(value, win->priv->map_edit);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(self, prop_id, pspec);
      break;
    }
}

static void
ui_window_class_init (UIWindowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = ui_window_dispose;
  object_class->finalize = ui_window_finalize;
  object_class->set_property = ui_window_set_property;
  object_class->get_property = ui_window_get_property;

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), UI_WINDOW_PROP_MAP,
     g_param_spec_object("map",
			 "GNU Robots Map",
			 "Map to use for the robot's exploration.",
			 G_TYPE_OBJECT,
			 G_PARAM_READWRITE | G_PARAM_CONSTRUCT));
  g_object_class_install_property
    (G_OBJECT_CLASS(klass), UI_WINDOW_PROP_ROBOT,
     g_param_spec_object("robot",
			 "GNU Robots Robot",
			 "Robot that will explore the map.",
			 G_TYPE_OBJECT,
			 G_PARAM_READWRITE | G_PARAM_CONSTRUCT));
  g_object_class_install_property
    (G_OBJECT_CLASS(klass), UI_WINDOW_PROP_MAP_EDIT,
     g_param_spec_boolean("map-edit",
			  "Map Edit Mode",
			  "Use map editing mode instead of robot exploration mode.",
			  FALSE,
			  G_PARAM_READWRITE | G_PARAM_CONSTRUCT));
  /*    GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);
	widget_class->window_state_event = gedit_window_window_state_event;
	widget_class->configure_event = gedit_window_configure_event;
	widget_class->key_press_event = gedit_window_key_press_event; */
}

static void
scheme_interrupt_activated (GSimpleAction  *action,
			    GVariant       *parameter,
			    gpointer        user_data)
{
  api_interrupt();
}

static void
quit_activated (GSimpleAction  *action,
		GVariant       *parameter,
		gpointer        user_data)
{
  GtkApplication *app;

  app = GTK_APPLICATION (user_data);

  g_application_quit(G_APPLICATION(app));
}

static void
on_ui_window_destroy(GtkWidget *widget, gpointer data)
{
	gtk_widget_hide(widget);
	gtk_main_quit();
}

static gchar*
ui_window_choose_file(GtkWidget *parent, gchar *title, gint num_shortcuts, gchar **shortcuts, GtkFileChooserAction action)
{
  GtkWidget* file_chooser =
    gtk_file_chooser_dialog_new(title,
				GTK_WINDOW(parent),
				action,
				"Cancel", GTK_RESPONSE_CANCEL,
				action == GTK_FILE_CHOOSER_ACTION_OPEN? "Open" : "Save",
				GTK_RESPONSE_ACCEPT,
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

static void
map_open_activated (GSimpleAction  *action,
		    GVariant       *parameter,
		    gpointer        user_data)
{
  UIWindow *win = UI_WINDOW(user_data);
  const gint num_shortcuts = 2;
  gchar **shortcuts = g_malloc(num_shortcuts * sizeof(gchar**));
  shortcuts[0] = getenv(MAPS_PATH_ENV);
  shortcuts[1] = MAPS_PATH;

  gchar *map_filename = ui_window_choose_file(GTK_WIDGET(win), "Load Map File", num_shortcuts, shortcuts, GTK_FILE_CHOOSER_ACTION_OPEN);

  g_free(shortcuts);

  if(NULL != map_filename)
    {
      Map *map = win->priv->map;
      GRobot *robot = win->priv->robot;
      GError *error = NULL;
      map_load_filename(map, map_filename, &error);
      if(NULL != error)
	{
	  GtkWidget *dialog =
	    gtk_message_dialog_new (GTK_WINDOW(win),
				    GTK_DIALOG_DESTROY_WITH_PARENT,
				    GTK_MESSAGE_ERROR,
				    GTK_BUTTONS_CLOSE,
				    "Error loading file '%s': %s",
				    map_filename, error->message);
	  gtk_dialog_run (GTK_DIALOG (dialog));
	  gtk_widget_destroy (dialog);
	  //	  g_error("Unable to load map: %s", error->message);
	  g_error_free(error);
	}
      else if(NULL != robot) {
	map_auto_place_robot(map, robot);
      }
    }
}

static void
map_save_as_activated (GSimpleAction  *action,
		    GVariant       *parameter,
		    gpointer        user_data)
{
  UIWindow *win = UI_WINDOW(user_data);
  const gint num_shortcuts = 2;
  gchar **shortcuts = g_malloc(num_shortcuts * sizeof(gchar**));
  shortcuts[0] = getenv(MAPS_PATH_ENV);
  shortcuts[1] = MAPS_PATH;

  gchar *map_filename = ui_window_choose_file(GTK_WIDGET(win), "Save Map File", num_shortcuts, shortcuts, GTK_FILE_CHOOSER_ACTION_SAVE);

  g_free(shortcuts);

  if(NULL != map_filename)
    {
      Map *map = win->priv->map;
      GError *error = NULL;
      map_save_filename(map, map_filename, &error);
      if(NULL != error)
	{
	  GtkWidget *dialog =
	    gtk_message_dialog_new (GTK_WINDOW(win),
				    GTK_DIALOG_DESTROY_WITH_PARENT,
				    GTK_MESSAGE_ERROR,
				    GTK_BUTTONS_CLOSE,
				    "Error loading file '%s': %s",
				    map_filename, error->message);
	  gtk_dialog_run (GTK_DIALOG (dialog));
	  gtk_widget_destroy (dialog);
	  //	  g_error("Unable to load map: %s", error->message);
	  g_error_free(error);
	}
    }
}

static void
map_save_activated (GSimpleAction  *action,
		    GVariant       *parameter,
		    gpointer        user_data)
{
  UIWindow *win = UI_WINDOW(user_data);

  Map *map = win->priv->map;
  GError *error = NULL;
  map_save(map, &error);
  if(NULL != error)
    {
      GtkWidget *dialog =
	gtk_message_dialog_new (GTK_WINDOW(win),
				GTK_DIALOG_DESTROY_WITH_PARENT,
				GTK_MESSAGE_ERROR,
				GTK_BUTTONS_CLOSE,
				"Error saving file: %s",
				error->message);
      gtk_dialog_run (GTK_DIALOG (dialog));
      gtk_widget_destroy (dialog);
      //	  g_error("Unable to load map: %s", error->message);
      g_error_free(error);
    }
}

static void
about_activated (GSimpleAction  *action,
		 GVariant       *parameter,
		 gpointer        user_data)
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
  pixbuf = NULL;
  transparent = NULL;
  pixbuf = gdk_pixbuf_new_from_xpm_data ((const gchar**)robot_xpm);
  transparent = gdk_pixbuf_add_alpha (pixbuf, TRUE, 0xff, 0xff, 0xff);

  gtk_show_about_dialog (NULL,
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

static GtkWidget*
ui_window_menu(UIWindow *self)
{
  GActionEntry actions[] =
    {{"map-open", map_open_activated, NULL, NULL, NULL},
     {"map-save", map_save_activated, NULL, NULL, NULL},
     {"map-save-as", map_save_as_activated, NULL, NULL, NULL},
     {"scheme-interrupt", scheme_interrupt_activated, NULL, NULL, NULL}};

  g_action_map_add_action_entries (G_ACTION_MAP (self),
  				   actions,
  				   G_N_ELEMENTS (actions),
  				   self);

  GMenu *gmenu = g_menu_new();

  g_menu_append(gmenu, "_Open Map", "win.map-open");
  g_menu_append(gmenu, "_Save Map", "win.map-save");
  g_menu_append(gmenu, "_Save Map As", "win.map-save-as");
  g_menu_append(gmenu, "_Interrupt Scheme", "win.scheme-interrupt");

  GtkWidget *mbar = gtk_header_bar_new();
  gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(mbar), TRUE);
  gtk_header_bar_set_title(GTK_HEADER_BAR(mbar), PACKAGE_NAME);

  GtkMenuButton *hamburger = GTK_MENU_BUTTON(gtk_menu_button_new());
  gtk_menu_button_set_menu_model(hamburger, G_MENU_MODEL(gmenu));
  gtk_menu_button_set_direction(hamburger, GTK_ARROW_NONE);

  gtk_header_bar_pack_end(GTK_HEADER_BAR(mbar), GTK_WIDGET(hamburger));

  gtk_widget_show_all(mbar);
  return mbar;
}

static void
ui_window_init(UIWindow *self)
{
  self->priv = ui_window_get_instance_private (self);

  g_signal_connect(G_OBJECT(self), "destroy",
		   G_CALLBACK(on_ui_window_destroy), NULL);

  gtk_window_set_title(GTK_WINDOW(self), "GNU Robots");

  self->priv->menubar = ui_window_menu(self);
  /* stdio is redirected in here...: */
  self->priv->cmdwin = ui_cmdwin_new();
  /* ^so that's needed before guile can start... */

  self->priv->arena = ui_arena_new(self->priv->map, self->priv->map_edit);
  self->priv->statustab = ui_status_new();

  gtk_window_set_titlebar(GTK_WINDOW(self), self->priv->menubar);
  GtkWidget *vbox;

  vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);

  gtk_box_pack_start(GTK_BOX(vbox), self->priv->arena, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(vbox), self->priv->statustab, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(vbox), self->priv->cmdwin, TRUE, TRUE, 0);

  gtk_container_add(GTK_CONTAINER(self), vbox);

  gtk_widget_show_all(vbox);
  gtk_widget_show_all(GTK_WIDGET(self));
}

GtkWidget *
ui_window_new(Map *map, GRobot *robot, gboolean map_edit)
{
  g_return_val_if_fail(G_IS_MAP(map), NULL);
  g_return_val_if_fail(G_IS_ROBOT(robot), NULL);

  return g_object_new(UI_WINDOW_TYPE,
		      "map", map, "robot", robot,
		      "map-edit", map_edit,
		      NULL);
}

static void
startup(GtkApplication* app,
	gpointer        user_data[])
{
  GActionEntry actions[] =
    {{"about", about_activated, NULL, NULL, NULL},
     {"quit", quit_activated, NULL, NULL, NULL}};

  g_action_map_add_action_entries (G_ACTION_MAP (app),
  				   actions,
  				   G_N_ELEMENTS (actions),
  				   app);

  GMenu *gmenu = g_menu_new();

  g_menu_append(gmenu, "_About", "app.about");
  g_menu_append(gmenu, "_Quit", "app.quit");

  gtk_application_set_app_menu(app, G_MENU_MODEL(gmenu));

  gtk_application_set_accels_for_action
    (app, "app.quit", (const gchar*[]) {"<Ctrl>Q", NULL});
  gtk_application_set_accels_for_action
    (app, "win.map-open", (const gchar*[]) {"<Ctrl>O", NULL});
  gtk_application_set_accels_for_action
    (app, "win.scheme-interrupt", (const gchar*[]) {"<Ctrl>C", NULL});
}

static void
activate(GtkApplication* app,
	 gpointer        user_data[])
{
  GtkWidget *window;

  window = ui_window_new(MAP(user_data[0]), G_ROBOT(user_data[1]),
			 GPOINTER_TO_INT(user_data[2]));
  gtk_application_add_window(app, GTK_WINDOW(window));

  gtk_widget_show_all (window);
}

gint
ui_window_main(Map *map, GRobot *robot, gint argc, gchar **argv, gboolean map_edit)
{
  g_return_val_if_fail(G_IS_MAP(map), EXIT_FAILURE);
  g_return_val_if_fail(G_IS_ROBOT(robot), EXIT_FAILURE);

  gpointer user_data[3] = {map, robot, GINT_TO_POINTER(map_edit)};

  GtkApplication *app = gtk_application_new("org.gnu.gnurobots",
					    G_APPLICATION_FLAGS_NONE);
  g_signal_connect(app, "startup", G_CALLBACK(startup), user_data);
  g_signal_connect(app, "activate", G_CALLBACK(activate), user_data);
  gint status = g_application_run(G_APPLICATION(app), argc, argv);
  g_object_unref(app);

  return status;
}

GOptionGroup*
ui_window_gtk_option_group()
{
  return gtk_get_option_group(TRUE);
}
